// MG-4774: two programs never lose a line in a shared log. Starts copies of itself as the other programs. Offline, 0 sends;
// everything is written in the given work folder, which is emptied first.
//   shared_log_check run <self exe> <work folder>
//     race_plain   8 programs, 200 lines each, appendDurable without a lock: 1600 whole lines, each once (SC-001)
//     race_step    the same through appendRecordLine, starting after a cut-off line
//     consent      two programs confirm imported songs at once: every confirmation can be read
//     api_calls    two programs send through the Claude API route (a scripted mock, 0 network): every open and closing line of the
//                  song's calls.jsonl is there and whole
//     half_line    a cut-off line stays as it is, the next line is whole; normal bytes are "line\n" (SC-002, SC-005)
//     race_check   20 races of two programs for one place in a log: exactly one line (SC-003)
//     proof_race   20 races of 6 programs for the last proof send: exactly one row (MG-4775 SC-001)
//     faults       every injected fault gives its code; a refused check and an empty text write nothing
//     locked       a held lock refuses with io.lock_timeout; a stopped holder's lock is free
//     turn         Windows: a program that takes the log again at once does not keep a waiting one out
//     unreadable   the end of the log cannot be read: refused, nothing written
//   shared_log_check bench <work folder>      microseconds per line, plain and through the shared step (SC-004)
//   shared_log_check child <mode> <log> ...   the other programs
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {

int failures = 0;
std::string self;

void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}
void put(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary | std::ios::trunc) << text; }

std::vector<std::string> linesOf(const fs::path& p) {
    std::vector<std::string> out;
    std::istringstream in(slurp(p));
    for (std::string l; std::getline(in, l);) out.push_back(l);
    return out;
}

platform::BoundedResult child(const std::vector<std::string>& args, double seconds = 240) {
    platform::BoundedOptions o;
    o.timeoutSeconds = seconds;
    std::vector<std::string> all{"shared_log_check", "child"};
    all.insert(all.end(), args.begin(), args.end());
    return platform::runBounded(self, all, o);
}

