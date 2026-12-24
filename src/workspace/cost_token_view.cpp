// Cost and token view (MG-463). See include/midigenesis/workspace/cost_token_view.h.
#include "midigenesis/workspace/cost_token_view.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/json.h"

namespace mg::ws {

namespace {
constexpr std::size_t kEventScan = 100000;
constexpr std::size_t kAuditScan = 100000;

bool released(const ProviderAttemptRecord& a) {
    return a.state == AttemptState::FailedUnsent || (a.state == AttemptState::Cancelled && !a.dispatched);
}
bool chargedAtReservation(const ProviderAttemptRecord& a) {
    switch (a.state) {
        case AttemptState::Reserved:
        case AttemptState::Dispatched:
        case AttemptState::Uncertain: return true;
        default: return !a.usageKnown;
    }
}

std::string withThousands(std::int64_t v) { return std::to_string(v); }

CapRow makeCap(std::string scope, CapDimension d, std::int64_t limit, std::int64_t settled, std::int64_t held, int unknownCost) {
    CapRow c;
    c.scope = std::move(scope);
    c.dimension = d;
    c.limited = limit > 0;
    c.limit = limit;
    c.settled = settled;
    c.held = held;
    if (c.limited) c.remaining = std::max<std::int64_t>(0, limit - settled - held);
    c.upperBound = d == CapDimension::Cost && unknownCost > 0;
    return c;
}

void addCaps(std::vector<CapRow>& out, const std::string& scope, const BudgetLimitValues& l, const std::vector<CostAttemptRow>& rows) {
    std::int64_t sReq = 0, sIn = 0, sOut = 0, sCost = 0, hReq = 0, hIn = 0, hOut = 0, hCost = 0;
    int unknown = 0;
    for (const auto& r : rows) {
        auto& req = r.open ? hReq : sReq;
        auto& in = r.open ? hIn : sIn;
        auto& out2 = r.open ? hOut : sOut;
        auto& cost = r.open ? hCost : sCost;
        req += r.charge.requests;
        in += r.charge.inputTokens;
        out2 += r.charge.outputTokens;
        if (r.charge.costMicros) cost += *r.charge.costMicros;
        else ++unknown;
    }
    out.push_back(makeCap(scope, CapDimension::Requests, l.maxRequests, sReq, hReq, unknown));
    out.push_back(makeCap(scope, CapDimension::InputTokens, l.maxInputTokens, sIn, hIn, unknown));
    out.push_back(makeCap(scope, CapDimension::OutputTokens, l.maxOutputTokens, sOut, hOut, unknown));
    out.push_back(makeCap(scope, CapDimension::Cost, l.maxCostMicros, sCost, hCost, unknown));
}

std::string dimensionLabel(CapDimension d) {
    switch (d) {
        case CapDimension::Requests: return "requests";
        case CapDimension::InputTokens: return "input tokens";
        case CapDimension::OutputTokens: return "output tokens";
        case CapDimension::Cost: return "cost";
        case CapDimension::TotalTokens: return "tokens in all";
    }
    return "requests";
}
}  // namespace

std::string_view tokenSourceName(TokenSource s) {
    switch (s) {
        case TokenSource::Reported: return "reported";
        case TokenSource::ReservedEstimate: return "reserved_estimate";
        case TokenSource::None: return "none";
    }
    return "none";
}

std::string_view costSourceName(CostSource s) {
    switch (s) {
        case CostSource::Estimate: return "estimate";
        case CostSource::ReservedEstimate: return "reserved_estimate";
        case CostSource::Unknown: return "unknown";
        case CostSource::None: return "none";
    }
    return "none";
}

std::string_view capDimensionName(CapDimension d) {
    switch (d) {
        case CapDimension::Requests: return "requests";
        case CapDimension::InputTokens: return "input_tokens";
        case CapDimension::OutputTokens: return "output_tokens";
        case CapDimension::Cost: return "cost";
        case CapDimension::TotalTokens: return "total_tokens";
    }
    return "requests";
}

std::string formatCostMicros(std::optional<std::int64_t> micros, std::string_view currency) {
    if (!micros) return "unknown";
    std::int64_t v = *micros;
    const bool negative = v < 0;
    if (negative) v = -v;
    std::string frac = std::to_string(v % 1000000);
    frac.insert(0, 6 - frac.size(), '0');
    while (frac.size() > 2 && frac.back() == '0') frac.pop_back();
    std::string out = (negative ? "-" : "") + std::to_string(v / 1000000) + "." + frac;
    if (!currency.empty()) out += " " + std::string(currency);
    return out;
}

std::string capText(const CapRow& c, std::string_view currency, int unknownCostAttempts) {
    const bool cost = c.dimension == CapDimension::Cost;
    auto num = [&](std::int64_t v) { return cost ? formatCostMicros(v, currency) : withThousands(v); };
    std::string t = c.scope + " " + dimensionLabel(c.dimension) + ": ";
    const std::int64_t used = c.settled + c.held;
    if (!c.limited) {
        t += "no limit (" + num(used) + (cost ? " estimate" : "") + " used";
        if (c.held > 0) t += ", " + num(c.held) + " held by open requests";
        if (cost && unknownCostAttempts > 0)
            t += ", " + std::to_string(unknownCostAttempts) + (unknownCostAttempts == 1 ? " attempt" : " attempts") + " with unknown cost not included";
        return t + ")";
    }
    t += num(used) + (cost ? " estimate" : "") + " used";
    if (c.held > 0) t += " (" + num(c.held) + " held by open requests)";
    t += " of " + num(c.limit) + ", ";
    if (c.upperBound) t += "at most " + num(c.remaining.value_or(0)) + " left (unknown costs not included)";
    else t += num(c.remaining.value_or(0)) + " left";
    return t;
}

std::string totalsText(const CostTokenView& v) {
    if (!v.budgetExists) return "No AI budget is recorded for " + v.label + ".";
    const auto& u = v.totals;
    std::string t = std::to_string(u.attempts) + " recorded attempts, " + std::to_string(u.requests) + " counted requests, " +
                    std::to_string(u.inputTokens) + " input and " + std::to_string(u.outputTokens) + " output tokens counted; cost " +
                    formatCostMicros(u.knownCostMicros, v.currency) + " estimate from your prices";
    if (u.unknownCostAttempts > 0)
        t += " (a lower bound: " + std::to_string(u.unknownCostAttempts) + (u.unknownCostAttempts == 1 ? " attempt has" : " attempts have") +
             " an unknown cost)";
    if (u.openAttempts > 0) t += "; " + std::to_string(u.openAttempts) + " open (held at their reservation)";
    if (u.uncertainAttempts > 0) t += "; " + std::to_string(u.uncertainAttempts) + " uncertain (charged at their reservation)";
    if (u.overruns > 0) t += "; " + std::to_string(u.overruns) + " used more than reserved";
    return t + ". The provider's bill is not known here.";
}

Result<CostTokenView> costTokenView(WorkspaceStore& store, std::string_view label) {
    if (label.empty() || label.size() > 64) return Result<CostTokenView>::fail("ws.budget.label", "a budget label has 1 to 64 bytes");
    auto rdr = store.read();
    if (!rdr.ok()) return rdr.error();
    auto& rd = *rdr.value();
    CostTokenView v;
    v.label = std::string(label);
    auto sb = rd.sessionBudget(label);
    if (!sb.ok()) return sb.error();
    if (!sb.value()) return v;
    const auto session = *sb.value();
    v.budgetExists = true;
    v.limits = session.limits;
    v.currency = session.limits.currency;
    auto attempts = rd.providerAttempts(session.id);
    if (!attempts.ok()) return attempts.error();
    auto roles = rd.roleBudgets(session.id);
    if (!roles.ok()) return roles.error();
    for (const auto& a : attempts.value()) {
        CostAttemptRow r;
        r.record = a;
        r.charge = attemptCharge(a);
        r.open = a.state == AttemptState::Reserved || a.state == AttemptState::Dispatched;
        if (released(a)) {
            r.tokenSource = TokenSource::None;
            r.costSource = CostSource::None;
        } else {
            const bool atReservation = chargedAtReservation(a);
            r.tokenSource = atReservation ? TokenSource::ReservedEstimate : TokenSource::Reported;
            if (!r.charge.costMicros) r.costSource = CostSource::Unknown;
            else r.costSource = (!atReservation && a.costMicros) ? CostSource::Estimate : CostSource::ReservedEstimate;
        }
        v.attempts.push_back(std::move(r));
    }
    v.totals = sumUsage(attempts.value());
    v.totals.currency = v.currency;
    addCaps(v.caps, "session", session.limits, v.attempts);
    for (const auto& rb : roles.value()) {
        std::vector<CostAttemptRow> mine;
        for (const auto& r : v.attempts)
            if (r.record.roleBudget && *r.record.roleBudget == rb.id) mine.push_back(r);
        addCaps(v.caps, rb.role, rb.limits, mine);
    }
    std::map<std::string, ProviderShare> shares;
    for (const auto& r : v.attempts) {
        auto& s = shares[r.record.providerProfile];
        s.providerProfile = r.record.providerProfile;
        ++s.attempts;
        s.requests += r.charge.requests;
        s.inputTokens += r.charge.inputTokens;
        s.outputTokens += r.charge.outputTokens;
        if (r.charge.costMicros) s.knownCostMicros += *r.charge.costMicros;
        else ++s.unknownCostAttempts;
    }
    for (auto& [k, s] : shares) v.shares.push_back(std::move(s));
    return v;
}

std::vector<CapRow> capsUnderLimits(const CostTokenView& v, const OutsideLimits& l) {
    AttemptCharge settled, held;
    settled.costMicros = held.costMicros = 0;
    int unknown = 0;
    for (const auto& r : v.attempts) {
        auto& to = r.open ? held : settled;
        to.requests += r.charge.requests;
        to.inputTokens += r.charge.inputTokens;
        to.outputTokens += r.charge.outputTokens;
        if (r.charge.costMicros) *to.costMicros += *r.charge.costMicros;
        else ++unknown;
    }
    return {makeCap("session", CapDimension::Requests, l.requests, settled.requests, held.requests, unknown),
            makeCap("session", CapDimension::TotalTokens, l.totalTokens, settled.inputTokens + settled.outputTokens, held.inputTokens + held.outputTokens, unknown),
            makeCap("session", CapDimension::Cost, l.costMicros, *settled.costMicros, *held.costMicros, unknown)};
}

Result<std::vector<BudgetPeriod>> budgetPeriods(WorkspaceStore& store, const std::vector<std::string>& configured) {
    auto rdr = store.read();
    if (!rdr.ok()) return rdr.error();
    auto& rd = *rdr.value();
    std::map<std::string, std::string> found;  // label -> first source
    auto add = [&](const std::string& label, const char* source) {
        if (label.empty() || label.size() > 64) return;
        found.emplace(label, source);
    };
    auto events = rd.events(kEventScan);
    if (!events.ok()) return events.error();
    for (const auto& e : events.value()) {
        if (e.kind != "budget.renewed") continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) continue;
        const Json& o = j.value();
        if (!o.isObject()) continue;
        if (o["from"].isString()) add(o["from"].asString(), "renewal");
        if (o["to"].isString()) add(o["to"].asString(), "renewal");
    }
    auto stored = rd.sessionBudgets();  // MG-466: every stored budget period
    if (!stored.ok()) return stored.error();
    for (const auto& b : stored.value()) add(b.sessionLabel, "stored");
    auto audit = rd.providerAuditEntries(kAuditScan);
    if (!audit.ok()) return audit.error();
    for (const auto& a : audit.value()) add(a.sessionLabel, "audit");
    for (const auto& c : configured) add(c, "configured");
    std::vector<BudgetPeriod> out;
    for (const auto& [label, source] : found) {
        auto sb = rd.sessionBudget(label);
        if (!sb.ok()) return sb.error();
        out.push_back(BudgetPeriod{label, sb.value().has_value(), source});
    }
    return out;
}

