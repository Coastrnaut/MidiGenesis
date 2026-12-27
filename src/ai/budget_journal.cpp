// MG-1079 amendment 003: one durable budget journal. See include/midigenesis/ai/budget_journal.h.
#include "midigenesis/ai/budget_journal.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <thread>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace fs = std::filesystem;
using I64 = std::int64_t;

namespace {

constexpr const char* kSchema = "mg.budget_journal/1";
constexpr std::size_t kMaxJournalBytes = std::size_t(256) << 20;

bool addOk(I64 a, I64 b, I64& out) {
    if ((b > 0 && a > std::numeric_limits<I64>::max() - b) || (b < 0 && a < std::numeric_limits<I64>::min() - b)) return false;
    out = a + b;
    return true;
}
bool mulOk(I64 a, I64 b, I64& out) {
    if (a == 0 || b == 0) {
        out = 0;
        return true;
    }
    if (a > 0 ? (b > 0 ? a > std::numeric_limits<I64>::max() / b : b < std::numeric_limits<I64>::min() / a)
              : (b > 0 ? a < std::numeric_limits<I64>::min() / b : a < std::numeric_limits<I64>::max() / b))
        return false;
    out = a * b;
    return true;
}

bool validName(const std::string& s) {
    if (s.empty() || s.size() > 128) return false;
    for (unsigned char c : s)
        if (!(std::isalnum(c) || c == '-' || c == '_' || c == '.')) return false;
    return true;
}

// UTC time from the system clock, civil date by Howard Hinnant's days-to-civil algorithm (no platform calls).
std::string nowUtc() {
    const I64 secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    I64 days = secs / 86400, rem = secs % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    const I64 z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097;
    const I64 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const I64 mp = (5 * doy + 2) / 153, d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9;
    const I64 y = yoe + era * 400 + (m <= 2 ? 1 : 0);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lldZ", static_cast<long long>(y), static_cast<long long>(m),
                  static_cast<long long>(d), static_cast<long long>(rem / 3600), static_cast<long long>(rem % 3600 / 60),
                  static_cast<long long>(rem % 60));
    return buf;
}

std::string ioCode(const std::string& platformCode) {
    if (platformCode == "io.open") return "journal.io_open";
    if (platformCode == "io.flush") return "journal.io_flush";
    if (platformCode == "io.disk_full") return "journal.disk_full";
    return "journal.io_write";
}

// One request or block reservation as rebuilt by replay.
struct Entry {
    std::string pot;
    std::string kind;  // request | block
    I64 reserved = 0;  // part of R
    I64 held = 0;      // part of H
    bool final = false;
    bool uncertain = false;
    std::string parent;  // the block a request was dispatched in (empty for an own request)
    std::string request;  // the caller's name of the request
    I64 cost = 0;         // the charged cost of a settled request
    bool refused = false;
    // MG-1336 (journalRequestDetails only; no check reads them):
    I64 worst = 0;            // the reserved worst case (a block: its whole amount)
    bool dispatched = false;  // moved to H by a dispatch line
    std::string reservedUtc, settledUtc, outcome;  // outcome: the last settle line's outcome
};

struct State {
    JournalHeader header;
    bool headerOk = false;
    std::map<std::string, I64> settled;  // S per pot
    std::map<std::string, I64> quarantinedHeld;
    std::map<std::string, I64> bookedMore;  // per named request, part of `settled`
    std::map<std::string, Entry> entries;
    int lines = 0;  // physical lines, header included
    int quarantined = 0;
    // MG-4833: requests known only from damaged lines, by reservation id: the largest amount that any of their lines names.
    struct Lost {
        std::string pot;
        I64 amount = 0;
        bool whole = false;  // at least one of them is no cut-off write
    };
    std::map<std::string, Lost> lost;
    int unnamedLines = 0;    // damaged lines that name an amount and no reservation id
    int unknownAmounts = 0;  // damaged lines or requests without any readable amount: no reservation until a person decides
    int keysRefused = 0;
    bool endsWithNewline = true;
    bool overflow = false;
};