bool waitForFile(const fs::path& p) {
    std::error_code ec;
    for (int i = 0; i < 12000; ++i) {
        if (fs::exists(p, ec)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return false;
}

std::string lineText(const std::string& who, int n) {
    return R"({"n":)" + std::to_string(n) + R"(,"pad":")" + std::string(40 + static_cast<std::size_t>(n % 60), 'x') + R"(","who":")" + who + R"("})";
}

ai::sendrights::Material song(const std::string& who, int n) {
    ai::sendrights::Material m;
    m.origin = "smf-import";
    m.scoreHash = "hash-" + who + "-" + std::to_string(n);
    m.songKey = "song:" + who + "-" + std::to_string(n);
    return m;
}

constexpr const char* kApiProject = "project-A";
struct MockProvider : ai::ModelProvider {
    std::string name() const override { return "mock-claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::Claude;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ai::StructuredResponse r;
        r.ok = r.isMock = r.usage.reported = true;
        r.text = "CHART v1";
        r.usage.inputTokens = r.usage.outputTokens = 10;
        return r;
    }
};
std::shared_ptr<ai::apiroute::ApiVerbRoute> apiRoute(const fs::path& folder) {
    ai::apiroute::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 100'000'000;
    o.maxOutputTokens = 1000;
    o.folder = folder;
    ai::ModelPrice p;
    p.model = o.model;
    p.inputPerMTok = 10.0;
    p.outputPerMTok = 50.0;
    (void)o.prices.set(p);
    auto r = ai::apiroute::ApiVerbRoute::create(std::make_shared<MockProvider>(), std::move(o));
    return r.ok() ? r.value() : nullptr;
}

// Every child says "ready", waits for the start file, works, and returns 0 when every step it was told succeeded.
int childMain(const std::vector<std::string>& a) {
    const std::string mode = a[0];
    const fs::path log = a[1];
    const std::string who = a.size() > 2 ? a[2] : "x";
    const fs::path dir = log.parent_path();
    if (mode == "hold") {
        platform::NamedProcessLock lock(recordLockName(log));
        if (!lock.acquire(false)) return 5;
        std::error_code te;  // off Windows the lock is a file in the temporary folder, and a test program has one of its own
        put(dir / "held", mg::pathToUtf8(fs::temp_directory_path(te)));
        std::error_code ec;  // for 60 s: stopped by the parent, or until it says so
        for (int i = 0; i < 1200 && !fs::exists(dir / "release", ec); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(50));
        return 0;
    }
    put(dir / ("ready-" + who), "1");
    if (!waitForFile(dir / "go")) return 6;
    if (mode == "check") {
        auto r = appendRecordLine(log, [&]() -> Result<std::string> {
            if (!slurp(log).empty()) return Error{"test.taken", "taken"};
            std::this_thread::sleep_for(std::chrono::milliseconds(20));  // widens the gap that a check outside the lock has
            return lineText(who, 1);
        });
        std::printf("%s", r.ok() ? "won" : r.error().code.c_str());
        return 0;
    }
    if (mode == "proof") {
        auto r = ai::appendProofBudgetRow(log, ai::ProofBudgetRow{who[0] == 'd' ? ai::ProofRun::D : ai::ProofRun::C, who, 1, 1});
        std::printf("%s", r.ok() ? "won" : r.error().code.c_str());
        return 0;
    }
    const int count = std::stoi(a[3]);
    int bad = 0;
    if (mode == "api") {
        const auto route = apiRoute(dir);
        for (int i = 0; i < count; ++i)
            if (!route || !route->send(kApiProject, "Create a song.", ai::SongContent::noSong()).ok) ++bad;
        return bad == 0 ? 0 : 7;
    }
    for (int i = 0; i < count; ++i) {
        std::string why;
        if (mode == "plain") {
            if (const auto s = platform::appendDurable(log, lineText(who, i) + "\n"); !s.ok()) why = s.error().code;
        } else if (mode == "step") {
            if (const auto s = appendRecordLine(log, lineText(who, i)); !s.ok()) why = s.error().code;
        } else if (const auto s = ai::sendrights::appendSongRecord(dir, song(who, i), "test route", i); !s.ok()) {
            why = s.error().message;
        }
        if (why.empty()) continue;
        ++bad;
        std::printf(" [%s, line %d: %s]", who.c_str(), i, why.c_str());  // the parent shows it: which append failed, and why
    }
    return bad == 0 ? 0 : 7;
}

// Starts one child per name at the same moment and returns their results.
std::vector<platform::BoundedResult> race(const std::string& mode, const fs::path& log, const std::vector<std::string>& names, int count) {
    std::vector<platform::BoundedResult> out(names.size());
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < names.size(); ++i)
        threads.emplace_back([&, i] { out[i] = child({mode, log.string(), names[i], std::to_string(count)}); });
    for (const auto& n : names) check(waitForFile(log.parent_path() / ("ready-" + n)), mode + ": program " + n + " started");
    put(log.parent_path() / "go", "1");
    for (auto& t : threads) t.join();
    return out;
}

fs::path fresh(const fs::path& work, const std::string& name) {
    const fs::path d = work / name;
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d, ec);
    return d;
}

void everyLineOnce(const std::string& what, const std::vector<std::string>& lines, const std::vector<std::string>& names, int count) {
    std::map<std::string, int> seen;
    for (const auto& l : lines) ++seen[l];
    int missing = 0, twice = 0;
    for (const auto& n : names)
        for (int i = 0; i < count; ++i) {
            const auto it = seen.find(lineText(n, i));
            if (it == seen.end()) ++missing;
            else if (it->second != 1) ++twice;
        }
    const std::size_t want = names.size() * static_cast<std::size_t>(count);
    std::printf("%s: %zu lines of %zu, %d missing, %d twice\n", what.c_str(), lines.size(), want, missing, twice);
    check(lines.size() == want && missing == 0 && twice == 0, what + ": every line whole and once");
}

