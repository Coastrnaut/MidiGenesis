// MG-1079 amendment 003: core.budget_journal_faults. Offline, 0 sends, no key file. Starts copies of itself as child
// processes for the race, crash and lock cases (`--self <this program>` is passed by CTest).
//
//   mg_budget_journal_check --self <exe> --work <dir>          run every case
//   mg_budget_journal_check --child <mode> <journal> [args]     child modes (below)
//   mg_budget_journal_check --zero-send-fixture <journal>       B2 record run (reserve, dispatch, settle not_sent)
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;
using mg::ai::BudgetJournal;
using mg::ai::JournalHeader;
using mg::ai::PriceStamp;
using mg::ai::SettleOutcome;
using I64 = std::int64_t;

namespace {

int g_fail = 0;
std::string g_self;
fs::path g_work;

#define CHECK(cond)                                                                                  \
    do {                                                                                             \
        if (!(cond)) {                                                                               \
            ++g_fail;                                                                                \
            std::cout << "  CHECK failed: " #cond " (line " << __LINE__ << ")" << std::endl;        \
        }                                                                                            \
    } while (0)

PriceStamp stamp(const std::string& date = "2026-12-01", const std::string& sha = std::string(64, 'a')) {
    PriceStamp p;
    p.tableDate = date;
    p.tableSha256 = sha;
    p.prices["input"] = {4, 1};
    p.prices["cache_read"] = {1, 5};
    return p;
}

JournalHeader header(I64 potCap, I64 globalCap, mg::ai::Rational kappa = {1, 1}) {
    JournalHeader h;
    h.kappa = kappa;
    h.globalCapMicros = globalCap;
    h.pots["p"] = potCap;
    return h;
}

fs::path freshJournal(const std::string& name) {
    const fs::path dir = g_work / name;
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir);
    return dir / "budget.journal";
}

BudgetJournal mustCreate(const fs::path& p, const JournalHeader& h, const std::map<std::string, I64>& openings = {}) {
    auto j = BudgetJournal::create(p, h, openings);
    if (!j) {
        std::cout << "  create failed: " << j.error().code << " " << j.error().message << std::endl;
        std::exit(3);
    }
    return std::move(j).take();
}

mg::ai::JournalReadOut readOut(BudgetJournal& j) {
    auto r = j.readOut();
    if (!r) {
        std::cout << "  readOut failed: " << r.error().code << std::endl;
        ++g_fail;
        return {};
    }
    return r.value();
}

mg::platform::BoundedResult child(const std::vector<std::string>& args, double timeout = 120.0) {
    mg::platform::BoundedOptions o;
    o.timeoutSeconds = timeout;
    return mg::platform::runBounded(g_self, args, o);
}