// The lock is held by the caller for the whole replay-check-append step.
class LockGuard {
public:
    LockGuard(const std::string& name, std::chrono::milliseconds wait) : lock_(name) {
        const auto end = std::chrono::steady_clock::now() + wait;
        for (;;) {
            if (lock_.acquire(false)) {
                held_ = true;
                return;
            }
            if (std::chrono::steady_clock::now() >= end) return;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    bool held() const { return held_; }

private:
    platform::NamedProcessLock lock_;
    bool held_ = false;
};

Status lockTimeout(const fs::path& p) {
    return Status::fail("journal.lock_timeout", "the journal lock for '" + p.generic_string() + "' was not free within the wait");
}

Result<JournalHeader> headerFrom(const Json& j) {
    using R = Result<JournalHeader>;
    if (!j.isObject() || j["schema"].asString() != kSchema) return R::fail("journal.header_invalid", "the first line is not a mg.budget_journal/1 header");
    JournalHeader h;
    auto k = parseRational(j["kappa"].asString());
    if (!k || k.value().num < k.value().den) return R::fail("journal.header_invalid", "kappa must be a rational >= 1");
    h.kappa = k.value();
    if (!j["global_cap_micros"].isInt() || j["global_cap_micros"].asInt() < 0) return R::fail("journal.header_invalid", "global_cap_micros must be an integer >= 0");
    h.globalCapMicros = j["global_cap_micros"].asInt();
    if (!j["pots"].isObject() || j["pots"].asObject().empty()) return R::fail("journal.header_invalid", "pots must be a non-empty object");
    for (const auto& [name, cap] : j["pots"].asObject()) {
        if (!validName(name) || !cap.isInt() || cap.asInt() < 0) return R::fail("journal.header_invalid", "pot '" + name + "' needs a valid name and an integer cap >= 0");
        h.pots[name] = cap.asInt();
    }
    return h;
}

Json headerJson(const JournalHeader& h) {
    Json j = Json::object();
    j["schema"] = kSchema;
    j["kappa"] = h.kappa.str();
    j["global_cap_micros"] = h.globalCapMicros;
    Json pots = Json::object();
    for (const auto& [n, c] : h.pots) pots[n] = c;
    j["pots"] = pots;
    j["created_utc"] = nowUtc();
    return j;
}

// Applies one event line to the state; false means the line is quarantined.
bool apply(State& s, const Json& j) {
    const std::string ev = j["event"].asString();
    const auto amountOf = [&](const char* key, I64& out) {
        if (!j[key].isInt() || j[key].asInt() < 0) return false;
        out = j[key].asInt();
        return true;
    };
    if (ev == "opening") {
        I64 a = 0;
        const std::string pot = j["pot"].asString();
        if (!s.header.pots.count(pot) || !amountOf("amount_micros", a)) return false;
        if (!addOk(s.settled[pot], a, s.settled[pot])) s.overflow = true;
        if (const std::string request = j["request"].asString(); !request.empty() && !addOk(s.bookedMore[request], a, s.bookedMore[request]))
            s.overflow = true;
        return true;
    }
    if (ev == "reserve") {
        I64 a = 0;
        const std::string id = j["id"].asString(), pot = j["pot"].asString(), kind = j["kind"].asString();
        if (id.empty() || s.entries.count(id) || !s.header.pots.count(pot) || (kind != "request" && kind != "block") || !amountOf("amount_micros", a))
            return false;
        s.entries[id] = Entry{pot, kind, a, 0, false, false};
        s.entries[id].request = j["request"].asString();
        s.entries[id].worst = a;
        s.entries[id].reservedUtc = j["utc"].asString();
        return true;
    }
    if (ev == "dispatch") {
        I64 a = 0;
        const std::string id = j["id"].asString(), parent = j["parent"].asString();
        if (!amountOf("amount_micros", a)) return false;
        if (parent.empty()) {
            auto it = s.entries.find(id);
            if (it == s.entries.end() || it->second.kind != "request" || it->second.final || it->second.reserved != a) return false;
            it->second.reserved = 0;
            it->second.held = a;
            it->second.dispatched = true;
            return true;
        }
        auto p = s.entries.find(parent);
        if (p == s.entries.end() || p->second.kind != "block" || s.entries.count(id) || p->second.reserved < a) return false;
        p->second.reserved -= a;
        s.entries[id] = Entry{p->second.pot, "request", 0, a, false, false, parent};
        s.entries[id].worst = a;
        s.entries[id].dispatched = true;
        s.entries[id].reservedUtc = j["utc"].asString();
        return true;
    }
    if (ev == "settle") {
        I64 cost = 0;
        const std::string id = j["id"].asString(), outcome = j["outcome"].asString();
        auto it = s.entries.find(id);
        if (it == s.entries.end() || it->second.kind != "request" || it->second.final || !amountOf("cost_micros", cost)) return false;
        Entry& e = it->second;
        if (outcome == "uncertain") {
            if (e.held == 0) return false;  // only a dispatched request can be uncertain
            e.uncertain = true;
            e.outcome = outcome;
            e.settledUtc = j["utc"].asString();
            return true;
        }
        if (outcome == "charged") {
            if (e.held == 0) return false;
            if (!addOk(s.settled[e.pot], cost, s.settled[e.pot])) s.overflow = true;
            e.cost = cost;
        } else if (outcome == "rate_limited" || outcome == "spend_refused" || outcome == "not_sent") {
            if (cost != 0) return false;
            if (outcome == "spend_refused") ++s.keysRefused;
            e.refused = outcome != "not_sent";
        } else {
            return false;
        }
        e.held = 0;
        e.reserved = 0;
        e.final = true;
        e.uncertain = false;
        e.outcome = outcome;
        e.settledUtc = j["utc"].asString();
        return true;
    }
    if (ev == "release") {
        I64 a = 0;
        auto it = s.entries.find(j["id"].asString());
        if (it == s.entries.end() || it->second.kind != "block" || !amountOf("amount_micros", a) || it->second.reserved < a) return false;
        it->second.reserved -= a;
        if (it->second.reserved == 0) it->second.final = true;
        it->second.settledUtc = j["utc"].asString();
        return true;
    }
    return false;
}

std::set<int> quarantinedLineNumbers(const fs::path& q) {
    std::set<int> out;
    auto text = platform::readLimited(q, kMaxJournalBytes);
    if (!text) return out;
    std::istringstream in(text.value());
    std::string line;
    while (std::getline(in, line))
        if (line.rfind("line ", 0) == 0) out.insert(std::atoi(line.c_str() + 5));
    return out;
}

// The replayed state and the corrupt lines (line number, text) in file order.
struct Replayed {
    State state;
    std::vector<std::pair<int, std::string>> quarantinedLines;
};

// Counts `a` as held on `pot`, or on every pot when the pot is not known (the safe side: never under-counted).
void holdDamaged(State& s, const std::string& pot, I64 a) {
    for (const auto& [p, cap] : s.header.pots)
        if (p == pot || !s.header.pots.count(pot))
            if (!addOk(s.quarantinedHeld[p], a, s.quarantinedHeld[p])) s.overflow = true;
}

// MG-4833 (SWEEP-S S-6): what a set-aside line may have booked. Any amount it still names counts, once per request; `j` is null when
// the line is not whole JSON, and then its fields are read from the text.
void countDamaged(State& s, const Json* j, const std::string& line, bool last) {
    const auto text = [&](const std::string& key) -> std::string {
        if (j && (*j)[key].isString()) return (*j)[key].asString();
        const std::string k = "\"" + key + "\":";
        const auto at = line.find(k);
        if (at == std::string::npos) return {};
        std::size_t i = at + k.size();
        if (i < line.size() && line[i] == '"') {
            const auto end = line.find('"', i + 1);
            return end == std::string::npos ? std::string() : line.substr(i + 1, end - i - 1);
        }
        std::size_t e = i;
        while (e < line.size() && line[e] >= '0' && line[e] <= '9') ++e;
        // a number is readable only when it ends there (a cut or damage inside the digits is not trusted)
        return e > i && e < line.size() && (line[e] == ',' || line[e] == '}') ? line.substr(i, e - i) : std::string();
    };
    const auto amount = [&](const std::string& key) -> I64 {
        if (j && (*j)[key].isInt()) return std::max<I64>(0, (*j)[key].asInt());
        const std::string t = text(key);
        if (t.empty() || t.size() > 18 || t.find_first_not_of("0123456789") != std::string::npos) return 0;
        return std::stoll(t);
    };
    const std::string event = text("event"), id = text("id"), pot = text("pot");
    // Never sent is only a write that was cut off: the last line, or an earlier one that is a clean beginning of a record (the program
    // went on after it). An opening amount is no request, and before the first request a line without a readable event may be one.
    const bool beginning = (line == "{" || line.rfind("{\"", 0) == 0) && line.back() != '}' &&
                           std::none_of(line.begin(), line.end(), [](unsigned char c) { return c < 0x20; });
    const bool cutOff = event != "opening" && (last || (beginning && (!event.empty() || !s.entries.empty())));
    const bool reserve = event == "reserve";
    const I64 a = std::max(amount("amount_micros"), amount("cost_micros"));
    const auto known = s.entries.find(id);
    if (id.empty() || (reserve && known != s.entries.end())) {
        if (a > 0) holdDamaged(s, pot, a), s.unnamedLines += id.empty() ? 1 : 0;
        else if (!cutOff && id.empty()) ++s.unknownAmounts;
        return;
    }
    if (known != s.entries.end()) {  // its reservation still counts at the worst case; only a larger amount is added
        const Entry& e = known->second;
        if (event == "dispatch" && !e.final && a > e.worst) holdDamaged(s, e.pot, a - e.worst);
        return;
    }
    if (s.entries.count(text("parent"))) return;  // inside a block, whose whole amount still counts
    State::Lost& l = s.lost[id];
    if (l.pot.empty()) l.pot = pot;
    l.amount = std::max(l.amount, a);
    l.whole = l.whole || !cutOff;
}

// Pure part of the replay (MG-1336): rebuilds the state from the journal text; `where` names the journal in messages.
// Reads and writes no file.
Result<Replayed> replayText(std::string_view t, const std::string& where) {
    using R = Result<Replayed>;
    Replayed out;
    State& s = out.state;
    s.endsWithNewline = t.empty() || t.back() == '\n';
    std::size_t pos = 0;
    while (pos < t.size()) {
        std::size_t nl = t.find('\n', pos);
        const bool complete = nl != std::string_view::npos;
        std::string line(t.substr(pos, complete ? nl - pos : std::string_view::npos));
        pos = complete ? nl + 1 : t.size();
        if (!line.empty() && line.back() == '\r') line.pop_back();
        ++s.lines;
        if (line.empty() && complete) continue;
        auto j = complete ? Json::parse(line) : Result<Json>::fail("journal.partial", "partial line");
        if (s.lines == 1) {
            if (!j) return R::fail("journal.header_invalid", "the first line of '" + where + "' is not valid JSON");
            auto h = headerFrom(j.value());
            if (!h) return R::fail(h.error().code, h.error().message);
            s.header = h.value();
            s.headerOk = true;
            continue;
        }
        if (j && j.value().isObject() && apply(s, j.value())) continue;
        ++s.quarantined;
        countDamaged(s, j && j.value().isObject() ? &j.value() : nullptr, line, !complete);
        out.quarantinedLines.emplace_back(s.lines, line);
    }
    if (!s.headerOk) return R::fail("journal.header_invalid", "'" + where + "' has no header line");
    for (const auto& [id, l] : s.lost) {
        if (l.amount > 0) holdDamaged(s, l.pot.empty() ? id.substr(0, id.rfind('-')) : l.pot, l.amount);
        else if (l.whole) ++s.unknownAmounts;
    }
    return out;
}

// Replays the whole file. Corrupt lines are copied once to `<journal>.quarantine` and counted; a readable worst case
// of a quarantined line stays held.
Result<State> replay(const fs::path& path) {
    using R = Result<State>;
    std::error_code ec;
    if (!fs::exists(path, ec)) return R::fail("journal.not_found", "no journal at '" + path.generic_string() + "'");
    auto text = platform::readLimited(path, kMaxJournalBytes);
    if (!text) return R::fail(text.error().code == "io.too_large" ? "journal.invalid" : "journal.io_open", text.error().message);
    auto r = replayText(text.value(), path.generic_string());
    if (!r) return R::fail(r.error().code, r.error().message);
    Replayed& rp = r.value();
    if (!rp.quarantinedLines.empty()) {
        fs::path qpath = path;
        qpath += ".quarantine";
        const std::set<int> already = quarantinedLineNumbers(qpath);
        std::string qadd;
        for (const auto& [number, line] : rp.quarantinedLines)
            if (!already.count(number)) qadd += "line " + std::to_string(number) + ": " + line + "\n";
        if (!qadd.empty()) {
            auto st = platform::appendDurable(qpath, qadd);
            if (!st) return R::fail(ioCode(st.error().code), st.error().message);
        }
    }
    return std::move(rp.state);
}

struct Sums {
    I64 S = 0, H = 0, R = 0;
    bool overflow = false;
};

Sums potSums(const State& s, const std::string& pot) {
    Sums out;
    auto it = s.settled.find(pot);
    if (it != s.settled.end()) out.S = it->second;
    auto q = s.quarantinedHeld.find(pot);
    if (q != s.quarantinedHeld.end()) out.H = q->second;
    for (const auto& [id, e] : s.entries) {
        if (e.pot != pot) continue;
        if (!addOk(out.H, e.held, out.H) || !addOk(out.R, e.reserved, out.R)) out.overflow = true;
    }
    return out;
}

Sums globalSums(const State& s) {
    Sums g;
    g.overflow = s.overflow;
    for (const auto& [pot, cap] : s.header.pots) {
        const Sums p = potSums(s, pot);
        if (p.overflow || !addOk(g.S, p.S, g.S) || !addOk(g.H, p.H, g.H) || !addOk(g.R, p.R, g.R)) g.overflow = true;
    }
    return g;
}

// room*den = cap*den - (num*(S+H) + R*den); false on overflow.
bool roomTimesDen(const Rational& k, const Sums& x, I64 cap, I64& out) {
    I64 sh = 0, a = 0, b = 0, c = 0, used = 0;
    if (x.overflow || !addOk(x.S, x.H, sh) || !mulOk(k.num, sh, a) || !mulOk(x.R, k.den, b) || !addOk(a, b, used) || !mulOk(cap, k.den, c)) return false;
    out = c - used;  // both operands are >= 0, no overflow
    return true;
}

JournalTotals totalsOf(const Rational& k, const Sums& x, I64 cap) {
    JournalTotals t;
    t.settled = x.S;
    t.held = x.H;
    t.reserved = x.R;
    t.cap = cap;
    I64 room = 0;
    t.holds = roomTimesDen(k, x, cap, room) && room >= 0;
    return t;
}

Status appendLine(const fs::path& path, const State& s, const Json& line, JournalOptions& options,
                  const Json* second = nullptr) {
    std::string bytes = s.endsWithNewline ? std::string() : std::string("\n");  // never glue onto a partial line
    bytes += line.dump() + "\n";
    if (second) bytes += second->dump() + "\n";  // two lines, one durable append (one flush)
    platform::AppendOptions ao;
    ao.failAt = options.failNextAppend;
    options.failNextAppend = platform::AppendFault::None;
    auto st = platform::appendDurable(path, bytes, ao);
    if (!st) return Status::fail(ioCode(st.error().code), st.error().message);
    return okStatus();
}

Json stampJson(const PriceStamp& p) {
    Json prices = Json::object();
    for (const auto& [n, r] : p.prices) prices[n] = r.str();
    return prices;
}

}  // namespace

std::string settleOutcomeName(SettleOutcome o) {
    switch (o) {
        case SettleOutcome::Charged: return "charged";
        case SettleOutcome::Uncertain: return "uncertain";
        case SettleOutcome::RateLimited: return "rate_limited";
        case SettleOutcome::SpendRefused: return "spend_refused";
        case SettleOutcome::NotSent: return "not_sent";
    }
    return "charged";
}

Result<Rational> parseRational(std::string_view text) {
    using R = Result<Rational>;
    const auto slash = text.find('/');
    if (slash == std::string_view::npos || slash == 0 || slash + 1 >= text.size()) return R::fail("journal.invalid", "a rational is written n/d");
    const auto num = [](std::string_view d, I64& out) {
        if (d.empty() || d.size() > 18) return false;
        out = 0;
        for (char c : d) {
            if (c < '0' || c > '9') return false;
            out = out * 10 + (c - '0');
        }
        return true;
    };
    Rational r;
    if (!num(text.substr(0, slash), r.num) || !num(text.substr(slash + 1), r.den) || r.den == 0) return R::fail("journal.invalid", "a rational is written n/d with d > 0");
    return r;
}

Result<I64> ceilCostMicros(I64 tokens, const Rational& p) {
    using R = Result<I64>;
    if (tokens < 0 || p.num < 0 || p.den <= 0) return R::fail("journal.invalid", "tokens and prices must be non-negative");
    I64 prod = 0;
    if (!mulOk(tokens, p.num, prod)) return R::fail("journal.overflow", "the cost does not fit in 64-bit micro-USD");
    return prod / p.den + (prod % p.den != 0 ? 1 : 0);
}

std::string journalLockName(const fs::path& path) {
    std::error_code ec;
    fs::path abs = fs::absolute(path, ec);
    if (ec) abs = path;
    fs::path canon = fs::weakly_canonical(abs, ec);
    if (ec) canon = abs;
    const std::u8string u = canon.generic_u8string();
    std::string s(u.begin(), u.end());
    // Lower-cased on every platform: two spellings that differ only in case share one lock (over-locking is safe).
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return "mgjournal-" + sha256Hex(s).substr(0, 32);
}

struct JournalAccess {
    static BudgetJournal make(const fs::path& p, const JournalHeader& h, const JournalOptions& o, int q) {
        BudgetJournal j;
        j.path_ = p;
        j.lockName_ = journalLockName(p);
        j.header_ = h;
        j.options_ = o;
        j.quarantinedAtOpen_ = q;
        return j;
    }
    static Result<BudgetJournal> createLocked(const fs::path& path, const JournalHeader& header,
                                              const std::map<std::string, I64>& openings, JournalOptions options) {
        using R = Result<BudgetJournal>;
        std::error_code ec;
        if (fs::exists(path, ec)) return R::fail("journal.exists", "a journal already exists at '" + path.generic_string() + "'");
        if (header.kappa.den <= 0 || header.kappa.num < header.kappa.den) return R::fail("journal.header_invalid", "kappa must be a rational >= 1");
        if (header.globalCapMicros < 0 || header.pots.empty()) return R::fail("journal.header_invalid", "a journal needs a global cap >= 0 and at least one pot");
        for (const auto& [n, c] : header.pots)
            if (!validName(n) || c < 0) return R::fail("journal.header_invalid", "pot '" + n + "' needs a valid name and a cap >= 0");
        std::string bytes = headerJson(header).dump() + "\n";
        for (const auto& [pot, amount] : openings) {
            if (!header.pots.count(pot) || amount < 0) return R::fail("journal.invalid", "opening for unknown pot '" + pot + "' or negative amount");
            if (amount == 0) continue;
            Json o = Json::object();
            o["event"] = "opening";
            o["pot"] = pot;
            o["amount_micros"] = amount;
            o["utc"] = nowUtc();
            bytes += o.dump() + "\n";
        }
        platform::AppendOptions ao;
        ao.failAt = options.failNextAppend;
        options.failNextAppend = platform::AppendFault::None;
        // MG-4833: whole or not at all. A full disk or a kill leaves only the working name, which nobody reads and the next try removes.
        fs::path tmp = path;
        tmp += ".new";
        fs::remove(tmp, ec);
        auto st = platform::appendDurable(tmp, bytes, ao);
        if (st) st = platform::placeNewFile(tmp, path);
        if (!st && st.error().code == "io.no_exclusive_rename") {  // this disk can't refuse a taken name by itself; the journal's lock is held
            fs::rename(tmp, path, ec);
            if (!ec) st = okStatus();
        }
        std::error_code left;
        fs::remove(tmp, left);
        if (!st && st.error().code == "io.exists") return R::fail("journal.exists", "a journal already exists at '" + path.generic_string() + "'");
        if (!st) return R::fail(ioCode(st.error().code), st.error().message);
        return make(path, header, options, 0);
    }
};

Result<BudgetJournal> BudgetJournal::create(const fs::path& path, const JournalHeader& header,
                                            const std::map<std::string, I64>& openings, const JournalOptions& options) {
    LockGuard g(journalLockName(path), options.lockWait);
    if (!g.held()) return Result<BudgetJournal>(lockTimeout(path).error());
    return JournalAccess::createLocked(path, header, openings, options);
}

Result<BudgetJournal> BudgetJournal::open(const fs::path& path, const JournalOptions& options) {
    using R = Result<BudgetJournal>;
    LockGuard g(journalLockName(path), options.lockWait);
    if (!g.held()) return R(lockTimeout(path).error());
    auto s = replay(path);
    if (!s) return R::fail(s.error().code, s.error().message);
    return JournalAccess::make(path, s.value().header, options, s.value().quarantined);
}

Result<BudgetJournal> BudgetJournal::openOrCreate(const fs::path& path, const JournalHeader& header,
                                                  const std::map<std::string, I64>& openings, const JournalOptions& options) {
    using R = Result<BudgetJournal>;
    LockGuard g(journalLockName(path), options.lockWait);
    if (!g.held()) return R(lockTimeout(path).error());
    std::error_code ec;
    if (!fs::exists(path, ec)) return JournalAccess::createLocked(path, header, openings, options);
    auto s = replay(path);
    if (!s) return R::fail(s.error().code, s.error().message);
    return JournalAccess::make(path, s.value().header, options, s.value().quarantined);
}

namespace {

// Shared body of reserveRequest/reserveBlock (lock held by the caller).
Result<std::string> reserveLocked(const fs::path& path, JournalOptions& options, const std::string& pot, const std::string& kind,
                                  const std::string& blockId, const std::string& blockKind, I64 amount,
                                  const std::optional<I64>& headroom, const PriceStamp& stamp,
                                  const std::optional<I64>& potCapOverride = std::nullopt, bool dispatchToo = false,
                                  const std::string& request = {}) {
    using R = Result<std::string>;
    auto st = replay(path);
    if (!st) return R::fail(st.error().code, st.error().message);
    const State& s = st.value();
    if (s.unknownAmounts > 0)
        return R::fail("journal.amount_unknown", std::to_string(s.unknownAmounts) + " damaged amounts in '" + path.generic_string() + "' can't be read");
    if (!s.header.pots.count(pot)) return R::fail("journal.invalid", "unknown pot '" + pot + "'");
    if (amount < 0) return R::fail("journal.invalid", "a reservation amount must be >= 0");
    if (potCapOverride && *potCapOverride < 0) return R::fail("journal.invalid", "a pot cap must be >= 0");
    const I64 potCap = potCapOverride ? std::min(*potCapOverride, s.header.pots.at(pot)) : s.header.pots.at(pot);
    if (kind == "block" && !validName(blockId)) return R::fail("journal.invalid", "a block needs a valid block id");
    const Rational& k = s.header.kappa;
    I64 need = 0, roomP = 0, roomG = 0;
    const Sums p = potSums(s, pot), g = globalSums(s);
    if (!mulOk(amount, k.den, need) || !roomTimesDen(k, p, potCap, roomP) || !roomTimesDen(k, g, s.header.globalCapMicros, roomG))
        return R::fail("journal.overflow", "the reservation does not fit in 64-bit micro-USD arithmetic");
    if (roomP < need) return R::fail("journal.over_pot", "pot '" + pot + "' has no room for " + std::to_string(amount) + " micro-USD");
    if (roomG < need) return R::fail("journal.over_global", "the global operating cap has no room for " + std::to_string(amount) + " micro-USD");
    if (headroom) {
        I64 hk = 0, rhs = 0, lhs = 0;
        if (!mulOk(k.num, g.H, hk) || !addOk(need, hk, rhs) || !mulOk(*headroom, k.den, lhs)) return R::fail("journal.overflow", "the headroom check overflows");
        if (lhs < rhs) return R::fail("journal.headroom", "the verified key headroom does not cover the block plus kappa times the held amount");
    }
    const std::string id = pot + "-" + std::to_string(s.lines + 1);
    Json j = Json::object();
    j["event"] = "reserve";
    j["id"] = id;
    j["pot"] = pot;
    j["kind"] = kind;
    if (!request.empty()) j["request"] = request;
    if (kind == "block") {
        j["block_id"] = blockId;
        j["block_kind"] = blockKind;
    }
    j["amount_micros"] = amount;
    j["price_table_date"] = stamp.tableDate;
    j["price_table_sha256"] = stamp.tableSha256;
    j["prices"] = stampJson(stamp);
    j["utc"] = nowUtc();
    Json d = Json::object();
    if (dispatchToo) {  // reserveAndDispatch: the dispatch line goes in the same flushed append
        d["event"] = "dispatch";
        d["id"] = id;
        d["amount_micros"] = amount;
        d["utc"] = j["utc"];
    }
    auto a = appendLine(path, s, j, options, dispatchToo ? &d : nullptr);
    if (!a) return R::fail(a.error().code, a.error().message);
    return id;
}

}  // namespace

Result<std::string> BudgetJournal::reserveRequest(const std::string& pot, I64 worstMicros, const PriceStamp& stamp,
                                                  std::optional<I64> potCapMicros) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return Result<std::string>(lockTimeout(path_).error());
    return reserveLocked(path_, options_, pot, "request", {}, {}, worstMicros, std::nullopt, stamp, potCapMicros);
}

