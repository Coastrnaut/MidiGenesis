// Provider budget ledger (MG-485). See include/midigenesis/workspace/provider_budget.h and
// specs/485-mg-485-provider-budget-ledger/contracts/provider-budget.md.
#include "midigenesis/workspace/provider_budget.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <utility>

#include "midigenesis/ai/key_ring.h"  // MG-5240: keyRingCostWithoutUsage
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/writer_queue.h"

namespace mg::ws {
namespace {

template <class T>
Result<T> fail(const char* code, std::string message) {
    return Result<T>::fail(code, std::move(message));
}

// Labels, roles and profile ids: printable ASCII without e-mail or path characters (rows never hold addresses or paths).
bool cleanLabel(std::string_view s, std::size_t maxBytes, bool allowSlash = false) {
    if (s.empty() || s.size() > maxBytes) return false;
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u > 0x7e || c == '@' || c == '\\') return false;
        if (c == '/' && !allowSlash) return false;
    }
    return true;
}
bool cleanCode(std::string_view s) {
    if (s.size() > 64) return false;
    for (char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u > 0x7e || c == '@' || c == '\\') return false;
    }
    return true;
}

Status validateLimits(const BudgetLimitValues& l) {
    const bool tokensOk = l.maxRequests >= 0 && l.maxRequests <= kMaxReservedTokens && l.maxInputTokens >= 0 &&
                          l.maxInputTokens <= kMaxReservedTokens && l.maxOutputTokens >= 0 && l.maxOutputTokens <= kMaxReservedTokens;
    if (!tokensOk || l.maxCostMicros < 0 || l.maxCostMicros > kMaxCostMicros)
        return Status::fail("ws.budget.limits", "limits must be between 0 (unlimited) and the documented maximum");
    if (!cleanLabel(l.currency, 8)) return Status::fail("ws.budget.limits", "the currency label must be 1..8 printable characters");
    return okStatus();
}

std::string dimensionMessage(const char* dimension, const ProviderBudgetRecord& b, std::int64_t used, std::int64_t add, std::int64_t limit) {
    return std::string(budgetKindName(b.kind)) + " budget" + (b.kind == BudgetKind::Role ? " '" + b.role + "'" : std::string()) +
           " would exceed its " + dimension + " limit (" + std::to_string(used) + " used or reserved + " + std::to_string(add) +
           " requested > " + std::to_string(limit) + "); nothing was sent";
}

// Admission of one reservation against one budget. used = charges + open reservations of its attempts. MG-2529: the
// retained context counts with the request's own input; `dimension` names the binding limit of a refusal.
Status admit(const ProviderBudgetRecord& b, const BudgetUsage& used, const ReservationRequest& r, std::string* dimension = nullptr) {
    const auto& l = b.limits;
    const auto refuse = [&](const char* dim, const char* code, std::string message) {
        if (dimension) *dimension = dim;
        return Status::fail(code, std::move(message));
    };
    const std::int64_t input = r.inputTokens + r.retainedContextTokens;
    if (l.maxRequests > 0 && used.requests + 1 > l.maxRequests)
        return refuse("requests", "ws.budget.exceeded", dimensionMessage("requests", b, used.requests, 1, l.maxRequests));
    if (l.maxInputTokens > 0 && used.inputTokens + input > l.maxInputTokens)
        return refuse("input_tokens", "ws.budget.exceeded", dimensionMessage("input_tokens", b, used.inputTokens, input, l.maxInputTokens));
    if (l.maxOutputTokens > 0 && used.outputTokens + r.outputTokens > l.maxOutputTokens)
        return refuse("output_tokens", "ws.budget.exceeded", dimensionMessage("output_tokens", b, used.outputTokens, r.outputTokens, l.maxOutputTokens));
    if (l.maxCostMicros > 0) {
        if (!r.costMicros)
            return refuse("cost", "ws.budget.cost_unknown", std::string(budgetKindName(b.kind)) +
                                                             " budget has a cost limit but this request's cost is unknown (no user price); nothing was sent");
        if (used.unknownCostAttempts > 0)
            return refuse("cost", "ws.budget.cost_unknown", "earlier attempts have an unknown cost, so the cost limit cannot be enforced");
        if (used.knownCostMicros + *r.costMicros > l.maxCostMicros)
            return refuse("cost", "ws.budget.exceeded", dimensionMessage("cost", b, used.knownCostMicros, *r.costMicros, l.maxCostMicros));
    }
    return okStatus();
}

// MG-2529: the per-call cost ceiling of the session's cost policy.
Status admitCostPolicy(const ProviderBudgetRecord& session, const ReservationRequest& r) {
    const std::int64_t ceiling = session.maxCallCostMicros.value_or(0);
    if (ceiling <= 0) return okStatus();
    if (!r.costMicros)
        return Status::fail("ws.budget.cost_unknown", "the session's cost policy has a per-call ceiling but this request's cost is unknown (no user price); nothing was sent");
    if (*r.costMicros > ceiling)
        return Status::fail("ws.budget.cost_policy", "this call's worst-case cost (" + std::to_string(*r.costMicros) +
                                                         ") is above the session's per-call ceiling (" + std::to_string(ceiling) + "); nothing was sent");
    return okStatus();
}

// MG-2529: open when the newest K settled sent attempts (completed, failed_sent, uncertain; settled after the newest
// budget.breaker_reset) are all failed_sent or uncertain. Derived from stored rows on every admission.
bool breakerOpen(const ProviderBudgetRecord& session, const std::vector<ProviderAttemptRecord>& attempts, std::optional<UtcTime> lastReset) {
    const int k = session.breakerThreshold.value_or(0);
    if (k <= 0) return false;
    std::vector<const ProviderAttemptRecord*> settled;
    for (const auto& a : attempts) {
        const bool counted = a.state == AttemptState::Completed || a.state == AttemptState::FailedSent || a.state == AttemptState::Uncertain;
        if (!counted) continue;
        if (lastReset && !(*lastReset < a.updatedAt)) continue;
        settled.push_back(&a);
    }
    // Newest first by settlement time; ties keep creation order (stable sort, later rows first).
    std::reverse(settled.begin(), settled.end());
    std::stable_sort(settled.begin(), settled.end(), [](const ProviderAttemptRecord* x, const ProviderAttemptRecord* y) { return y->updatedAt < x->updatedAt; });
    if (static_cast<int>(settled.size()) < k) return false;
    for (int i = 0; i < k; ++i)
        if (settled[static_cast<std::size_t>(i)]->state == AttemptState::Completed) return false;
    return true;
}

Result<std::optional<UtcTime>> lastBreakerReset(StoreReader& r, const BudgetId& session) {
    auto ev = r.eventsFor(session.str());
    if (!ev.ok()) return ev.error();
    std::optional<UtcTime> last;
    for (const auto& e : ev.value())
        if (e.kind == "budget.breaker_reset" && (!last || *last < e.createdAt)) last = e.createdAt;
    return last;
}