CostAttribution costAttribution(const CostTokenView& v) {
    CostAttribution a;
    for (const auto& r : v.attempts) {
        switch (r.costSource) {
            case CostSource::Estimate:
                a.reportedMicros += r.charge.costMicros.value_or(0);
                ++a.reportedAttempts;
                break;
            case CostSource::ReservedEstimate:
                a.reservedMicros += r.charge.costMicros.value_or(0);
                ++a.reservedAttempts;
                break;
            case CostSource::Unknown: ++a.unknownAttempts; break;
            case CostSource::None: continue;  // released: in no bucket and not completed
        }
        if (r.record.state == AttemptState::Completed && r.record.failureCode.empty()) ++a.completed;
    }
    a.lowerBound = a.unknownAttempts > 0;
    if (a.completed > 0) a.perCompletedMicros = (a.reportedMicros + a.reservedMicros) / a.completed;
    a.line = "cost by source: " + formatCostMicros(a.reportedMicros, v.currency) + " from reported usage (" + std::to_string(a.reportedAttempts) +
             " attempts), " + formatCostMicros(a.reservedMicros, v.currency) + " at the reservation (" + std::to_string(a.reservedAttempts) +
             " attempts), " + std::to_string(a.unknownAttempts) + " with an unknown cost; ";
    if (!a.perCompletedMicros) a.line += "none (0 completed)";
    else
        a.line += std::string(a.lowerBound ? "at least " : "") + formatCostMicros(a.perCompletedMicros, v.currency) +
                  " per completed attempt over " + std::to_string(a.completed) + " completed";
    return a;
}

}  // namespace mg::ws