Result<std::string> BudgetJournal::reserveAndDispatch(const std::string& pot, I64 worstMicros, const PriceStamp& stamp,
                                                      std::optional<I64> potCapMicros, const std::string& request) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return Result<std::string>(lockTimeout(path_).error());
    return reserveLocked(path_, options_, pot, "request", {}, {}, worstMicros, std::nullopt, stamp, potCapMicros, true, request);
}

Result<std::string> BudgetJournal::reserveBlock(const std::string& pot, const std::string& blockId, const std::string& blockKind,
                                                I64 amountMicros, I64 verifiedHeadroomMicros, const PriceStamp& stamp) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return Result<std::string>(lockTimeout(path_).error());
    return reserveLocked(path_, options_, pot, "block", blockId, blockKind, amountMicros, verifiedHeadroomMicros, stamp);
}

Status BudgetJournal::dispatch(const std::string& requestId) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return lockTimeout(path_);
    auto st = replay(path_);
    if (!st) return Status::fail(st.error().code, st.error().message);
    auto it = st.value().entries.find(requestId);
    if (it == st.value().entries.end() || it->second.kind != "request") return Status::fail("journal.unknown_id", "no request reservation '" + requestId + "'");
    if (it->second.final || it->second.held > 0) return Status::fail("journal.already_settled", "request '" + requestId + "' was already dispatched or settled");
    Json j = Json::object();
    j["event"] = "dispatch";
    j["id"] = requestId;
    j["amount_micros"] = it->second.reserved;
    j["utc"] = nowUtc();
    return appendLine(path_, st.value(), j, options_);
}