Status validRequest(const ReservationRequest& r) {
    if (!cleanLabel(r.sessionLabel, 64) || !cleanLabel(r.role, 32) || !cleanLabel(r.providerProfile, 64) ||
        !(r.model.empty() || cleanLabel(r.model, 128, true)))
        return Status::fail("ws.budget.text", "session label, role, profile id and model must be bounded printable labels (no '@' or '\\')");
    if (r.inputTokens < 0 || r.outputTokens < 0 || r.inputTokens > kMaxReservedTokens || r.outputTokens > kMaxReservedTokens ||
        r.retainedContextTokens < 0 || r.retainedContextTokens > kMaxReservedTokens ||
        (r.costMicros && (*r.costMicros < 0 || *r.costMicros > kMaxCostMicros)))
        return Status::fail("ws.budget.reservation", "reservation values are out of range");
    if (r.span) {  // MG-4650
        const SongSpan& sp = *r.span;
        const auto place = [](const std::string& t) { return t.empty() || cleanLabel(t, 96); };
        if (!cleanLabel(sp.labelPrefix, 16) || !cleanLabel(sp.way, 32) || sp.way.find(':') != std::string::npos || !cleanLabel(sp.currency, 8) ||
            !place(sp.requestsPlace) || !place(sp.tokensPlace) || !place(sp.costPlace))
            return Status::fail("ws.budget.text", "the song's limits need a bounded label prefix, way, currency and places (no '@', '/', '\\' or ':' in the way)");
        if (sp.maxRequests < 0 || sp.maxRequests > kMaxReservedTokens || sp.maxTotalTokens < 0 || sp.maxTotalTokens > kMaxReservedTokens ||
            sp.maxCostMicros < 0 || sp.maxCostMicros > kMaxCostMicros)
            return Status::fail("ws.budget.limits", "the song's limits must be between 0 (no limit) and the documented maximum");
    }
    return okStatus();
}

// ---------------- MG-4650: the song span ----------------

// A row counts for the way when its profile text is the way, or "<way>:<profile id>".
bool ofWay(const std::string& profile, const std::string& way) {
    return profile == way || (profile.size() > way.size() && profile.compare(0, way.size(), way) == 0 && profile[way.size()] == ':');
}

struct SongTotal {
    BudgetUsage used;
    std::optional<UtcTime> renewal;  // the newest renewal of a studio period, when there is one
    std::optional<UtcTime> restart;  // FR-016: the person's newest Start a new count of this song (its time, for the sentence)
    enum class From { All, Renewal, Restart, Moment } from = From::All;  // FR-014: where the count starts
    std::optional<UtcTime> start;
    // Ruling 484: the newest press is placed in the song's record (the attempts each period held at it), so no clock moves it.
    bool placed = false;
};

// Ruling 484: Start a new count, as stored: the number of attempts each session budget held at the press (in sessionBudgets()
// order) and the number of renewals of the studio periods then. A press stored without them (before ruling 484) has no place.
struct Press {
    UtcTime at;
    std::vector<std::int64_t> attempts;
    std::int64_t renewals = 0;
    std::int64_t held = 0;  // the sum of `attempts`: a later press never holds fewer
};
std::optional<Press> placedPress(const EventRecord& e) {
    auto j = Json::parse(e.payload);
    if (!j.ok() || !j.value()["attempts"].isArray() || !j.value()["renewals"].isInt()) return std::nullopt;
    Press p;
    p.at = e.createdAt;
    p.renewals = j.value()["renewals"].asInt();
    for (const auto& n : j.value()["attempts"].asArray()) {
        if (!n.isInt() || n.asInt() < 0) return std::nullopt;
        p.attempts.push_back(n.asInt());
        p.held += n.asInt();
    }
    return p;
}

// Every session budget whose label starts with the span's prefix; their rows of the span's way after the newest press (by place),
// or else created at or after the newest of the renewal and the kept moment, and every row still open. Any read error is the
// answer: an unreadable ledger is never a total of zero.
Result<SongTotal> songTotal(StoreReader& t, const SongSpan& sp) {
    auto budgets = t.sessionBudgets();
    if (!budgets.ok()) return budgets.error();
    std::vector<std::pair<std::size_t, const ProviderBudgetRecord*>> studio;  // with its place among all session budgets
    for (std::size_t i = 0; i < budgets.value().size(); ++i) {
        const auto& b = budgets.value()[i];
        if (b.kind == BudgetKind::Session && b.sessionLabel.compare(0, sp.labelPrefix.size(), sp.labelPrefix) == 0) studio.emplace_back(i, &b);
    }
    SongTotal total;
    std::optional<Press> press;
    std::int64_t renewals = 0;
    for (const auto& [i, b] : studio) {
        auto ev = t.eventsFor(b->id.str());
        if (!ev.ok()) return ev.error();
        for (const auto& e : ev.value()) {
            if (e.kind == "budget.renewed") {
                ++renewals;
                if (!total.renewal || *total.renewal < e.createdAt) total.renewal = e.createdAt;
            }
            if (e.kind != kSongCountRestartedKind) continue;
            if (auto p = placedPress(e)) {
                if (!press || press->held <= p->held) press = std::move(p);
            } else if (!total.restart || *total.restart < e.createdAt) {
                total.restart = e.createdAt;  // a press stored before ruling 484: by its time, as then
            }
        }
    }
    if (press && press->renewals >= renewals) {  // no renewal came after the newest press
        total.placed = true;
        total.from = SongTotal::From::Restart;
        total.restart = total.start = press->at;
    } else {
        const auto later = [&total](const std::optional<UtcTime>& at, SongTotal::From from) {
            if (at && (!total.start || *total.start < *at)) {
                total.start = at;
                total.from = from;
            }
        };
        later(total.renewal, SongTotal::From::Renewal);
        later(sp.countFrom, SongTotal::From::Moment);
        later(total.restart, SongTotal::From::Restart);
    }
    const std::optional<UtcTime>& start = total.start;
    std::vector<ProviderAttemptRecord> counted;
    for (const auto& [i, b] : studio) {
        auto rows = t.providerAttempts(b->id);
        if (!rows.ok()) return rows.error();
        const std::int64_t before = total.placed && i < press->attempts.size() ? press->attempts[i] : 0;
        for (std::size_t n = 0; n < rows.value().size(); ++n) {
            auto& a = rows.value()[n];
            if (!ofWay(a.providerProfile, sp.way)) continue;
            const bool after = total.placed ? static_cast<std::int64_t>(n) >= before : (!start || !(a.createdAt < *start));
            if (attemptStateOpen(a.state) || after) counted.push_back(std::move(a));
        }
    }
    total.used = sumUsage(counted);
    return total;
}

std::string grouped(std::int64_t v) {
    std::string s = std::to_string(v);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<std::size_t>(i), ",");
    return s;
}
std::string money(std::int64_t micros) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6g", static_cast<double>(micros) / 1e6);
    return buf;
}

// A moment as a person reads it: "2026-12-28 09:00 UTC" (formatUtc gives the stored form 2026-12-28T09:00:00.000Z).
std::string readableUtc(UtcTime at) {
    const std::string t = formatUtc(at);
    return t.substr(0, 10) + " " + t.substr(11, 5) + " UTC";
}