void races(const fs::path& work) {
    const std::vector<std::string> names{"a", "b", "c", "d", "e", "f", "g", "h"};
    {
        const fs::path log = fresh(work, "race_plain") / "log.jsonl";
        for (const auto& r : race("plain", log, names, 200)) check(r.exitCode == 0, "race_plain: every append reported success" + r.out);
        everyLineOnce("race_plain", linesOf(log), names, 200);
    }
    {
        const fs::path log = fresh(work, "race_step") / "log.jsonl";
        put(log, "{\"cut\":");
        for (const auto& r : race("step", log, names, 200)) check(r.exitCode == 0, "race_step: every append reported success" + r.out);
        auto lines = linesOf(log);
        check(!lines.empty() && lines.front() == "{\"cut\":", "race_step: the cut-off line is unchanged");
        if (!lines.empty()) lines.erase(lines.begin());
        everyLineOnce("race_step", lines, names, 200);
    }
    {
        const fs::path dir = fresh(work, "consent");
        const fs::path log = dir / ai::sendrights::kFileName;
        for (const auto& r : race("consent", log, {"a", "b"}, 100)) check(r.exitCode == 0, "consent: every confirmation reported as saved" + r.out);
        std::map<std::string, int> keys;
        for (const auto& l : linesOf(log))
            if (auto j = Json::parse(l); j.ok()) ++keys[j.value()["song_key"].asString()];
        check(keys.size() == 200 && std::all_of(keys.begin(), keys.end(), [](const auto& k) { return k.second == 1; }),
              "consent: 200 confirmations can be read, each once (" + std::to_string(keys.size()) + ")");
    }
    {
        const fs::path dir = fresh(work, "api_calls");
        const auto route = apiRoute(dir);
        check(route && route->grantConsent(kApiProject).ok(), "api_calls: consent for the mock route");
        for (const auto& r : race("api", dir / "start", {"a", "b"}, 25)) check(r.exitCode == 0, "api_calls: every send came back");
        std::map<std::string, int> events;
        std::map<std::string, std::string> requests;  // MG-4776 FR-008: no two requests share a number; one open, one answer and one close each
        for (const auto& l : linesOf(dir / "projects" / ai::apiroute::projectKey(kApiProject) / "calls.jsonl")) {
            const auto j = Json::parse(l);
            ++events[j.ok() && j.value().isObject() ? j.value()["event"].asString() : std::string("broken")];
            if (j.ok()) requests[j.value()["id"].asString()] += j.value()["event"].asString() + " ";
        }
        check(events.size() == 3 && events["open"] == 50 && events["answer"] == 50 && events["close"] == 50,
              "api_calls: 50 open, 50 answer and 50 closing lines, all whole");  // MG-5231: an answer line for each stored answer
        check(requests.size() == 50 && std::all_of(requests.begin(), requests.end(), [](const auto& r) { return r.second == "open answer close "; }),
              "api_calls: 50 requests of two programs have 50 different numbers, each with one open, one answer and one closing line in this order (" +
                  std::to_string(requests.size()) + ")");
        std::set<std::string> kept;  // MG-5231: no answer of two programs takes the place of another
        for (const auto& u : ai::apiroute::unusedAnswers(dir, kApiProject))
            if (u.text == "CHART v1" && u.state == "whole") kept.insert(u.callId);
        check(kept.size() == 50, "api_calls: 50 answers are stored whole, one per request (" + std::to_string(kept.size()) + ")");
    }
    int one = 0;
    for (int i = 0; i < 20; ++i) {
        const fs::path log = fresh(work, "race_check") / "log.jsonl";
        const auto r = race("check", log, {"a", "b"}, 1);
        const int won = (r[0].out == "won") + (r[1].out == "won"), taken = (r[0].out == "test.taken") + (r[1].out == "test.taken");
        if (won == 1 && taken == 1 && linesOf(log).size() == 1) ++one;
    }
    std::printf("race_check: exactly one line in %d of 20 races\n", one);
    check(one == 20, "race_check: exactly one line in every race");
    // MG-4775: the last send of proof D (its share) and the last of the 24 (proof C), ten races each.
    one = 0;
    for (int i = 0; i < 20; ++i) {
        const fs::path log = fresh(work, "proof_race") / "proof-budget.jsonl";
        const bool share = i % 2 == 0;
        std::string rows;
        const auto add = [&](ai::ProofRun p, int n) {
            for (int k = 0; k < n; ++k) rows += ai::proofBudgetRowLine(ai::ProofBudgetRow{p, "p", k, 1}) + "\n";
        };
        add(ai::ProofRun::D, share ? 3 : 4);
        if (!share) add(ai::ProofRun::B, 6), add(ai::ProofRun::E, 4), add(ai::ProofRun::C, 9);
        put(log, rows);
        const std::string p = share ? "d" : "c";
        int won = 0, spent = 0;
        for (const auto& r : race("proof", log, {p + "1", p + "2", p + "3", p + "4", p + "5", p + "6"}, 1)) won += r.out == "won", spent += r.out == "proof.budget_spent";
        if (won == 1 && spent == 5 && linesOf(log).size() == (share ? 4u : 24u)) ++one;
    }
    std::printf("proof_race: exactly one send booked in %d of 20 races\n", one);
    check(one == 20, "proof_race: the last send is booked once in every race");
}