Result<std::string> BudgetJournal::dispatchInBlock(const std::string& blockId, I64 worstMicros) {
    using R = Result<std::string>;
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return R(lockTimeout(path_).error());
    auto st = replay(path_);
    if (!st) return R::fail(st.error().code, st.error().message);
    const State& s = st.value();
    auto it = s.entries.find(blockId);
    if (it == s.entries.end() || it->second.kind != "block") return R::fail("journal.unknown_id", "no block reservation '" + blockId + "'");
    if (worstMicros < 0) return R::fail("journal.invalid", "a worst case must be >= 0");
    if (it->second.reserved < worstMicros) return R::fail("journal.over_pot", "block '" + blockId + "' has less reserved amount left than the request's worst case");
    const std::string id = it->second.pot + "-" + std::to_string(s.lines + 1);
    Json j = Json::object();
    j["event"] = "dispatch";
    j["id"] = id;
    j["parent"] = blockId;
    j["amount_micros"] = worstMicros;
    j["utc"] = nowUtc();
    auto a = appendLine(path_, s, j, options_);
    if (!a) return R::fail(a.error().code, a.error().message);
    return id;
}

Status BudgetJournal::settle(const std::string& requestId, SettleOutcome outcome, I64 costMicros, const std::string& request) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return lockTimeout(path_);
    auto st = replay(path_);
    if (!st) return Status::fail(st.error().code, st.error().message);
    auto it = st.value().entries.find(requestId);
    if (it == st.value().entries.end() || it->second.kind != "request") return Status::fail("journal.unknown_id", "no request '" + requestId + "'");
    const Entry& e = it->second;
    if (!request.empty() && e.request != request) return Status::fail("journal.unknown_id", "the reservation '" + requestId + "' belongs to another request than '" + request + "'");
    if (e.final) return Status::fail("journal.already_settled", "request '" + requestId + "' is already settled");
    if (costMicros < 0) return Status::fail("journal.invalid", "a cost must be >= 0");
    const bool dispatched = e.held > 0;
    if ((outcome == SettleOutcome::Charged || outcome == SettleOutcome::Uncertain) && !dispatched)
        return Status::fail("journal.invalid", "request '" + requestId + "' was not dispatched");
    if (outcome == SettleOutcome::Uncertain && e.uncertain) return okStatus();  // already recorded as uncertain
    if (outcome != SettleOutcome::Charged) costMicros = 0;
    Json j = Json::object();
    j["event"] = "settle";
    j["id"] = requestId;
    j["outcome"] = settleOutcomeName(outcome);
    j["cost_micros"] = costMicros;
    if (outcome == SettleOutcome::SpendRefused) j["key_refused"] = true;
    j["utc"] = nowUtc();
    return appendLine(path_, st.value(), j, options_);  // flushed: the caller records the same answer elsewhere too
}