// The person's limits against the song's total (contract song-span-check.md); the words follow mg::ai::limitReachedText.
Status admitSpan(const SongSpan& sp, const SongTotal& total, const ReservationRequest& r, std::string* dimension, std::string* budget) {
    const auto when = readableUtc;
    std::string since = "so far";
    if (total.from == SongTotal::From::Moment) since = "since " + when(*total.start);
    else if (total.from == SongTotal::From::Restart) since = "since you started a new count on " + when(*total.start);
    else if (total.from == SongTotal::From::Renewal) since = "since the renewal of " + when(*total.start);
    // FR-015 (ruling 481): the way out, in the words of the control; changing a limit starts nothing, raising one gives room.
    // MG-5309: the songs without a song folder share one count; only the words differ.
    const std::string again = sp.songsWithoutFolder ? "to count these songs again from 0" : "to count this song again from 0";
    const auto setIn = [&](const std::string& place) {
        return place.empty() ? ". Raise the limit, or choose Start a new count beside it " + again
                             : ". The limit is set in " + place + "; raise it there, or choose Start a new count beside it " + again;
    };
    const auto refuse = [&](const char* dim, const char* code, std::string message) {
        if (dimension) *dimension = dim;
        if (budget) *budget = "song";
        return Status::fail(code, std::move(message));
    };
    const auto over = [&](const std::string& name, const std::string& limit, const std::string& used, const std::string& add, const std::string& place) {
        return "it could go past your " + name + " limit of " + limit + (sp.songsWithoutFolder ? " (your songs without a song folder used " : " (this song used ") + used +
               (sp.songsWithoutFolder ? " in the studio " : " in its studio windows ") + since + ", this request up to " + add + "); nothing was sent" + setIn(place);
    };
    const BudgetUsage& u = total.used;
    if (sp.maxRequests > 0 && u.requests + 1 > sp.maxRequests)
        return refuse("requests", kSongExceededCode, over("request", grouped(sp.maxRequests), grouped(u.requests), "1", sp.requestsPlace));
    const std::int64_t add = r.inputTokens + r.retainedContextTokens + r.outputTokens;
    if (sp.maxTotalTokens > 0 && u.inputTokens + u.outputTokens + add > sp.maxTotalTokens)
        return refuse("total_tokens", kSongExceededCode,
                      over("token", grouped(sp.maxTotalTokens), grouped(u.inputTokens + u.outputTokens), grouped(add), sp.tokensPlace));
    if (sp.maxCostMicros > 0) {
        const std::string limit = "your cost limit of " + money(sp.maxCostMicros) + " " + sp.currency;
        // A39: with a price unknown, raising the limit does not help; the sentence names what does.
        const std::string removeIt = sp.costPlace.empty() ? std::string("remove the limit") : "remove the limit in " + sp.costPlace;
        const std::string studio = "the Provider studio (Cost and budget)";  // where prices are entered
        if (!r.costMicros)
            return refuse("cost", kSongCostUnknownCode,
                          limit + " cannot be checked: this model has no price; nothing was sent. " +
                              (sp.costPlace == studio ? "Enter a price, or remove the limit, in " + studio : "Enter a price in " + studio + ", or " + removeIt));
        if (u.unknownCostAttempts > 0)
            return refuse("cost", kSongCostUnknownCode,
                          limit + " cannot be checked: an earlier request of " + (sp.songsWithoutFolder ? "your songs without a song folder" : "this song") +
                              " has no known price; nothing was sent. R" + removeIt.substr(1) + ", or choose Start a new count beside it " + again);
        if (u.knownCostMicros + *r.costMicros > sp.maxCostMicros)
            return refuse("cost", kSongExceededCode,
                          over("cost", money(sp.maxCostMicros) + " " + sp.currency, money(u.knownCostMicros) + " " + sp.currency,
                               money(*r.costMicros) + " " + sp.currency, sp.costPlace));
    }
    return okStatus();
}

Status admitSong(StoreReader& t, const ReservationRequest& r, UtcTime now, std::string* dimension, std::string* budget) {
    if (!r.span) return okStatus();
    const SongSpan& sp = *r.span;
    const bool limited = sp.maxRequests > 0 || sp.maxTotalTokens > 0 || sp.maxCostMicros > 0;
    const auto refuse = [&](std::string message) {
        if (dimension) *dimension = "count";
        if (budget) *budget = "song";
        return Status::fail(kSongCountUnknownCode, std::move(message));
    };
    // FR-014: a count with no known start is no count. (Start a new count makes no room here, so it is not offered.)
    if (limited && !sp.countFromError.empty())
        return refuse("your limits cannot be checked: " + sp.countFromError + "; nothing was sent. " +
                      (sp.countFromUnwritable ? "Make sure that MidiGenesis can write to that folder" : "Repair or remove that file"));
    auto total = songTotal(t, *r.span);
    if (!total.ok()) return total.error();
    // Ruling 480 (4), ruling 484: where only a time says where the count starts (the kept moment, a stored renewal), a clock behind
    // it never makes room. After a press the count starts at its place in the record, so the press is a true way out.
    const std::optional<UtcTime> mustBePast = total.value().placed ? std::nullopt : total.value().start;
    if (limited && mustBePast && now < *mustBePast)
        return refuse("your limits cannot be checked: this computer's clock is behind the start of their count (" + readableUtc(*mustBePast) +
                      "); nothing was sent. Set the clock right, or choose Start a new count beside your limits to count " +
                      (sp.songsWithoutFolder ? "these songs" : "this song") + " again from 0");
    return admitSpan(*r.span, total.value(), r, dimension, budget);
}

// The whole admission of one reservation (order: breaker, cost policy, role, session).
struct AdmissionContext {
    ProviderBudgetRecord session;
    std::optional<ProviderBudgetRecord> role;
    std::vector<ProviderAttemptRecord> attempts;
    std::optional<UtcTime> lastReset;
};

Result<AdmissionContext> admissionContext(StoreReader& t, const ReservationRequest& r) {
    auto session = t.sessionBudget(r.sessionLabel);
    if (!session.ok()) return session.error();
    if (!session.value()) return Result<AdmissionContext>::fail("ws.budget.no_session", "no session budget '" + r.sessionLabel + "'; nothing was sent");
    AdmissionContext c;
    c.session = *session.value();
    auto roles = t.roleBudgets(c.session.id);
    if (!roles.ok()) return roles.error();
    for (const auto& b : roles.value())
        if (b.role == r.role) c.role = b;
    auto existing = t.providerAttempts(c.session.id);
    if (!existing.ok()) return existing.error();
    c.attempts = std::move(existing.value());
    if (c.session.breakerThreshold.value_or(0) > 0) {
        auto reset = lastBreakerReset(t, c.session.id);
        if (!reset.ok()) return reset.error();
        c.lastReset = reset.value();
    }
    return c;
}

Status admitAll(const AdmissionContext& c, const BudgetUsage& sessionUsed, const BudgetUsage& roleUsed, const ReservationRequest& r,
                std::string* dimension, std::string* budget) {
    if (breakerOpen(c.session, c.attempts, c.lastReset)) {
        if (dimension) *dimension = "breaker";
        if (budget) *budget = "session";
        return Status::fail("ws.budget.breaker_open", "the session's call breaker is open after " + std::to_string(*c.session.breakerThreshold) +
                                                          " consecutive failed or uncertain calls; a person must reset it; nothing was sent");
    }
    if (auto s = admitCostPolicy(c.session, r); !s.ok()) {
        if (dimension) *dimension = "cost_policy";
        if (budget) *budget = "session";
        return s;
    }
    if (c.role)
        if (auto s = admit(*c.role, roleUsed, r, dimension); !s.ok()) {
            if (budget) *budget = "role";
            return s;
        }
    if (auto s = admit(c.session, sessionUsed, r, dimension); !s.ok()) {
        if (budget) *budget = "session";
        return s;
    }
    return okStatus();
}

void addCall(BudgetUsage& u, const ReservationRequest& r) {
    u.requests += 1;
    u.inputTokens += r.inputTokens + r.retainedContextTokens;
    u.outputTokens += r.outputTokens;
    if (r.costMicros) u.knownCostMicros += *r.costMicros;
    else ++u.unknownCostAttempts;
}

bool mockProfile(std::string_view profile) {
    return profile == "mock" || profile == "replay" || profile.rfind("mock:", 0) == 0 || profile.rfind("replay:", 0) == 0;
}

std::vector<ProviderAttemptRecord> ofRoleBudget(const std::vector<ProviderAttemptRecord>& all, const BudgetId& role) {
    std::vector<ProviderAttemptRecord> out;
    for (const auto& a : all)
        if (a.roleBudget == role) out.push_back(a);
    return out;
}

}  // namespace