void halfLine(const fs::path& work) {
    const fs::path dir = fresh(work, "half_line");
    const fs::path log = dir / "log.jsonl";
    check(appendRecordLine(log, "first").ok() && slurp(log) == "first\n", "half_line: a new log is the line and a line end");
    auto r = appendRecordLine(log, "second");
    check(r.ok() && r.value() == 13 && slurp(log) == "first\nsecond\n", "half_line: a normal line has the bytes of before, and the size is returned");
    put(log, "first\n{\"half\":\"li");
    r = appendRecordLine(log, "third");
    check(r.ok() && r.value() == fs::file_size(log) && slurp(log) == "first\n{\"half\":\"li\nthird\n", "half_line: fresh line, half line unchanged");
    // The person's confirmation after a half line.
    const fs::path rights = dir / ai::sendrights::kFileName;
    put(rights, "{\"at\":12,\"or");
    check(ai::sendrights::appendSongRecord(dir, song("p", 1), "test route", 5).ok(), "half_line: confirmation saved");
    const auto lines = linesOf(rights);
    check(lines.size() == 2 && lines[0] == "{\"at\":12,\"or" && Json::parse(lines[1]).ok() &&
              Json::parse(lines[1]).value()["song_key"].asString() == "song:p-1",
          "half_line: the confirmation can be read");
    // Reading the lines: numbers count empty lines; only a last text without a line end is not ended.
    put(log, "one\r\n\nthree\n{\"whole\":1}");
    auto read = readRecordLines(log);
    check(read.ok() && read.value().size() == 3 && read.value()[0].text == "one" && read.value()[1].number == 3 && read.value()[1].ended &&
              read.value()[2].number == 4 && read.value()[2].text == "{\"whole\":1}" && !read.value()[2].ended,
          "half_line: lines are read with number and line end");
    check(readRecordLines(dir / "none").ok() && readRecordLines(dir / "none").value().empty(), "half_line: a missing log has no lines");
    check(!readRecordLines(dir).ok(), "half_line: a log that can't be read is an error, not empty");
    check(recordLockName(log) == recordLockName(dir / "." / "log.jsonl"), "half_line: two spellings of one file share a lock");
    check(recordLockName(log) != recordLockName(rights), "half_line: two files have two locks");
}

void faults(const fs::path& work) {
    using F = platform::AppendFault;
    const fs::path dir = fresh(work, "faults");
    const std::vector<std::pair<F, std::string>> all{{F::Open, "io.open"}, {F::Write, "io.write"}, {F::ShortWrite, "io.write"}, {F::Flush, "io.flush"}, {F::DiskFull, "io.disk_full"}};
    for (const auto& [fault, code] : all) {
        const fs::path log = dir / ("log-" + std::to_string(static_cast<int>(fault)));
        put(log, "first\n");
        RecordAppendOptions o;
        o.append.failAt = fault;
        auto r = appendRecordLine(log, "second line", o);
        check(!r.ok() && r.error().code == code, "faults: " + code);
        check(slurp(log).rfind("first\n", 0) == 0, "faults: the earlier line is unchanged after " + code);
        check(appendRecordLine(log, "third").ok() && linesOf(log).back() == "third", "faults: the next line is whole after " + code);
        // The same codes without the shared step, as before MG-4774.
        platform::AppendOptions p;
        p.failAt = fault;
        auto s = platform::appendDurable(dir / "plain", "x\n", p);
        check(!s.ok() && s.error().code == code, "faults: plain append " + code);
    }
    const fs::path log = dir / "refused";
    auto r = appendRecordLine(log, []() -> Result<std::string> { return Error{"test.no", "no"}; });
    check(!r.ok() && r.error().code == "test.no" && !fs::exists(log), "faults: a refused check writes nothing");
    r = appendRecordLine(log, std::string());
    check(r.ok() && r.value() == 0 && !fs::exists(log), "faults: an empty text writes nothing");
}

void locked(const fs::path& work) {
    const fs::path dir = fresh(work, "locked");
    const fs::path log = dir / ai::sendrights::kFileName;
    put(log, "first\n");
    platform::BoundedResult held;
    std::thread holder([&] { held = child({"hold", log.string()}, 25.0); });  // stopped after 25 s while it holds the lock
    check(waitForFile(dir / "held"), "locked: the other program holds the log");
    RecordAppendOptions o;
    o.lockWait = std::chrono::milliseconds(200);
    const auto t = std::chrono::steady_clock::now();
    auto r = appendRecordLine(log, "second", o);
    const auto took = std::chrono::steady_clock::now() - t;
    check(!r.ok() && r.error().code == "io.lock_timeout" && slurp(log) == "first\n", "locked: refused, nothing written");
    check(took < std::chrono::seconds(8), "locked: refused soon after the limit");
    // The person's confirmation waits for its 10 s, then the send is refused and nothing is written.
    const auto c = ai::sendrights::appendSongRecord(dir, song("p", 1), "test route", 5);
    check(!c.ok() && c.error().code == ai::sendrights::kRecordFailedCode && c.error().message.find("nothing was sent") != std::string::npos,
          "locked: a confirmation that can't be written refuses the send");
    check(linesOf(log).size() == 1, "locked: no confirmation written");
    holder.join();
    check(held.kind == platform::RunKind::Timeout, "locked: the holder was stopped while it held the log");
    check(appendRecordLine(log, "second").ok() && slurp(log) == "first\nsecond\n", "locked: a stopped program does not block the log");
}