Status BudgetJournal::bookMore(const std::string& pot, I64 micros, const std::string& request) {
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return lockTimeout(path_);
    auto st = replay(path_);
    if (!st) return Status::fail(st.error().code, st.error().message);
    if (!st.value().header.pots.count(pot) || micros <= 0) return Status::fail("journal.invalid", "a correction needs a known pot and an amount above 0");
    Json j = Json::object();
    j["event"] = "opening";
    j["pot"] = pot;
    j["amount_micros"] = micros;
    if (!request.empty()) j["request"] = request;
    j["utc"] = nowUtc();
    return appendLine(path_, st.value(), j, options_);
}

Result<I64> BudgetJournal::releaseRemainder(const std::string& blockId) {
    using R = Result<I64>;
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return R(lockTimeout(path_).error());
    auto st = replay(path_);
    if (!st) return R::fail(st.error().code, st.error().message);
    auto it = st.value().entries.find(blockId);
    if (it == st.value().entries.end() || it->second.kind != "block") return R::fail("journal.unknown_id", "no block reservation '" + blockId + "'");
    const I64 rest = it->second.reserved;
    if (rest == 0) return I64{0};
    Json j = Json::object();
    j["event"] = "release";
    j["id"] = blockId;
    j["amount_micros"] = rest;
    j["utc"] = nowUtc();
    auto a = appendLine(path_, st.value(), j, options_);
    if (!a) return R::fail(a.error().code, a.error().message);
    return rest;
}