AttemptCharge attemptCharge(const ProviderAttemptRecord& a) {
    AttemptCharge c;
    const bool reservedOnly = [&] {
        switch (a.state) {
            case AttemptState::Reserved:
            case AttemptState::Dispatched:
            case AttemptState::Uncertain:
                return true;
            case AttemptState::Cancelled:
                return a.dispatched;
            default:
                return false;
        }
    }();
    if (a.state == AttemptState::FailedUnsent || (a.state == AttemptState::Cancelled && !a.dispatched)) {
        c.costMicros = 0;
        return c;  // released
    }
    c.requests = 1;
    // MG-2529: a reservation's input includes the retained context it carries (0 for older rows).
    if (reservedOnly || !a.usageKnown) {
        c.inputTokens = a.reservedInputTokens + a.retainedContextTokens;
        c.outputTokens = a.reservedOutputTokens;
    } else {
        c.inputTokens = a.inputTokens.value_or(a.reservedInputTokens + a.retainedContextTokens);
        c.outputTokens = a.outputTokens.value_or(a.reservedOutputTokens);
    }
    c.costMicros = (!reservedOnly && a.costMicros) ? a.costMicros : a.reservedCostMicros;
    return c;
}

BudgetUsage sumUsage(const std::vector<ProviderAttemptRecord>& attempts) {
    BudgetUsage u;
    for (const auto& a : attempts) {
        const auto c = attemptCharge(a);
        ++u.attempts;
        u.requests += c.requests;
        u.inputTokens += c.inputTokens;
        u.outputTokens += c.outputTokens;
        if (c.costMicros) u.knownCostMicros += *c.costMicros;
        else ++u.unknownCostAttempts;
        if (attemptStateOpen(a.state)) ++u.openAttempts;
        if (a.state == AttemptState::Uncertain) ++u.uncertainAttempts;
        if (a.overrun) ++u.overruns;
    }
    return u;
}

std::optional<std::int64_t> costToMicros(const mg::ai::CostEstimate& c, bool roundUp) {
    if (!c.known || !std::isfinite(c.amount) || c.amount < 0) return std::nullopt;
    const double micros = c.amount * 1e6;
    const double rounded = roundUp ? std::ceil(micros - 1e-6) : std::round(micros);  // tolerate float noise at the boundary
    if (rounded > static_cast<double>(kMaxCostMicros)) return std::nullopt;
    return static_cast<std::int64_t>(rounded < 0 ? 0 : rounded);
}

// ---------------- ledger ----------------

ProviderBudgetLedger::ProviderBudgetLedger(WorkspaceStore& store, IdGenerator& ids, Clock clock)
    : store_(&store), ids_(&ids), clock_(std::move(clock)) {}

UtcTime ProviderBudgetLedger::now() const { return clock_ ? clock_() : utcNow(); }