// One user of the log gives the lock back and takes it again at once, over and over. A waiting append must still get its turn:
// under load, programs that only looked now and then found the lock taken for 10 s and their line was refused.
void turn(const fs::path& work) {
#if defined(_WIN32)
    const fs::path log = fresh(work, "turn") / "log.jsonl";
    std::atomic<bool> started{false}, stop{false};
    std::thread busy([&] {
        while (!stop) {
            platform::NamedProcessLock lock(recordLockName(log));
            if (!lock.acquire(true)) return;
            started = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    });
    while (!started) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    RecordAppendOptions o;
    o.lockWait = std::chrono::seconds(3);
    int written = 0;
    for (int i = 0; i < 4; ++i) written += appendRecordLine(log, lineText("w", i), o).ok();
    stop = true;
    busy.join();
    check(written == 4, "turn: a waiting append gets the lock between two uses (" + std::to_string(written) + " of 4)");
    check(linesOf(log).size() == static_cast<std::size_t>(written), "turn: a line for each append that reported success, and no other");
#else
    (void)work;  // POSIX has no wait for a file lock with a limit; there the step still looks every 5 ms
#endif
}

void unreadable(const fs::path& work) {
    const fs::path dir = fresh(work, "unreadable");
    const fs::path log = dir / "log.jsonl";
    put(log, "first");
#if defined(_WIN32)
    std::FILE* keep = _wfsopen(log.c_str(), L"ab", 0x30 /* _SH_DENYRD: others may write but not read */);
    check(keep != nullptr, "unreadable: the log is held open");
#else
    fs::permissions(log, fs::perms::owner_write);
    if (std::ifstream(log).good()) {  // a user that may read everything
        std::printf("unreadable: skipped, this user can read every file\n");
        return;
    }
#endif
    auto r = appendRecordLine(log, "second");
    check(!r.ok() && r.error().code == "io.read", "unreadable: refused with io.read" + (r.ok() ? std::string() : " (" + r.error().code + ")"));
#if defined(_WIN32)
    if (keep) std::fclose(keep);
#else
    fs::permissions(log, fs::perms::owner_read | fs::perms::owner_write);
#endif
    check(slurp(log) == "first", "unreadable: nothing written");
}

void bench(const fs::path& work) {
    const fs::path dir = fresh(work, "bench");
    constexpr int kLines = 500;
    const std::string line = lineText("bench", 1);
    const auto time = [&](const char* name, auto&& add) {
        std::vector<double> us;
        for (int i = 0; i < kLines; ++i) {
            const auto t = std::chrono::steady_clock::now();
            if (!add()) ++failures;
            us.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count());
        }
        std::sort(us.begin(), us.end());
        std::printf("bench %s: median %.0f us, p95 %.0f us per line (%d lines)\n", name, us[kLines / 2], us[kLines * 95 / 100], kLines);
    };
    for (int round = 0; round < 3; ++round) {
        time("plain", [&] { return platform::appendDurable(dir / "plain.jsonl", line + "\n").ok(); });
        time("step", [&] { return appendRecordLine(dir / "step.jsonl", line).ok(); });
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(shared_log_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "child" && argc > 3) return childMain(std::vector<std::string>(argv + 2, argv + argc));
    if (mode == "bench" && argc == 3) {
        bench(argv[2]);
    } else if (mode == "run" && argc == 4) {
        self = argv[2];
        const fs::path work = argv[3];
        halfLine(work);
        faults(work);
        locked(work);
        turn(work);
        unreadable(work);
        races(work);
    } else {
        std::printf("usage: shared_log_check run <self exe> <work folder> | bench <work folder>\n");
        return 2;
    }
    if (failures) {
        std::printf("shared_log_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("shared_log_check: OK\n");
    return 0;
}