std::string trim(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// ---- cases -----------------------------------------------------------------------------------------------------------

void caseRace() {
    int exactlyOne = 0;
    for (int i = 0; i < 20; ++i) {
        const fs::path p = freshJournal("race-" + std::to_string(i));
        mustCreate(p, header(100, 100));
        mg::platform::BoundedResult a, b;
        std::thread ta([&] { a = child({"--child", "reserve", p.string(), "100"}); });
        std::thread tb([&] { b = child({"--child", "reserve", p.string(), "100"}); });
        ta.join();
        tb.join();
        const int granted = (trim(a.out) == "granted") + (trim(b.out) == "granted");
        const int refused = (trim(a.out) == "refused journal.over_pot") + (trim(b.out) == "refused journal.over_pot");
        if (granted == 1 && refused == 1) ++exactlyOne;
        else std::cout << "  race " << i << ": '" << trim(a.out) << "' '" << trim(b.out) << "'" << std::endl;
        auto j = BudgetJournal::open(p);
        CHECK(j && j.value().quarantinedAtOpen() == 0);
        if (j) {
            auto r = readOut(j.value());
            CHECK(r.pots["p"].reserved == 100 && r.pots["p"].holds && r.global.holds);
        }
    }
    std::cout << "  race: exactly one grant in " << exactlyOne << " of 20" << std::endl;
    CHECK(exactlyOne == 20);
}

void caseBoundaries() {
    {
        auto j = mustCreate(freshJournal("exact"), header(1000, 5000));
        CHECK(j.reserveRequest("p", 1000, stamp()).ok());
        auto r = readOut(j);
        CHECK(r.pots["p"].reserved == 1000 && r.pots["p"].holds);
    }
    {
        auto j = mustCreate(freshJournal("short"), header(1000, 5000));
        auto r = j.reserveRequest("p", 1001, stamp());
        CHECK(!r && r.error().code == "journal.over_pot");
        CHECK(readOut(j).pots["p"].reserved == 0);
    }
    {
        auto j = mustCreate(freshJournal("global"), header(2000, 1000));
        CHECK(j.reserveRequest("p", 1000, stamp()).ok());
        auto r = j.reserveRequest("p", 1, stamp());
        CHECK(!r && r.error().code == "journal.over_global");
    }
    {
        auto j = mustCreate(freshJournal("kappa"), header(1000, 1000, {3, 2}));  // kappa 1.5
        auto first = j.reserveRequest("p", 400, stamp());
        CHECK(first.ok() && j.dispatch(first.value()).ok());
        // kappa(S + H) + R = 1.5 * 400 = 600; room 400: 400 fits, 401 does not
        auto r = j.reserveRequest("p", 401, stamp());
        CHECK(!r && r.error().code == "journal.over_pot");
        CHECK(j.reserveRequest("p", 400, stamp()).ok());
    }
    {
        auto j = mustCreate(freshJournal("overflow"), header(std::numeric_limits<I64>::max(), std::numeric_limits<I64>::max(), {3, 2}));
        auto r = j.reserveRequest("p", std::numeric_limits<I64>::max() - 1, stamp());
        CHECK(!r && r.error().code == "journal.overflow");
        CHECK(!mg::ai::ceilCostMicros(std::numeric_limits<I64>::max(), {2, 1}).ok());
        auto neg = j.reserveRequest("p", -1, stamp());
        CHECK(!neg && neg.error().code == "journal.invalid");
        auto pot = j.reserveRequest("nope", 1, stamp());
        CHECK(!pot && pot.error().code == "journal.invalid");
    }
    {
        const fs::path p = freshJournal("spelling");
        const fs::path other = p.parent_path() / "x" / ".." / p.filename();
        CHECK(mg::ai::journalLockName(p) == mg::ai::journalLockName(other));
        CHECK(mg::ai::journalLockName(p) != mg::ai::journalLockName(p.parent_path() / "other.journal"));
    }
}

void caseWriteFaults() {
    using F = mg::platform::AppendFault;
    const std::vector<std::pair<F, std::string>> faults = {{F::Open, "journal.io_open"},
                                                           {F::Write, "journal.io_write"},
                                                           {F::ShortWrite, "journal.io_write"},
                                                           {F::Flush, "journal.io_flush"},
                                                           {F::DiskFull, "journal.disk_full"}};
    int seen = 0;
    for (const auto& [fault, code] : faults) {
        const fs::path p = freshJournal("fault-" + code + std::to_string(static_cast<int>(fault)));
        auto j = mustCreate(p, header(1000, 1000));
        mg::ai::JournalOptions o;
        o.failNextAppend = fault;
        j.setOptions(o);
        auto r = j.reserveRequest("p", 100, stamp());
        if (!r && r.error().code == code) ++seen;
        else std::cout << "  fault " << code << ": got " << (r ? std::string("ok") : r.error().code) << std::endl;
        j.setOptions({});
        auto again = BudgetJournal::open(p);
        CHECK(again.ok());
        if (!again) continue;
        auto ro = readOut(again.value());
        // Nothing is under-counted: a failed flush may leave the whole line (counted as reserved), a short write a
        // quarantined partial line (its amount counted as held); open, write and disk-full leave nothing.
        if (fault == F::Flush) CHECK(ro.pots["p"].reserved == 100 && ro.pots["p"].held == 0);
        else if (fault == F::ShortWrite) CHECK(ro.pots["p"].reserved == 0 && ro.pots["p"].held == 100);
        else CHECK(ro.pots["p"].reserved == 0 && ro.pots["p"].held == 0);
        if (fault == F::ShortWrite) {
            CHECK(again.value().quarantinedAtOpen() == 1);  // the half line is quarantined, never skipped
            fs::path q = p;
            q += ".quarantine";
            CHECK(readFile(q).rfind("line 2: ", 0) == 0);
            // the next append starts on a fresh line and is counted
            CHECK(again.value().reserveRequest("p", 100, stamp()).ok());
            CHECK(readOut(again.value()).pots["p"].reserved == 100);
        }
    }
    std::cout << "  write faults: " << seen << " of 5 halted with their code" << std::endl;
    CHECK(seen == 5);
}

void caseCrashPoints() {
    const std::vector<std::string> points = {"before_reserve", "after_reserve", "after_dispatch", "after_settle"};
    for (const auto& point : points) {
        const fs::path p = freshJournal("crash-" + point);
        mustCreate(p, header(10000, 10000));
        auto res = child({"--child", "crash", p.string(), point});
        CHECK(res.exitCode && *res.exitCode == 9);
        auto j = BudgetJournal::open(p);
        CHECK(j.ok());
        if (!j) continue;
        auto r = readOut(j.value());
        const auto& t = r.pots["p"];
        if (point == "before_reserve") CHECK(t.reserved == 0 && t.held == 0 && t.settled == 0);
        if (point == "after_reserve") {
            CHECK(t.reserved == 500 && t.held == 0);
            CHECK(j.value().settle("p-2", SettleOutcome::NotSent).ok());  // released, not sent
            CHECK(readOut(j.value()).pots["p"].reserved == 0);
        }
        if (point == "after_dispatch") {
            CHECK(t.reserved == 0 && t.held == 500 && r.uncertain == 1);  // uncertain at its worst case, never resent
            CHECK(j.value().settle("p-2", SettleOutcome::Uncertain).ok());
            CHECK(readOut(j.value()).pots["p"].held == 500);
            CHECK(j.value().settle("p-2", SettleOutcome::Charged, 321).ok());
            auto again = j.value().settle("p-2", SettleOutcome::Charged, 321);
            CHECK(!again && again.error().code == "journal.already_settled");
            auto r2 = readOut(j.value());
            CHECK(r2.pots["p"].held == 0 && r2.pots["p"].settled == 321);
        }
        if (point == "after_settle") {
            CHECK(t.settled == 200 && t.held == 0 && t.reserved == 0);
            auto again = j.value().settle("p-2", SettleOutcome::Charged, 200);
            CHECK(!again && again.error().code == "journal.already_settled");
        }
    }
    auto j = mustCreate(freshJournal("unknown"), header(100, 100));
    auto u = j.settle("p-99", SettleOutcome::Charged, 1);
    CHECK(!u && u.error().code == "journal.unknown_id");
}

void caseCorruptLine() {
    const fs::path p = freshJournal("corrupt");
    auto j = mustCreate(p, header(1000, 1000), {{"p", 50}});
    CHECK(j.reserveRequest("p", 100, stamp()).ok());
    {
        std::ofstream out(p, std::ios::binary | std::ios::app);
        out << "{not json\n";
        out << R"({"event":"reserve","pot":"p","kind":"request","amount_micros":300})" << "\n";  // no id: readable worst case
    }
    auto o = BudgetJournal::open(p);
    CHECK(o.ok() && o.value().quarantinedAtOpen() == 2);
    if (!o) return;
    auto r = readOut(o.value());
    CHECK(r.quarantined == 2);
    CHECK(r.pots["p"].settled == 50 && r.pots["p"].reserved == 100 && r.pots["p"].held == 300);
    fs::path q = p;
    q += ".quarantine";
    const std::string qt = readFile(q);
    CHECK(qt.find("line 4: {not json") != std::string::npos && qt.find("line 5: ") != std::string::npos);
    // reopening does not copy the same lines again
    auto again = BudgetJournal::open(p);
    CHECK(again.ok() && readFile(q) == qt);
    // a garbage header is refused, never treated as empty
    const fs::path bad = freshJournal("bad-header");
    { std::ofstream(bad, std::ios::binary) << "{}\n"; }
    auto b = BudgetJournal::open(bad);
    CHECK(!b && b.error().code == "journal.header_invalid");
    auto missing = BudgetJournal::open(bad.parent_path() / "none.journal");
    CHECK(!missing && missing.error().code == "journal.not_found");
    auto dup = BudgetJournal::create(p, header(1, 1));
    CHECK(!dup && dup.error().code == "journal.exists");
}

// MG-4833 (S-6): a damaged amount never makes the spent sum smaller. `damage` changes one line of a journal with 3.00 USD booked before
// and one request of 0.40 USD that was charged; a second program then asks for the room that is left.
void caseDamagedAmounts() {
    struct Row {
        const char* name;
        const char* from;
        const char* to;
        bool counted;  // else no reservation at all
    };
    const Row rows[] = {
        {"none", "", "", true},
        {"reserve", R"("amount_micros":400000,"event":"reserve")", R"("amount_micros":"4#0000","event":"reserve")", true},
        {"reserve cut", R"({"amount_micros":400000,"event":"reserve")", R"(#"event":"reserve")", true},
        {"opening", R"("amount_micros":3000000)", R"("amount_micros":"3#00000")", false},
        {"opening pot", R"("pot":"p")", R"("pot":"#")", true},
        {"opening zero bytes", "", "0", false},
        {"opening end", "", "o", true},
        {"both lines of the request", "", "rd", false},
        {"end of the request", "", "e", true},
    };
    for (const Row& row : rows) {
        const fs::path p = freshJournal(std::string("damaged-") + std::to_string(&row - rows));
        auto j = mustCreate(p, header(10000000, 5000000), {{"p", 3000000}});
        auto r = j.reserveAndDispatch("p", 400000, stamp());
        CHECK(r.ok() && j.settle(r.value(), SettleOutcome::Charged, 400000).ok());
        std::string text = readFile(p);
        const std::string from = row.from;
        const auto at = text.find(from, text.find('\n'));  // never the header
        CHECK(from.empty() || at != std::string::npos);
        if (!from.empty() && at != std::string::npos) text.replace(at, from.size(), row.to);
        // Whole lines: 2 is the opening, 3 the reservation, 4 its dispatch. Damage in the middle is never "never sent".
        const auto damageLine = [&text](int line, bool endOnly, char with) {
            std::size_t begin = 0;
            for (int i = 1; i < line; ++i) begin = text.find('\n', begin) + 1;
            const std::size_t end = text.find('\n', begin);
            const std::size_t first = endOnly ? end - 5 : begin;
            text.replace(first, end - first, end - first, with);
        };
        const std::string whole = from.empty() ? row.to : "";
        if (whole == "0") damageLine(2, false, '\0');
        if (whole == "o") damageLine(2, true, '#');
        if (whole == "e") damageLine(3, true, '#');
        if (whole == "rd") damageLine(3, false, '#'), damageLine(4, false, '#');
        { std::ofstream(p, std::ios::binary) << text; }
        const mg::ai::JournalLook l = mg::ai::lookAtJournal(text);
        auto more = child({"--child", "reserve", p.string(), "1600001"});  // 5.00 - 3.40 = 1.60 USD are left
        auto rest = child({"--child", "reserve", p.string(), "1600000"});
        const bool ok = row.counted ? l.problem.empty() && l.bookedMicros == 3400000 && more.exitCode == 7 && rest.exitCode == 0
                                    : !l.problem.empty() && more.exitCode == 7 && rest.exitCode == 7;
        if (!ok) std::cout << "  damaged amounts: " << row.name << ": " << l.problem << ", booked " << l.bookedMicros << std::endl;
        CHECK(ok);
    }
    CHECK(mg::ai::lookAtJournal("{\"schema\":\"mg.budget_journal/2\"}\n").problem == "a newer version of MidiGenesis wrote it");
}

void caseLockHolders() {
    const fs::path p = freshJournal("lock");
    auto j = mustCreate(p, header(1000, 1000));
    // A killed holder: the system releases its lock, the next call proceeds.
    auto killed = child({"--child", "hold-and-die", p.string()});
    CHECK(killed.exitCode && *killed.exitCode == 9);
    CHECK(j.reserveRequest("p", 10, stamp()).ok());
    // A live holder: a short wait ends in journal.lock_timeout and nothing is written.
    std::thread holder([&] {
        child({"--child", "hold", p.string(), "5000"});
    });
    fs::path marker = p;
    marker += ".held";
    for (int i = 0; i < 3000 && !fs::exists(marker); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    CHECK(fs::exists(marker));
    mg::ai::JournalOptions o;
    o.lockWait = std::chrono::milliseconds(200);
    j.setOptions(o);
    auto r = j.reserveRequest("p", 10, stamp());
    CHECK(!r && r.error().code == "journal.lock_timeout");
    holder.join();
    j.setOptions({});
    CHECK(readOut(j).pots["p"].reserved == 10);
}

void casePrices() {
    const fs::path p = freshJournal("prices");
    auto j = mustCreate(p, header(100000, 100000));
    CHECK(j.reserveRequest("p", 1000, stamp("2026-12-01", std::string(64, 'a'))).ok());
    CHECK(j.reserveRequest("p", 2000, stamp("2026-12-09", std::string(64, 'b'))).ok());
    const std::string t = readFile(p);
    CHECK(t.find("\"price_table_date\":\"2026-12-01\"") != std::string::npos);
    CHECK(t.find("\"price_table_date\":\"2026-12-09\"") != std::string::npos);
    CHECK(t.find(std::string(64, 'b')) != std::string::npos);
    CHECK(t.find("\"cache_read\":\"1/5\"") != std::string::npos);
    CHECK(readOut(j).pots["p"].reserved == 3000);
    auto c1 = mg::ai::ceilCostMicros(3, {1, 5});
    auto c2 = mg::ai::ceilCostMicros(10, {1, 5});
    auto c3 = mg::ai::ceilCostMicros(7, {4, 1});
    CHECK(c1 && c1.value() == 1 && c2 && c2.value() == 2 && c3 && c3.value() == 28);
    auto rat = mg::ai::parseRational("3/0");
    CHECK(!rat);
}

void caseRateLimitVersusRefusal() {
    auto j = mustCreate(freshJournal("429"), header(1000, 1000));
    auto a = j.reserveRequest("p", 1000, stamp());
    CHECK(a.ok() && j.dispatch(a.value()).ok());
    CHECK(j.settle(a.value(), SettleOutcome::RateLimited, 999).ok());  // charged 0 whatever is passed
    auto r = readOut(j);
    CHECK(r.pots["p"].settled == 0 && r.pots["p"].held == 0 && r.keysRefused == 0);
    auto b = j.reserveRequest("p", 1000, stamp());  // the pot stays open after a 429
    CHECK(b.ok() && j.dispatch(b.value()).ok());
    CHECK(j.settle(b.value(), SettleOutcome::SpendRefused).ok());
    r = readOut(j);
    CHECK(r.pots["p"].settled == 0 && r.keysRefused == 1);
}

void caseBlocks() {
    JournalHeader h = header(100, 150);
    h.pots["q"] = 100;
    auto j = mustCreate(freshJournal("blocks"), h);
    auto blk = j.reserveBlock("p", "core-1", "core", 40, 1000, stamp());
    CHECK(blk.ok());
    if (!blk) return;
    auto req = j.dispatchInBlock(blk.value(), 10);
    CHECK(req.ok());
    auto r = readOut(j);
    CHECK(r.pots["p"].reserved == 30 && r.pots["p"].held == 10);
    auto tooBig = j.dispatchInBlock(blk.value(), 31);
    CHECK(!tooBig && tooBig.error().code == "journal.over_pot");
    // a second held request stays in H when the remainder is released
    auto held = j.dispatchInBlock(blk.value(), 5);
    CHECK(held.ok());
    if (req) CHECK(j.settle(req.value(), SettleOutcome::Charged, 8).ok());
    auto rel = j.releaseRemainder(blk.value());
    CHECK(rel.ok() && rel.value() == 25);
    r = readOut(j);
    CHECK(r.pots["p"].reserved == 0 && r.pots["p"].held == 5 && r.pots["p"].settled == 8 && r.pots["p"].holds && r.global.holds);
    // refusals: pot, global, headroom
    auto potR = j.reserveBlock("p", "core-2", "core", 90, 1000, stamp());  // 8 + 5 + 90 > 100
    CHECK(!potR && potR.error().code == "journal.over_pot");
    auto glob = j.reserveBlock("q", "ext-1", "extension", 100, 1000, stamp());  // 13 + 100 > 150 globally? 113 <= 150 -> ok
    CHECK(glob.ok());
    auto glob2 = j.reserveBlock("p", "core-3", "core", 40, 1000, stamp());  // global 113 + 40 > 150
    CHECK(!glob2 && glob2.error().code == "journal.over_global");
    auto head = j.reserveBlock("p", "core-4", "core", 1, 5, stamp());  // headroom 5 < 1 + kappa*H(5)
    CHECK(!head && head.error().code == "journal.headroom");
    auto headOk = j.reserveBlock("p", "core-5", "core", 1, 6, stamp());
    CHECK(headOk.ok());
    // invariant read-out per pot and global
    r = readOut(j);
    CHECK(r.global.settled == 8 && r.global.held == 5 && r.global.reserved == 101 && r.global.cap == 150 && r.global.holds);
    CHECK(r.pots["q"].reserved == 100 && r.pots["q"].holds);
}

void caseLineFields() {
    const std::set<std::string> allowed = {"schema", "kappa", "global_cap_micros", "pots", "created_utc", "event", "id", "pot",
                                           "kind", "block_id", "block_kind", "amount_micros", "price_table_date",
                                           "price_table_sha256", "prices", "utc", "parent", "outcome", "cost_micros", "key_refused",
                                           "request"};  // the caller's name of a request (MG-1134 FR-021)
    int lines = 0, bad = 0;
    for (const auto& entry : fs::recursive_directory_iterator(g_work)) {
        if (entry.path().extension() != ".journal") continue;
        std::istringstream in(readFile(entry.path()));
        std::string line;
        while (std::getline(in, line)) {
            auto j = mg::Json::parse(line);
            if (!j || !j.value().isObject()) continue;  // planted corrupt lines
            ++lines;
            for (const auto& [k, v] : j.value().asObject())
                if (!allowed.count(k)) {
                    ++bad;
                    std::cout << "  field not allowed: " << k << " in " << entry.path().filename().string() << std::endl;
                }
        }
    }
    std::cout << "  line fields: " << lines << " lines, " << bad << " fields outside data-model.md" << std::endl;
    CHECK(lines > 0 && bad == 0);
}

// MG-1134 FR-021, FR-024: the caller's name of a request and the amounts added for it later, also after a reopen.
void caseRequestNames() {
    const fs::path p = freshJournal("request-names");
    auto j = mustCreate(p, header(100000, 100000), {{"p", 50}});
    auto charged = j.reserveAndDispatch("p", 300, stamp(), std::nullopt, "a#1");
    auto open = j.reserveAndDispatch("p", 400, stamp(), std::nullopt, "a#2");
    auto limited = j.reserveAndDispatch("p", 500, stamp(), std::nullopt, "a#3");
    auto unnamed = j.reserveAndDispatch("p", 600, stamp());
    CHECK(charged.ok() && open.ok() && limited.ok() && unnamed.ok());
    if (g_fail) return;
    CHECK(j.settle(charged.value(), SettleOutcome::Charged, 120).ok());
    CHECK(j.settle(limited.value(), SettleOutcome::RateLimited).ok());
    const std::string before = readFile(p);
    CHECK(j.bookMore("p", 180, "a#1").ok());
    CHECK(j.bookMore("p", 7, "never-reserved").ok());
    CHECK(j.bookMore("p", 20).ok());
    CHECK(readFile(p).rfind(before, 0) == 0);  // lines are only added
    CHECK(!j.bookMore("p", 0, "a#1").ok());
    CHECK(!j.bookMore("no-such-pot", 5, "a#1").ok());
    auto again = BudgetJournal::open(p);
    CHECK(again.ok());
    if (!again) return;
    auto ro = readOut(again.value());
    CHECK(ro.requests.size() == 4);
    CHECK(ro.requests["a#1"].micros == 300 && !ro.requests["a#1"].refused);
    CHECK(ro.requests["a#2"].micros == 400 && !ro.requests["a#2"].refused);
    CHECK(ro.requests["a#3"].micros == 0 && ro.requests["a#3"].refused);
    CHECK(ro.requests["never-reserved"].micros == 7);
    CHECK(ro.global.settled == 50 + 120 + 180 + 7 + 20 && ro.global.held == 400 + 600 && ro.quarantined == 0);
}

// ---- child modes -----------------------------------------------------------------------------------------------------

// MG-4716: readTotalsNoWrite gives the totals of open() + readOut() and writes nothing (no quarantine copy, no lock line, no
// file created); a missing journal is journal.not_found.
void caseReadTotalsNoWrite() {
    const fs::path p = freshJournal("no_write");
    auto j = mustCreate(p, header(1000, 1000), {{"p", 50}});
    CHECK(j.reserveRequest("p", 100, stamp()).ok());
    {
        std::ofstream out(p, std::ios::binary | std::ios::app);
        out << "{not json\n";
        out << R"({"event":"reserve","pot":"p","kind":"request","amount_micros":300})" << "\n";
    }
    const std::string before = readFile(p);
    fs::path q = p;
    q += ".quarantine";
    auto t = BudgetJournal::readTotalsNoWrite(p);
    CHECK(t.ok());
    if (t) {
        CHECK(t.value().pots["p"].settled == 50 && t.value().pots["p"].reserved == 100 && t.value().pots["p"].held == 300);
        CHECK(t.value().quarantined == 2 && t.value().global.settled == 50);
    }
    CHECK(readFile(p) == before);
    CHECK(!fs::exists(q));
    // The same totals as the journal's own replay (which does quarantine).
    auto o = BudgetJournal::open(p);
    CHECK(o.ok());
    if (o && t) {
        auto r = readOut(o.value());
        CHECK(r.pots["p"].settled == t.value().pots["p"].settled && r.pots["p"].held == t.value().pots["p"].held &&
              r.pots["p"].reserved == t.value().pots["p"].reserved);
    }
    const fs::path missing = p.parent_path() / "none.journal";
    auto m = BudgetJournal::readTotalsNoWrite(missing);
    CHECK(!m && m.error().code == "journal.not_found" && !fs::exists(missing));
    const fs::path bad = freshJournal("no_write_bad_header");
    { std::ofstream(bad, std::ios::binary) << "{}\n"; }
    auto b = BudgetJournal::readTotalsNoWrite(bad);
    CHECK(!b && b.error().code == "journal.header_invalid");
}

int childMain(int argc, char** argv) {
    const std::string mode = argv[2];
    const fs::path p = argv[3];
    if (mode == "hold" || mode == "hold-and-die") {
        mg::platform::NamedProcessLock lock(mg::ai::journalLockName(p));
        if (!lock.acquire(true)) return 2;
        if (mode == "hold-and-die") mg::platform::terminateNow(9);
        fs::path marker = p;
        marker += ".held";
        std::ofstream(marker) << "held\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(argc > 4 ? std::atoi(argv[4]) : 1000));
        return 0;
    }
    auto j = BudgetJournal::open(p);
    if (!j) {
        std::cout << "open " << j.error().code << std::endl;
        return 2;
    }
    if (mode == "reserve") {
        auto r = j.value().reserveRequest("p", std::atoll(argv[4]), stamp());
        std::cout << (r ? std::string("granted") : "refused " + r.error().code) << std::endl;
        return r ? 0 : 7;
    }
    if (mode == "crash") {
        const std::string point = argv[4];
        if (point == "before_reserve") mg::platform::terminateNow(9);
        auto r = j.value().reserveRequest("p", 500, stamp());
        if (!r) return 2;
        if (point == "after_reserve") mg::platform::terminateNow(9);
        if (!j.value().dispatch(r.value())) return 2;
        if (point == "after_dispatch") mg::platform::terminateNow(9);
        if (!j.value().settle(r.value(), SettleOutcome::Charged, 200)) return 2;
        mg::platform::terminateNow(9);
    }
    return 2;
}

// reserveAndDispatch: both lines in one flushed append; the pot rule applies as for reserveRequest, and a torn append
// never under-counts the request.
void caseReserveAndDispatch() {
    const fs::path p = freshJournal("reserve-and-dispatch");
    auto j = mustCreate(p, header(1000, 1000));
    auto r = j.reserveAndDispatch("p", 300, stamp());
    CHECK(r.ok());
    auto ro = readOut(j);
    CHECK(ro.pots["p"].reserved == 0 && ro.pots["p"].held == 300);
    if (r) CHECK(j.settle(r.value(), mg::ai::SettleOutcome::Charged, 120).ok());
    ro = readOut(j);
    CHECK(ro.pots["p"].held == 0 && ro.pots["p"].settled == 120);
    auto over = j.reserveAndDispatch("p", 881, stamp());
    CHECK(!over && (over.error().code == "journal.over_pot" || over.error().code == "journal.over_global"));
    CHECK(j.reserveAndDispatch("p", 880, stamp(), 1000).ok());  // exactly the rest
    const fs::path q = freshJournal("reserve-and-dispatch-torn");
    auto t = mustCreate(q, header(1000, 1000));
    mg::ai::JournalOptions o;
    o.failNextAppend = mg::platform::AppendFault::ShortWrite;
    t.setOptions(o);
    CHECK(!t.reserveAndDispatch("p", 100, stamp()));
    t.setOptions({});
    auto again = BudgetJournal::open(q);
    CHECK(again.ok());
    if (again) {
        auto ra = readOut(again.value());
        CHECK(ra.pots["p"].reserved + ra.pots["p"].held >= 100);
    }
}

int zeroSendFixture(const fs::path& p) {
    auto j = BudgetJournal::openOrCreate(p, header(1000000, 1000000));
    if (!j) {
        std::cout << "zero-send fixture: " << j.error().code << std::endl;
        return 1;
    }
    auto r = j.value().reserveRequest("p", 1000, stamp());
    const bool ok = r && j.value().dispatch(r.value()).ok() && j.value().settle(r.value(), SettleOutcome::NotSent).ok();
    auto ro = j.value().readOut();
    std::cout << "zero-send fixture: journal " << p.generic_string() << ", reserve/dispatch/settle not_sent "
              << (ok ? "ok" : "failed") << ", held " << (ro ? ro.value().pots["p"].held : -1) << ", sends 0" << std::endl;
    return ok ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 4 && std::string(argv[1]) == "--child") return childMain(argc, argv);
    if (argc == 3 && std::string(argv[1]) == "--zero-send-fixture") return zeroSendFixture(argv[2]);
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string k = argv[i];
        if (k == "--self") g_self = argv[i + 1];
        else if (k == "--work") g_work = argv[i + 1];
    }
    if (g_self.empty() || g_work.empty()) {
        std::cerr << "usage: mg_budget_journal_check --self <exe> --work <dir>" << std::endl;
        return 2;
    }
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work);
    const std::vector<std::pair<const char*, std::function<void()>>> cases = {
        {"race", caseRace},       {"boundaries", caseBoundaries}, {"write_faults", caseWriteFaults},
        {"crash_points", caseCrashPoints}, {"corrupt_line", caseCorruptLine}, {"damaged_amounts", caseDamagedAmounts}, {"lock_holders", caseLockHolders},
        {"prices", casePrices},   {"rate_limit_vs_refusal", caseRateLimitVersusRefusal}, {"blocks", caseBlocks},
        {"line_fields", caseLineFields}, {"reserve_and_dispatch", caseReserveAndDispatch},
        {"request_names", caseRequestNames}, {"read_totals_no_write", caseReadTotalsNoWrite}};
    int failedCases = 0;
    for (const auto& [name, fn] : cases) {
        const int before = g_fail;
        std::cout << "case " << name << std::endl;
        fn();
        const bool ok = g_fail == before;
        if (!ok) ++failedCases;
        std::cout << "  " << (ok ? "ok" : "FAILED") << std::endl;
    }
    std::cout << "sends 0" << std::endl;
    if (failedCases) {
        std::cout << "budget_journal_check: FAILED (" << failedCases << " of " << cases.size() << " cases)" << std::endl;
        return 1;
    }
    std::cout << "budget_journal_check: OK (" << cases.size() << " cases)" << std::endl;
    return 0;
}