Result<ProviderBudgetRecord> ProviderBudgetLedger::openSession(std::string label, BudgetLimitValues limits) {
    using R = Result<ProviderBudgetRecord>;
    if (!cleanLabel(label, 64)) return fail<ProviderBudgetRecord>("ws.budget.label", "the session label must be 1..64 printable characters without '@', '/' or '\\'");
    if (auto v = validateLimits(limits); !v.ok()) return v.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto existing = tx.value()->sessionBudget(label);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return *existing.value();  // keeps its limits; nothing written
    auto id = ids_->next<IdKind::Budget>();
    if (!id.ok()) return id.error();
    ProviderBudgetRecord b;
    b.id = id.value();
    b.kind = BudgetKind::Session;
    b.sessionLabel = std::move(label);
    b.limits = std::move(limits);
    b.createdAt = now();
    if (auto s = tx.value()->insertProviderBudget(b); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return R(std::move(b));
}

Result<ProviderBudgetRecord> ProviderBudgetLedger::setRoleBudget(std::string_view label, std::string role, BudgetLimitValues limits) {
    if (!cleanLabel(role, 32)) return fail<ProviderBudgetRecord>("ws.budget.role", "the role must be 1..32 printable characters without '@', '/' or '\\'");
    if (auto v = validateLimits(limits); !v.ok()) return v.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto session = tx.value()->sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<ProviderBudgetRecord>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    auto roles = tx.value()->roleBudgets(session.value()->id);
    if (!roles.ok()) return roles.error();
    for (const auto& r : roles.value())
        if (r.role == role) return fail<ProviderBudgetRecord>("ws.budget.exists", "role '" + role + "' already has a budget in this session");
    auto id = ids_->next<IdKind::Budget>();
    if (!id.ok()) return id.error();
    ProviderBudgetRecord b;
    b.id = id.value();
    b.kind = BudgetKind::Role;
    b.parent = session.value()->id;
    b.sessionLabel = std::string(label);
    b.role = std::move(role);
    b.limits = std::move(limits);
    b.createdAt = now();
    if (auto s = tx.value()->insertProviderBudget(b); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return b;
}

Result<ProviderAttemptRecord> ProviderBudgetLedger::reserve(const ReservationRequest& r) {
    using T = ProviderAttemptRecord;
    if (auto v = validRequest(r); !v.ok()) return v.error();
    // One write transaction: everything below sees the latest committed state and no other writer can interleave.
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    StoreTransaction& t = *tx.value();
    auto ctx = admissionContext(t, r);
    if (!ctx.ok()) return ctx.error();
    const AdmissionContext& c = ctx.value();
    const BudgetUsage roleUsed = c.role ? sumUsage(ofRoleBudget(c.attempts, c.role->id)) : BudgetUsage{};
    if (auto s = admitAll(c, sumUsage(c.attempts), roleUsed, r, nullptr, nullptr); !s.ok()) return s.error();
    if (auto s = admitSong(t, r, now(), nullptr, nullptr); !s.ok()) return s.error();  // MG-4650, in the same transaction
    const auto& roleBudget = c.role;
    auto id = ids_->next<IdKind::ProviderAttempt>();
    if (!id.ok()) return id.error();
    T a;
    a.id = id.value();
    a.sessionBudget = c.session.id;
    if (roleBudget) a.roleBudget = roleBudget->id;
    a.role = r.role;
    a.providerProfile = r.providerProfile;
    a.model = r.model;
    a.state = AttemptState::Reserved;
    a.reservedInputTokens = r.inputTokens;
    a.reservedOutputTokens = r.outputTokens;
    a.reservedCostMicros = r.costMicros;
    a.retainedContextTokens = r.retainedContextTokens;  // MG-2529
    a.createdAt = a.updatedAt = now();
    if (auto s = t.insertProviderAttempt(a); !s.ok()) return s.error();
    if (auto s = t.commit(); !s.ok()) return s.error();
    return a;
}

Result<AdmissionCheck> ProviderBudgetLedger::check(const ReservationRequest& r) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    if (auto v = validRequest(r); !v.ok()) return v.error();
    auto ctx = admissionContext(*rd.value(), r);  // MG-1319: the rule of `reserve`, with MG-2529's breaker and cost policy
    if (!ctx.ok()) return ctx.error();
    const AdmissionContext& c = ctx.value();
    const BudgetUsage roleUsed = c.role ? sumUsage(ofRoleBudget(c.attempts, c.role->id)) : BudgetUsage{};
    AdmissionCheck verdict;
    if (auto s = admitAll(c, sumUsage(c.attempts), roleUsed, r, &verdict.dimension, &verdict.budget); !s.ok()) {
        verdict.admitted = false;
        verdict.code = s.error().code;
        verdict.message = s.error().message;
        return verdict;
    }
    if (auto s = admitSong(*rd.value(), r, now(), &verdict.dimension, &verdict.budget); !s.ok()) {  // MG-4650
        const std::string& code = s.error().code;
        if (!isSongRefusal(code)) return s.error();  // a read that fails is no verdict
        verdict.admitted = false;
        verdict.code = code;
        verdict.message = s.error().message;
    }
    return verdict;
}

Result<ProviderAttemptRecord> ProviderBudgetLedger::markDispatched(const ProviderAttemptId& id) {
    using T = ProviderAttemptRecord;
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto a = tx.value()->providerAttempt(id);
    if (!a.ok()) return a.error();
    if (!a.value()) return fail<T>("ws.budget.attempt", "unknown provider attempt " + id.str());
    T rec = *a.value();
    if (rec.state != AttemptState::Reserved)
        return fail<T>("ws.budget.state", "attempt is " + std::string(attemptStateName(rec.state)) + ", not reserved");
    rec.state = AttemptState::Dispatched;
    rec.dispatched = true;
    rec.updatedAt = now();
    if (auto s = tx.value()->updateProviderAttempt(rec); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return rec;
}

Result<ProviderAttemptRecord> ProviderBudgetLedger::settle(const ProviderAttemptId& id, const Settlement& st) {
    using T = ProviderAttemptRecord;
    if (!cleanCode(st.failureCode)) return fail<T>("ws.budget.text", "failure code must be <= 64 printable characters");
    if (st.usageKnown && (st.inputTokens < 0 || st.outputTokens < 0 || st.inputTokens > kMaxReservedTokens || st.outputTokens > kMaxReservedTokens))
        return fail<T>("ws.budget.usage", "reported usage is out of range");
    if (st.costMicros && (*st.costMicros < 0 || *st.costMicros > kMaxCostMicros)) return fail<T>("ws.budget.usage", "reported cost is out of range");
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto a = tx.value()->providerAttempt(id);
    if (!a.ok()) return a.error();
    if (!a.value()) return fail<T>("ws.budget.attempt", "unknown provider attempt " + id.str());
    T rec = *a.value();
    if (!attemptStateOpen(rec.state))
        return fail<T>("ws.budget.state", "attempt is already settled (" + std::string(attemptStateName(rec.state)) + ")");
    switch (st.outcome) {
        case SettleOutcome::Completed: rec.state = AttemptState::Completed; break;
        case SettleOutcome::FailedUnsent: rec.state = AttemptState::FailedUnsent; break;
        case SettleOutcome::FailedSent: rec.state = AttemptState::FailedSent; break;
        case SettleOutcome::Cancelled: rec.state = AttemptState::Cancelled; break;
    }
    const bool charged = rec.state == AttemptState::Completed || rec.state == AttemptState::FailedSent;
    if (charged && st.usageKnown) {
        rec.usageKnown = true;
        rec.inputTokens = st.inputTokens;
        rec.outputTokens = st.outputTokens;
        rec.costMicros = st.costMicros;
        rec.overrun = st.inputTokens > rec.reservedInputTokens || st.outputTokens > rec.reservedOutputTokens ||
                      (st.costMicros && rec.reservedCostMicros && *st.costMicros > *rec.reservedCostMicros);
    }
    rec.failureCode = st.failureCode;
    rec.updatedAt = now();
    if (auto s = tx.value()->updateProviderAttempt(rec); !s.ok()) return s.error();
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return rec;
}

Result<ProviderBudgetRecord> ProviderBudgetLedger::renewSession(std::string_view from, std::string to, BudgetLimitValues limits,
                                                               const Actor& actor) {
    using R = Result<ProviderBudgetRecord>;
    if (actor.kind != ActorKind::User)
        return fail<ProviderBudgetRecord>("ws.budget.not_permitted", "only the person can renew a provider budget; nothing was changed");
    if (!cleanLabel(to, 64)) return fail<ProviderBudgetRecord>("ws.budget.label", "the session label must be 1..64 printable characters without '@', '/' or '\\'");
    if (auto v = validateLimits(limits); !v.ok()) return v.error();
    auto budgetId = ids_->next<IdKind::Budget>();
    auto evtId = ids_->next<IdKind::Event>();
    if (!budgetId.ok()) return budgetId.error();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto old = w.sessionBudget(from);
    if (!old.ok()) return old.error();
    if (!old.value()) return fail<ProviderBudgetRecord>("ws.budget.no_session", "no session budget '" + std::string(from) + "'");
    auto exists = w.sessionBudget(to);
    if (!exists.ok()) return exists.error();
    if (exists.value()) return fail<ProviderBudgetRecord>("ws.budget.exists", "a budget period '" + to + "' already exists");
    auto roles = w.roleBudgets(old.value()->id);
    if (!roles.ok()) return roles.error();
    const UtcTime t = now();
    ProviderBudgetRecord b;
    b.id = budgetId.value();
    b.kind = BudgetKind::Session;
    b.sessionLabel = to;
    b.limits = limits;
    b.createdAt = t;
    if (auto s = w.insertProviderBudget(b); !s.ok()) return s.error();
    for (const auto& role : roles.value()) {
        auto rid = ids_->next<IdKind::Budget>();
        if (!rid.ok()) return rid.error();
        ProviderBudgetRecord rb;
        rb.id = rid.value();
        rb.kind = BudgetKind::Role;
        rb.parent = b.id;
        rb.sessionLabel = to;
        rb.role = role.role;
        rb.limits = role.limits;
        rb.createdAt = t;
        if (auto s = w.insertProviderBudget(rb); !s.ok()) return s.error();
    }
    Json p = Json::object();
    p["actor"] = actor.label();
    p["from"] = std::string(from);
    p["to"] = to;
    p["roles"] = static_cast<std::int64_t>(roles.value().size());
    Json l = Json::object();
    l["currency"] = limits.currency;
    l["max_cost_micros"] = limits.maxCostMicros;
    l["max_input_tokens"] = limits.maxInputTokens;
    l["max_output_tokens"] = limits.maxOutputTokens;
    l["max_requests"] = limits.maxRequests;
    p["limits"] = l;
    if (auto s = w.appendEvent(EventRecord{evtId.value(), "budget.renewed", b.id.str(), p.dump(), t}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return s.error();
    return R(std::move(b));
}

Result<ProviderBudgetRecord> ProviderBudgetLedger::setGuards(std::string_view label, std::int64_t maxCallCostMicros, int breakerThreshold,
                                                            const Actor& actor) {
    using T = ProviderBudgetRecord;
    if (actor.kind != ActorKind::User)
        return fail<T>("ws.budget.not_permitted", "only the person can set the cost policy or the call breaker; nothing was changed");
    if (maxCallCostMicros < 0 || maxCallCostMicros > kMaxCostMicros || breakerThreshold < 0 || breakerThreshold > kMaxBreakerThreshold)
        return fail<T>("ws.budget.limits", "the per-call cost ceiling must be 0..the documented maximum and the breaker threshold 0..1000");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto session = w.sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<T>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    T b = *session.value();
    b.maxCallCostMicros = maxCallCostMicros;
    b.breakerThreshold = breakerThreshold;
    if (auto st = w.updateProviderBudgetGuards(b); !st.ok()) return st.error();
    Json payload = Json::object();
    payload["actor"] = actor.label();
    payload["breaker_threshold"] = static_cast<std::int64_t>(breakerThreshold);
    payload["max_call_cost_micros"] = maxCallCostMicros;
    if (auto st = w.appendEvent(EventRecord{evtId.value(), "budget.guards_set", b.id.str(), payload.dump(), now()}); !st.ok()) return st.error();
    if (auto st = w.commit(); !st.ok()) return st.error();
    return b;
}

Status ProviderBudgetLedger::resetBreaker(std::string_view label, const Actor& actor) {
    if (actor.kind != ActorKind::User)
        return Status::fail("ws.budget.not_permitted", "only the person can reset the call breaker; nothing was changed");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto session = w.sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return Status::fail("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    Json payload = Json::object();
    payload["actor"] = actor.label();
    if (auto st = w.appendEvent(EventRecord{evtId.value(), "budget.breaker_reset", session.value()->id.str(), payload.dump(), now()}); !st.ok())
        return st;
    return w.commit();
}

Status ProviderBudgetLedger::startNewSongCount(std::string_view label, const Actor& actor) {
    if (actor.kind != ActorKind::User)
        return Status::fail("ws.budget.not_permitted", "only the person can start a new count of the song; nothing was changed");
    auto evtId = ids_->next<IdKind::Event>();
    if (!evtId.ok()) return evtId.error();
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    auto session = w.sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return Status::fail("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    Json payload = Json::object();
    payload["actor"] = actor.label();
    // Ruling 484: the press is placed in the song's record: what each session budget held at it, and the renewals of the periods
    // with this label's prefix ("studio "). What stands after it counts, whatever the clock says.
    auto all = w.sessionBudgets();
    if (!all.ok()) return all.error();
    const std::string prefix = std::string(label.substr(0, label.find(' ') == std::string_view::npos ? label.size() : label.find(' ') + 1));
    JsonArray held;
    std::int64_t renewals = 0;
    for (const auto& b : all.value()) {
        auto rows = w.providerAttempts(b.id);
        if (!rows.ok()) return rows.error();
        held.push_back(Json(static_cast<std::int64_t>(rows.value().size())));
        if (b.sessionLabel.compare(0, prefix.size(), prefix) != 0) continue;
        auto ev = w.eventsFor(b.id.str());
        if (!ev.ok()) return ev.error();
        for (const auto& e : ev.value()) renewals += e.kind == "budget.renewed" ? 1 : 0;
    }
    payload["attempts"] = Json(std::move(held));
    payload["renewals"] = Json(renewals);
    if (auto st = w.appendEvent(EventRecord{evtId.value(), std::string(kSongCountRestartedKind), session.value()->id.str(), payload.dump(), now()}); !st.ok())
        return st;
    return w.commit();
}

Result<PlanEligibility> ProviderBudgetLedger::eligibility(const ReservationRequest& r, int calls) {
    if (calls < 1 || calls > kMaxPlanCalls) return fail<PlanEligibility>("ws.budget.plan", "a plan has 1..10000 calls");
    if (auto v = validRequest(r); !v.ok()) return v.error();
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto ctx = admissionContext(*rd.value(), r);
    if (!ctx.ok()) return ctx.error();
    const AdmissionContext& c = ctx.value();
    BudgetUsage sessionUsed = sumUsage(c.attempts);
    BudgetUsage roleUsed = c.role ? sumUsage(ofRoleBudget(c.attempts, c.role->id)) : BudgetUsage{};
    PlanEligibility e;
    e.callsRequested = calls;
    for (int i = 0; i < calls; ++i) {
        std::string dimension, budget;
        if (auto st = admitAll(c, sessionUsed, roleUsed, r, &dimension, &budget); !st.ok()) {
            e.bindingLimit = dimension;
            e.bindingBudget = budget;
            e.code = st.error().code;
            e.message = st.error().message;
            return e;
        }
        addCall(sessionUsed, r);
        if (c.role) addCall(roleUsed, r);
        ++e.callsThatFit;
    }
    e.eligible = true;
    return e;
}

Result<UncertaintyView> ProviderBudgetLedger::uncertaintyView(std::string_view label) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    StoreReader& r = *rd.value();
    auto session = r.sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<UncertaintyView>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    auto all = r.providerAttempts(session.value()->id);
    if (!all.ok()) return all.error();
    UncertaintyView v;
    v.sessionLabel = std::string(label);
    for (const char* g : {"uncertain", "retained", "completed_no_result", "failed", "cancelled", "open"}) v.groups.push_back({g, {}});
    const auto groupOf = [&](const ProviderAttemptRecord& a) -> Result<std::size_t> {
        // Retained: a request-journal entry links the attempt and its outcome is committed (a stored candidate).
        if (a.state == AttemptState::Completed || a.state == AttemptState::Uncertain) {
            auto j = r.journalEntryForProviderAttempt(a.id);
            if (!j.ok()) return j.error();
            if (j.value()) {
                auto cand = r.candidateForAttempt(j.value()->attempt);
                if (!cand.ok()) return cand.error();
                if (cand.value()) return std::size_t{1};
            }
        }
        switch (a.state) {
            case AttemptState::Uncertain: return std::size_t{0};
            case AttemptState::Completed: return std::size_t{2};
            case AttemptState::FailedSent:
            case AttemptState::FailedUnsent: return std::size_t{3};
            case AttemptState::Cancelled: return std::size_t{4};
            default: return std::size_t{5};
        }
    };
    for (const auto& a : all.value()) {
        auto g = groupOf(a);
        if (!g.ok()) return g.error();
        auto& group = v.groups[g.value()].second;
        group.attempts.push_back({a.id, a.role, a.model, mockProfile(a.providerProfile)});
        const AttemptCharge c = attemptCharge(a);
        const bool first = group.attempts.size() == 1;
        group.charge.requests += c.requests;
        group.charge.inputTokens += c.inputTokens;
        group.charge.outputTokens += c.outputTokens;
        if (first) group.charge.costMicros = c.costMicros;
        else if (group.charge.costMicros && c.costMicros) *group.charge.costMicros += *c.costMicros;
        else group.charge.costMicros.reset();
    }
    for (auto& [name, group] : v.groups)
        if (group.attempts.empty()) group.charge.costMicros = 0;
    return v;
}

Result<VerifyReport> ProviderBudgetLedger::verifyUncertain(std::string_view sessionLabel, const Actor& actor) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    StoreTransaction& w = *tx.value();
    auto session = w.sessionBudget(sessionLabel);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<VerifyReport>("ws.budget.no_session", "no session budget '" + std::string(sessionLabel) + "'");
    auto all = w.providerAttempts(session.value()->id);
    if (!all.ok()) return all.error();
    VerifyReport rep;
    const UtcTime t = now();
    const std::string invokedBy = actor.kind == ActorKind::User ? "user" : actor.kind == ActorKind::Agent ? "agent" : "system";
    for (auto rec : all.value()) {
        if (rec.state != AttemptState::Uncertain) continue;
        const bool mock = mockProfile(rec.providerProfile);
        auto entry = w.journalEntryForProviderAttempt(rec.id);
        if (!entry.ok()) return entry.error();
        std::optional<AttemptRecord> journalAttempt;
        if (entry.value()) {
            auto ja = w.attempt(entry.value()->attempt);
            if (!ja.ok()) return ja.error();
            journalAttempt = ja.value();
        }
        std::string proof;
        if (journalAttempt && journalAttempt->state == DispatchState::Completed) {
            proof = "receipt";
            rec.state = AttemptState::Completed;
            rec.dispatched = true;
            rec.usageKnown = journalAttempt->usage.known;
            rec.inputTokens = journalAttempt->usage.known ? journalAttempt->usage.inputTokens : std::nullopt;
            rec.outputTokens = journalAttempt->usage.known ? journalAttempt->usage.outputTokens : std::nullopt;
            rec.costMicros = journalAttempt->usage.known ? journalAttempt->usage.costMicros : std::nullopt;  // unknown: charged at the reservation
            rec.failureCode.clear();
            rep.reconciledCompleted.push_back(rec.id);
        } else if (journalAttempt && journalAttempt->state == DispatchState::Intent && !entry.value()->dispatchedAt) {
            proof = "never_dispatched";
            rec.state = AttemptState::FailedUnsent;
            rec.dispatched = false;
            rec.failureCode = "budget.never_dispatched";
            rep.reconciledUnsent.push_back(rec.id);
        } else {
            rep.held.push_back({rec.id, "no stored proof; it may have been charged; retry or abandon it", mock});
            continue;
        }
        rec.updatedAt = t;
        if (auto st = w.updateProviderAttempt(rec); !st.ok()) return st.error();
        auto evtId = ids_->next<IdKind::Event>();
        if (!evtId.ok()) return evtId.error();
        Json payload = Json::object();
        payload["from"] = "uncertain";
        payload["to"] = std::string(attemptStateName(rec.state));
        payload["proof"] = proof;
        payload["journal_attempt"] = journalAttempt->id.str();
        payload["actor"] = "system";
        payload["invoked_by"] = invokedBy;
        if (auto st = w.appendEvent(EventRecord{evtId.value(), "budget.attempt_reconciled", rec.id.str(), payload.dump(), t}); !st.ok())
            return st.error();
    }
    if (rep.reconciledCompleted.empty() && rep.reconciledUnsent.empty()) return rep;  // nothing changed: no commit needed
    if (auto st = w.commit(); !st.ok()) return st.error();
    return rep;
}

Result<int> ProviderBudgetLedger::recoverInterrupted() {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto open = tx.value()->openProviderAttempts();
    if (!open.ok()) return open.error();
    if (open.value().empty()) return 0;
    const UtcTime t = now();
    for (auto rec : open.value()) {
        rec.state = AttemptState::Uncertain;
        rec.failureCode = "budget.interrupted";
        rec.updatedAt = t;
        if (auto s = tx.value()->updateProviderAttempt(rec); !s.ok()) return s.error();
    }
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return static_cast<int>(open.value().size());
}

Result<int> ProviderBudgetLedger::recoverInterrupted(std::string_view sessionLabel) {
    auto tx = store_->write();
    if (!tx.ok()) return tx.error();
    auto session = tx.value()->sessionBudget(sessionLabel);
    if (!session.ok()) return session.error();
    if (!session.value()) return 0;
    auto open = tx.value()->openProviderAttempts();
    if (!open.ok()) return open.error();
    const UtcTime t = now();
    int n = 0;
    for (auto rec : open.value()) {
        if (rec.sessionBudget != session.value()->id) continue;
        rec.state = AttemptState::Uncertain;
        rec.failureCode = "budget.interrupted";
        rec.updatedAt = t;
        if (auto s = tx.value()->updateProviderAttempt(rec); !s.ok()) return s.error();
        ++n;
    }
    if (n == 0) return 0;
    if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    return n;
}

Result<BudgetUsage> ProviderBudgetLedger::usage(std::string_view label, std::string_view role) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto session = rd.value()->sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<BudgetUsage>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    auto all = rd.value()->providerAttempts(session.value()->id);
    if (!all.ok()) return all.error();
    std::vector<ProviderAttemptRecord> picked;
    for (const auto& a : all.value())
        if (role.empty() || a.role == role) picked.push_back(a);
    BudgetUsage u = sumUsage(picked);
    u.currency = session.value()->limits.currency;
    return u;
}

Result<std::vector<ProviderAttemptRecord>> ProviderBudgetLedger::attempts(std::string_view label) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto session = rd.value()->sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<std::vector<ProviderAttemptRecord>>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    return rd.value()->providerAttempts(session.value()->id);
}

Result<std::optional<ProviderBudgetRecord>> ProviderBudgetLedger::sessionBudget(std::string_view label) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    return rd.value()->sessionBudget(label);
}

Result<std::vector<ProviderBudgetRecord>> ProviderBudgetLedger::roleBudgets(std::string_view label) {
    auto rd = store_->read();
    if (!rd.ok()) return rd.error();
    auto session = rd.value()->sessionBudget(label);
    if (!session.ok()) return session.error();
    if (!session.value()) return fail<std::vector<ProviderBudgetRecord>>("ws.budget.no_session", "no session budget '" + std::string(label) + "'");
    return rd.value()->roleBudgets(session.value()->id);
}

// ---------------- writer-queue port ----------------

Result<ProviderAttemptRecord> QueuedBudgetPort::reserve(const ReservationRequest& request) {
    return queue_.submit<ProviderAttemptRecord>([request](WorkspaceService& svc) { return ProviderBudgetLedger(svc.store()).reserve(request); }).get();
}
Result<ProviderAttemptRecord> QueuedBudgetPort::markDispatched(const ProviderAttemptId& id) {
    return queue_.submit<ProviderAttemptRecord>([id](WorkspaceService& svc) { return ProviderBudgetLedger(svc.store()).markDispatched(id); }).get();
}
Result<ProviderAttemptRecord> QueuedBudgetPort::settle(const ProviderAttemptId& id, const Settlement& settlement) {
    return queue_.submit<ProviderAttemptRecord>([id, settlement](WorkspaceService& svc) { return ProviderBudgetLedger(svc.store()).settle(id, settlement); })
        .get();
}

// ---------------- decorator ----------------

// ---------------- MG-833 OpenOnUseBudgetPort ----------------
OpenOnUseBudgetPort::OpenOnUseBudgetPort(StoreOpener open, std::string sessionLabel, BudgetLimitValues limits)
    : open_(std::move(open)), label_(std::move(sessionLabel)), limits_(std::move(limits)) {}

template <class F>
Result<ProviderAttemptRecord> OpenOnUseBudgetPort::withLedger(F&& f) {
    std::lock_guard lock(m_);
    if (!open_) return fail<ProviderAttemptRecord>("ws.store.closed", "no song workspace store is available for the provider ledger");
    auto store = open_();
    if (!store.ok()) return store.error();
    if (!store.value()) return fail<ProviderAttemptRecord>("ws.store.closed", "the song workspace store could not be opened");
    ProviderBudgetLedger ledger(*store.value());
    return f(ledger);
}

Result<ProviderAttemptRecord> OpenOnUseBudgetPort::reserve(const ReservationRequest& request) {
    return withLedger([&](ProviderBudgetLedger& ledger) -> Result<ProviderAttemptRecord> {
        if (!sessionOpened_) {
            auto s = ledger.openSession(label_, limits_);
            if (!s.ok()) return s.error();
            sessionOpened_ = true;
        }
        ReservationRequest r = request;
        r.sessionLabel = label_;
        return ledger.reserve(r);
    });
}

Result<ProviderAttemptRecord> OpenOnUseBudgetPort::markDispatched(const ProviderAttemptId& id) {
    return withLedger([&](ProviderBudgetLedger& ledger) { return ledger.markDispatched(id); });
}

Result<ProviderAttemptRecord> OpenOnUseBudgetPort::settle(const ProviderAttemptId& id, const Settlement& settlement) {
    return withLedger([&](ProviderBudgetLedger& ledger) { return ledger.settle(id, settlement); });
}

PersistentBudgetProvider::PersistentBudgetProvider(mg::ai::ModelProvider& inner, ProviderBudgetPort& port, BudgetBinding binding,
                                                   mg::ai::PriceTable prices)
    : inner_(inner), port_(port), binding_(std::move(binding)), prices_(std::move(prices)) {}

ReservationRequest PersistentBudgetProvider::reservationFor(const mg::ai::StructuredRequest& req) const {
    using namespace mg::ai;
    const std::string model = req.model.empty() ? binding_.defaultModel : req.model;
    TokenUsage worst;
    worst.inputTokens = estimateInputTokensUpperBound(req);
    worst.outputTokens = std::max(0, req.maxTokens);
    worst.reported = true;
    ReservationRequest r;
    r.sessionLabel = binding_.sessionLabel;
    r.role = cleanLabel(req.role, 32) ? req.role : binding_.role;  // MG-833: the calling role when the request names one
    r.providerProfile = binding_.providerProfile;
    r.model = model.size() <= 128 ? model : model.substr(0, 128);
    r.inputTokens = worst.inputTokens;
    r.outputTokens = worst.outputTokens;
    r.costMicros = costToMicros(preflightEstimate(req, prices_, model).cost, true);
    r.span = binding_.span;  // MG-4650: reservations made ahead of an explicit send (MG-494) meet it too
    if (r.span && binding_.countFrom) {  // FR-014: read again for every reservation
        auto from = binding_.countFrom();
        if (from.ok()) r.span->countFrom = from.value();
        else {
            r.span->countFromError = from.error().message.substr(0, 300);
            r.span->countFromUnwritable = from.error().code == "params.song_count_unwritable";  // A40
        }
    }
    return r;
}

Status PersistentBudgetProvider::adoptReservation(const ProviderAttemptId& id) {
    adopted_ = id;
    return okStatus();
}

Status PersistentBudgetProvider::settlePending() {
    if (!unsettled_) return okStatus();
    auto s = port_.settle(unsettled_->id, unsettledSettlement_);
    if (s.ok() || s.error().code == "ws.budget.state") {  // already settled: an earlier try, or a recovery, reached the workspace
        unsettled_.reset();
        return okStatus();
    }
    unsettled_->code = s.error().code;
    return Status::fail("budget.persistent_unsettled",
                        "the cost of provider attempt " + unsettled_->id.str() + " could not be recorded in the workspace (" + unsettled_->code +
                            "), so no further request is sent; its worst case stays booked. Make the song's workspace writable again and repeat "
                            "this step, or start again: the attempt then stays booked at its worst case");
}

mg::ai::StructuredResponse PersistentBudgetProvider::send(const mg::ai::StructuredRequest& req) {
    using namespace mg::ai;
    last_.reset();
    const std::string model = req.model.empty() ? binding_.defaultModel : req.model;
    const ReservationRequest r = reservationFor(req);
    // MG-494: an adopted reservation (single use) replaces the reservation this layer would make.
    const std::optional<ProviderAttemptId> adopted = std::exchange(adopted_, std::nullopt);
    if (auto s = settlePending(); !s.ok()) {
        // The adopted reservation was never sent; if this release fails too, it only keeps too much reserved.
        if (adopted) (void)port_.settle(*adopted, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "budget.unsettled"});
        return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, s.error().code, s.error().message + "; nothing was sent"));
    }
    if (adopted) {
        auto d = port_.markDispatched(*adopted);
        if (!d.ok())
            return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, "budget.adopt_state",
                                                      "the reserved provider attempt cannot be used (" + d.error().code +
                                                          "); nothing was sent"));
        if (d.value().role != binding_.role || d.value().providerProfile != binding_.providerProfile) {
            // Not sent: a failed release only keeps too much reserved.
            (void)port_.settle(*adopted, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "budget.adopt_binding"});
            return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, "budget.adopt_binding",
                                                      "the reserved provider attempt belongs to another role or provider profile; nothing was sent"));
        }
        last_ = *adopted;
        return forward(req, *adopted, model);
    }
    auto reserved = port_.reserve(r);
    if (!reserved.ok()) {
        const auto& code = reserved.error().code;
        if (isSongRefusal(code))  // MG-4650: the ledger's sentence is the person's
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "budget.persistent_refused", reserved.error().message));
        if (code == "ws.budget.exceeded" || code == "ws.budget.cost_unknown")
            return failedResponse(inner_, makeFailure(FailureKind::LimitExceeded, "budget.persistent_refused",
                                                      "workspace provider budget: " + reserved.error().message));
        return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, "budget.persistent_unavailable",
                                                  "the provider budget could not be recorded in the workspace (" + code +
                                                      "); nothing was sent"));
    }
    last_ = reserved->id;
    if (auto d = port_.markDispatched(reserved->id); !d.ok()) {
        // Not sent: a failed release only keeps too much reserved.
        (void)port_.settle(reserved->id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "budget.unavailable"});
        return failedResponse(inner_, makeFailure(FailureKind::PolicyRefused, "budget.persistent_unavailable",
                                                  "the dispatch could not be recorded in the workspace (" + d.error().code +
                                                      "); nothing was sent"));
    }
    return forward(req, reserved->id, model);
}