Result<BlockState> BudgetJournal::blockState(const std::string& blockReservationId) {
    using R = Result<BlockState>;
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return R(lockTimeout(path_).error());
    auto st = replay(path_);
    if (!st) return R::fail(st.error().code, st.error().message);
    const State& s = st.value();
    auto it = s.entries.find(blockReservationId);
    if (it == s.entries.end() || it->second.kind != "block") return R::fail("journal.unknown_id", "no block reservation '" + blockReservationId + "'");
    BlockState b;
    b.reserved = it->second.reserved;
    b.released = it->second.final;
    for (const auto& [id, e] : s.entries)
        if (e.parent == blockReservationId && !e.final && e.held > 0) {
            b.held += e.held;
            b.heldRequests.push_back(id);
        }
    return b;
}

namespace {
Result<JournalReadOut> readOutOf(const State& s) {
    using R = Result<JournalReadOut>;
    JournalReadOut out;
    for (const auto& [pot, cap] : s.header.pots) out.pots[pot] = totalsOf(s.header.kappa, potSums(s, pot), cap);
    out.global = totalsOf(s.header.kappa, globalSums(s), s.header.globalCapMicros);
    out.quarantined = s.quarantined;
    out.keysRefused = s.keysRefused;
    for (const auto& [id, e] : s.entries)
        if (e.uncertain || (e.held > 0 && !e.final)) ++out.uncertain;
    for (const auto& [id, e] : s.entries) {
        if (e.request.empty()) continue;
        JournalRequest& r = out.requests[e.request];
        for (const I64 part : {e.held, e.reserved, e.cost})
            if (!addOk(r.micros, part, r.micros)) return R::fail("journal.overflow", "a request's amount does not fit in 64-bit micro-USD arithmetic");
        r.refused = r.refused || e.refused;
    }
    for (const auto& [request, more] : s.bookedMore) {
        JournalRequest& r = out.requests[request];
        if (!addOk(r.micros, more, r.micros)) return R::fail("journal.overflow", "a request's amount does not fit in 64-bit micro-USD arithmetic");
    }
    return out;
}
}  // namespace