mg::ai::StructuredResponse PersistentBudgetProvider::forward(const mg::ai::StructuredRequest& req, const ProviderAttemptId& attempt,
                                                             const std::string& model) {
    using namespace mg::ai;
    StructuredResponse resp = inner_.send(req);
    Settlement st;
    if (resp.ok) {
        st.outcome = SettleOutcome::Completed;
    } else if (!resp.usage.reported && failedBeforeSending(resp.failure)) {  // includes a cancel before the request: released
        st.outcome = SettleOutcome::FailedUnsent;
    } else {
        st.outcome = SettleOutcome::FailedSent;
    }
    if (resp.usage.reported) {
        st.usageKnown = true;
        st.inputTokens = resp.usage.inputTokens + resp.usage.cacheCreationInputTokens + resp.usage.cacheReadInputTokens;
        st.outputTokens = resp.usage.outputTokens;
        // MG-4969: an answer without the name it should have can be another model's: no cost, so the reservation stays.
        if (!resp.model.empty() || !expectName_) st.costMicros = costToMicros(estimateCost(resp.usage, prices_, billedModel(prices_, model, resp.model)), false);
        if (!st.costMicros) {  // the reservation counts, or what the counts cost when that is more: at the price asked for or the one of the answer
            const auto worst = costToMicros(preflightEstimate(req, prices_, model).cost, true);
            for (const std::string& name : {model, billedModel(prices_, model, resp.model)})
                if (const auto counts = costToMicros(bookedCostOf(resp.usage, prices_, name), true);
                    counts && *counts > std::max(worst.value_or(-1), st.costMicros.value_or(-1)))
                    st.costMicros = counts;
        }
    } else if (st.outcome != SettleOutcome::FailedUnsent) {
        // MG-5240, MG-5268: a count that could be read is above what was reserved, or a dearer model answered. The record can't raise a
        // reservation, so the higher worst case is written as the attempt's use, which then shows as more than reserved. Otherwise the
        // reservation stays, also for an error that costs nothing, whatever model it names.
        const PreflightEstimate held = preflightEstimate(req, prices_, model);
        const bool free = !resp.ok && resp.failure.httpStatus >= 400 && keyRingCostWithoutUsage(resp.failure) == KeyRingCost::Release;
        const AnswerWorstCase counted = worstCaseOfAnswer(held, resp.usage, prices_, model, free ? std::string() : resp.model);
        const PreflightEstimate& worst = counted.estimate;
        if (counted.higher || worst.inputTokens > held.inputTokens || worst.outputTokens > held.outputTokens) {
            st.usageKnown = true;
            st.inputTokens = worst.inputTokens;
            st.outputTokens = worst.outputTokens;
            st.costMicros = costToMicros(worst.cost, true);
        }
    }
    if (resp.ok && !resp.model.empty()) expectName_ = true;
    st.failureCode = resp.ok ? std::string() : resp.failure.code.substr(0, 64);
    // A failure leaves the attempt dispatched at its worst case. The answer is kept; the next send waits for this record.
    if (auto s = port_.settle(attempt, st); !s.ok() && s.error().code != "ws.budget.state") {
        unsettled_ = UnsettledAttempt{attempt, s.error().code};
        unsettledSettlement_ = st;
    }
    return resp;
}

Result<LinkedIntent> recordLinkedIntent(RequestJournal& journal, ProviderBudgetPort& port, const ReservationRequest& reservation,
                                        IntentInput intent) {
    if (intent.reserveMicros != 0)
        return Result<LinkedIntent>::fail("ws.journal.invalid", "a request linked to a provider ledger attempt keeps no reservation of its own");
    auto reserved = port.reserve(reservation);
    if (!reserved.ok()) return reserved.error();
    intent.providerAttempt = reserved.value().id;
    auto recorded = journal.recordIntent(intent);
    if (!recorded.ok()) {
        // Released: never dispatched, no charge. A failed release only keeps too much reserved.
        (void)port.settle(reserved.value().id, Settlement{SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "journal.refused"});
        return recorded.error();
    }
    return LinkedIntent{std::move(reserved).take(), std::move(recorded).take()};
}

}  // namespace mg::ws