Result<JournalReadOut> BudgetJournal::readOut() {
    using R = Result<JournalReadOut>;
    LockGuard g(lockName_, options_.lockWait);
    if (!g.held()) return R(lockTimeout(path_).error());
    auto st = replay(path_);
    if (!st) return R::fail(st.error().code, st.error().message);
    return readOutOf(st.value());
}

// MG-4716: the replay of open() + readOut() with every write step left out: no journal lock, no quarantine copy, no file made.
Result<JournalReadOut> BudgetJournal::readTotalsNoWrite(const fs::path& path) {
    using R = Result<JournalReadOut>;
    std::error_code ec;
    const bool there = fs::exists(path, ec);
    // MG-4716 ruling 329 (G-code 3, FR-008): only a journal known not to exist is "not found"; a failed check is unreadable.
    if (ec) return R::fail("journal.unreadable", "the journal at '" + path.generic_string() + "' could not be checked (" + ec.message() + ")");
    if (!there) return R::fail("journal.not_found", "no journal at '" + path.generic_string() + "'");
    auto text = platform::readLimited(path, kMaxJournalBytes);
    if (!text) return R::fail(text.error().code == "io.too_large" ? "journal.invalid" : "journal.io_open", text.error().message);
    auto r = replayText(text.value(), path.generic_string());
    if (!r) return R::fail(r.error().code, r.error().message);
    return readOutOf(r.value().state);
}

std::string journalRequestStateName(JournalRequestState s) {
    switch (s) {
        case JournalRequestState::Reserved: return "reserved";
        case JournalRequestState::Dispatched: return "dispatched";
        case JournalRequestState::Charged: return "charged";
        case JournalRequestState::Uncertain: return "uncertain";
        case JournalRequestState::RateLimited: return "rate_limited";
        case JournalRequestState::SpendRefused: return "spend_refused";
        case JournalRequestState::NotSent: return "not_sent";
        case JournalRequestState::Released: return "released";
    }
    return "reserved";
}

JournalLook lookAtJournal(std::string_view bytes) {
    JournalLook out;
    auto r = bytes.size() > kMaxJournalBytes ? Result<Replayed>::fail("journal.invalid", "too large") : replayText(bytes, "the journal");
    if (!r) {
        const std::string first(bytes.substr(0, bytes.find('\n')));
        const auto h = Json::parse(first);
        const bool newer = h && h.value()["schema"].asString().rfind("mg.budget_journal/", 0) == 0 && h.value()["schema"].asString() != kSchema;
        out.problem = newer ? "a newer version of MidiGenesis wrote it" : "it is damaged";
        out.counted = false;
        const auto nl = bytes.find('\n');
        if (newer || bytes.size() > kMaxJournalBytes || nl == std::string_view::npos || nl + 1 == bytes.size()) return out;
        // Only the first line is lost: what the lines after it name still counts (with the pots that they name).
        JournalHeader wide;
        wide.globalCapMicros = std::numeric_limits<I64>::max();
        const std::string rest(h && h.value().isObject() && h.value()["event"].isString() ? bytes : bytes.substr(nl + 1));
        static const std::string kPotKey = "\"pot\":\"";
        for (auto at = rest.find(kPotKey); at != std::string::npos; at = rest.find(kPotKey, at + 1)) {
            const std::string pot = rest.substr(at + kPotKey.size(), std::min<std::size_t>(rest.find('"', at + kPotKey.size()), rest.size()) - at - kPotKey.size());
            if (validName(pot)) wide.pots[pot] = wide.globalCapMicros;
        }
        if (wide.pots.empty()) wide.pots["unknown"] = wide.globalCapMicros;
        const JournalLook body = lookAtJournal(headerJson(wide).dump() + "\n" + rest);
        out.bookedMicros = body.bookedMicros;
        out.damagedLines = body.damagedLines;
        out.requests = body.requests;
        out.unknownAmounts = body.unknownAmounts;
        out.counted = body.counted;
        out.booked = body.booked;
        out.unnamedLines = body.unnamedLines;
        return out;
    }
    const State& s = r.value().state;
    out.damagedLines = s.quarantined;
    out.unknownAmounts = s.unknownAmounts;
    out.kappaIsOne = s.header.kappa.num == s.header.kappa.den;
    for (const auto& [id, e] : s.entries) out.requests += e.kind == "request" ? 1 : 0;
    for (const auto& [id, l] : s.lost) out.requests += l.amount > 0 ? 1 : 0;
    for (const auto& [id, e] : s.entries) out.booked[id] = e.request;
    for (const auto& [id, l] : s.lost)
        if (l.amount > 0) out.booked.emplace(id, std::string());
    out.unnamedLines = s.unnamedLines;
    const Sums g = globalSums(s);
    I64 sh = 0;
    if (g.overflow || !addOk(g.S, g.H, sh) || !addOk(sh, g.R, out.bookedMicros)) {
        out.bookedMicros = 0;
        out.problem = "it is damaged";
    } else if (s.unknownAmounts > 0) {
        out.problem = s.unknownAmounts == 1 ? "it is damaged: 1 amount can't be read"
                                            : "it is damaged: " + std::to_string(s.unknownAmounts) + " amounts can't be read";
    }
    return out;
}

Result<JournalDetails> journalRequestDetails(std::string_view bytes) {
    using R = Result<JournalDetails>;
    if (bytes.size() > kMaxJournalBytes) return R::fail("journal.invalid", "the journal is larger than the read limit");
    auto r = replayText(bytes, "the journal");
    if (!r) return R::fail(r.error().code, r.error().message);
    const State& s = r.value().state;
    if (s.overflow) return R::fail("journal.overflow", "the journal's amounts do not fit in 64-bit micro-USD arithmetic");
    JournalDetails out;
    out.header = s.header;
    out.bookedMore = s.bookedMore;
    out.quarantined = s.quarantined;
    out.damaged = s.quarantined > 0;
    for (const auto& [id, e] : s.entries) {
        JournalRequestDetail d;
        d.id = id;
        d.request = e.request;
        d.pot = e.pot;
        d.kind = e.kind;
        d.parent = e.parent;
        d.dispatched = e.dispatched;
        d.worstMicros = e.worst;
        d.heldMicros = e.held;
        d.reservedMicros = e.reserved;
        d.costMicros = e.cost;
        d.reservedUtc = e.reservedUtc;
        d.settledUtc = e.settledUtc;
        if (!e.request.empty()) {
            const auto more = s.bookedMore.find(e.request);
            if (more != s.bookedMore.end()) d.bookedMoreMicros = more->second;
        }
        if (e.kind == "block") {
            d.state = e.final ? JournalRequestState::Released : JournalRequestState::Reserved;
        } else if (e.final) {
            d.state = e.outcome == "charged"        ? JournalRequestState::Charged
                      : e.outcome == "rate_limited"  ? JournalRequestState::RateLimited
                      : e.outcome == "spend_refused" ? JournalRequestState::SpendRefused
                                                     : JournalRequestState::NotSent;
        } else if (e.uncertain) {
            d.state = JournalRequestState::Uncertain;
        } else {
            d.state = e.held > 0 || e.dispatched ? JournalRequestState::Dispatched : JournalRequestState::Reserved;
        }
        out.requests.push_back(std::move(d));
    }
    return out;
}

}  // namespace mg::ai
