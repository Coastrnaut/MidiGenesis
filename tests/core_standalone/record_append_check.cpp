// MG-4757: one writer at a time in a song record and in a decision log. A second entry between the read and the write, two
// programs with 100 entries each, a write that stops halfway, a held record and a killed program: every entry that was
// reported is in the log, the chain is valid, and a refused or failed entry leaves the bytes as they were. Synthetic records
// in this test's own temporary folder only.
#include "mg_test_main.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_record.h"
#include "mg_temp_dir.h"

using namespace mg;
using namespace mg::factory;
namespace fs = std::filesystem;

namespace {

#define CHECK(x) do { if (!(x)) { std::printf("record_append_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

const std::string kHash(64, 'a');
// The two entries of `writtenForm`, as the program of the drop c3c9a59fe9 wrote them, before MG-4757, with this test's fixed time.
const char* const kPinnedLog = "d6fec32c5d452febfd560d8858bcb8542bbc3310b53d06f670e46d3eb6a33333";
const char* const kPinnedDecisions = "3b7e027446105529fe62652b1dd7b8f12b6b90074c7c9adb5ace7d95a9bb83d7";

Json header() {
    return JsonObject{{"schema", kSongSchema}, {"run_id", "run-test"}, {"cell", 1}, {"purpose", "dev"}, {"mock", false},
                      {"build", JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}}},
                      {"brief", JsonObject{{"sha256", kHash}, {"seed", "7"}}},
                      {"prompt", JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", kHash}}},
                      {"arm", JsonObject{{"label", "cli x funk-chart3@1"}, {"route", "cli"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}}},
                      {"cli", JsonObject{{"version", "0.0.0"}, {"flags", JsonArray{}}, {"argv_sha256", kHash}, {"auth_mode", "subscription"}}},
                      {"consent", "consent-test-1"},
                      {"created", JsonObject{{"utc", "2026-12-17T20:00:00Z"}, {"est", "2026-12-17T15:00:00-05:00"}}}};
}

EventInput entry(const std::string& reason) {
    EventInput e;
    e.kind = "decision";  // allowed in both logs
    e.authorKind = "tool";
    e.author = "test";
    e.authorVersion = "1";
    e.reason = reason;
    e.utc = "2026-12-17T20:01:00Z";
    e.data = JsonObject{{"rule", "test"}, {"value", reason}};
    return e;
}

std::string bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int lines(const fs::path& p) {
    int n = 0;
    for (const char c : bytes(p)) n += c == '\n';
    return n;
}

bool ok(const char* what, const Result<Json>& r) {
    if (!r) std::printf("record_append_check: %s: %s %s\n", what, r.error().code.c_str(), r.error().message.c_str());
    return r.ok();
}

bool song(const fs::path& d) {
    const auto h = writeHeader(d.string(), header());
    if (!h) std::printf("record_append_check: header: %s %s\n", h.error().code.c_str(), h.error().message.c_str());
    return h.ok();
}

bool clean(const RecordCheck& c) {
    for (const auto& p : c.problems) std::printf("record_append_check: problem %s %s\n", p.code.c_str(), p.detail.c_str());
    return c.problems.empty();
}

// The two logs behind one form, so that each case runs on both.
struct Kind {
    const char* file;
    bool decisions;
    Result<Json> add(const fs::path& d, const std::string& reason, const RecordAppendOptions& o = {}) const {
        return decisions ? appendDecision(d.string(), entry(reason), o) : appendEvent(d.string(), entry(reason), o);
    }
    bool prepare(const fs::path& d) const {
        std::error_code ec;
        fs::create_directories(d, ec);
        return decisions || song(d);
    }
    RecordCheck check(const fs::path& d) const { return decisions ? checkDecisions(d.string()) : checkRecord(d.string()); }
};

// A second writer comes between the read and the write of the first: both entries are kept, in a valid chain.
int between(const fs::path& d, const Kind& k) {
    CHECK(k.prepare(d));
    CHECK(ok("first", k.add(d, "first")));
    std::atomic<bool> secondDone{false};
    bool secondOk = false;
    std::thread second;
    RecordAppendOptions o;
    o.beforeWriteForTest = [&] {
        second = std::thread([&] {
            secondOk = ok("second writer", k.add(d, "second writer"));
            secondDone = true;
        });
        // With the lock the second writer cannot finish now; without it, it does.
        for (int i = 0; i < 30 && !secondDone; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    };
    const bool firstOk = ok("first writer", k.add(d, "first writer", o));
    if (second.joinable()) second.join();
    CHECK(firstOk);
    CHECK(secondOk);
    CHECK(lines(d / k.file) == 3);
    CHECK(clean(k.check(d)));
    CHECK(ok("after", k.add(d, "after")));
    return 0;
}

// Every way a write can fail, with and without an earlier log: the bytes are as before and the next entry works.
int failures(const fs::path& root, const Kind& k) {
    int n = 0;
    for (const bool earlier : {true, false})
        for (const auto fault : {platform::AppendFault::Open, platform::AppendFault::Write, platform::AppendFault::ShortWrite,
                                 platform::AppendFault::Flush, platform::AppendFault::DiskFull}) {
            const fs::path d = root / ("fail-" + std::to_string(++n));
            CHECK(k.prepare(d));
            if (earlier) CHECK(ok("earlier", k.add(d, "earlier")));
            const std::string before = bytes(d / k.file);
            RecordAppendOptions o;
            o.failAtForTest = fault;
            const auto r = k.add(d, "lost", o);
            CHECK(!r);
            CHECK(r.error().code.rfind("io.", 0) == 0);
            CHECK(r.error().message.find("; the entry was not added") != std::string::npos);
            CHECK(r.error().message.find("could not be removed") == std::string::npos);
            CHECK(bytes(d / k.file) == before);
            CHECK(fs::exists(d / k.file) == earlier);
            CHECK(ok("next", k.add(d, "next")));
            CHECK(lines(d / k.file) == (earlier ? 2 : 1));
            CHECK(clean(k.check(d)));
        }
    // The unfinished line cannot be removed: the message names the file. The log is broken from then on, and it is never
    // repaired: the next entry is refused and changes nothing.
    const fs::path d = root / "fail-cut";
    CHECK(k.prepare(d));
    CHECK(ok("earlier", k.add(d, "earlier")));
    RecordAppendOptions o;
    o.failAtForTest = platform::AppendFault::ShortWrite;
    o.cutFailsForTest = true;
    const auto r = k.add(d, "lost", o);
    CHECK(!r);
    CHECK(r.error().message.find("could not be removed from " + pathToUtf8(d / k.file)) != std::string::npos);
    const std::string broken = bytes(d / k.file);
    CHECK(!k.add(d, "refused"));
    CHECK(bytes(d / k.file) == broken);
    return 0;
}

// A program that does not know the lock adds a line between the read and the write: its line stays, ours is refused.
int foreignLine(const fs::path& d, const Kind& k) {
    CHECK(k.prepare(d));
    CHECK(ok("first", k.add(d, "first")));
    const std::string foreign = "{\"foreign\":true}\n";
    const std::string before = bytes(d / k.file);
    RecordAppendOptions o;
    o.beforeWriteForTest = [&] { std::ofstream(d / k.file, std::ios::binary | std::ios::app) << foreign; };
    const auto r = k.add(d, "late", o);
    CHECK(!r);
    CHECK(r.error().code == "factory.record_busy");
    CHECK(r.error().message.find("this entry was not added") != std::string::npos);
    CHECK(bytes(d / k.file) == before + foreign);
    return 0;
}

// The same line comes at the last instant, after the look at the length, and then our write fails: with no byte of ours in
// the log nothing is cut, and with some bytes the foreign line still stays and the message names the file. The same for a log
// that did not exist before.
int foreignTail(const fs::path& root, const Kind& k) {
    const std::string foreign = "{\"foreign\":true}\n";
    int n = 0;
    for (const bool earlier : {true, false})
        for (const auto fault : {platform::AppendFault::Open, platform::AppendFault::Write, platform::AppendFault::DiskFull,
                                 platform::AppendFault::ShortWrite, platform::AppendFault::Flush}) {
            const fs::path d = root / ("tail-" + std::to_string(++n));
            CHECK(k.prepare(d));
            if (earlier) CHECK(ok("earlier", k.add(d, "earlier")));
            const std::string before = bytes(d / k.file) + foreign;
            RecordAppendOptions o;
            o.failAtForTest = fault;
            o.afterCheckForTest = [&] { std::ofstream(d / k.file, std::ios::binary | std::ios::app) << foreign; };
            const auto r = k.add(d, "lost", o);
            CHECK(!r);
            const std::string now = bytes(d / k.file);
            CHECK(now.rfind(before, 0) == 0);  // every foreign byte is there
            const bool oursLeft = now.size() > before.size();
            CHECK(oursLeft == (fault == platform::AppendFault::ShortWrite || fault == platform::AppendFault::Flush));
            CHECK((r.error().message.find("could not be removed from") != std::string::npos) == oursLeft);
        }
    return 0;
}

int twoPrograms(const std::string& runner, const fs::path& d, const Kind& k) {
    CHECK(k.prepare(d));
    int code[2] = {-1, -1};
    std::string out[2];
    std::vector<std::thread> t;
    for (int i = 0; i < 2; ++i)
        t.emplace_back([&, i] {
            const auto r = platform::runCommand(runner, {"record_append_check", "add", pathToUtf8(d), k.decisions ? "decisions" : "song", "program" + std::to_string(i)});
            code[i] = r.exitCode;
            out[i] = r.out;
        });
    for (auto& x : t) x.join();
    for (int i = 0; i < 2; ++i)
        if (code[i] != 0) std::printf("record_append_check: program %d: exit %d\n%s\n", i, code[i], out[i].c_str());
    CHECK(code[0] == 0 && code[1] == 0);
    CHECK(lines(d / k.file) == 200);
    CHECK(clean(k.check(d)));
    return 0;
}

int addMany(const fs::path& d, const Kind& k, const std::string& who) {
    RecordAppendOptions o;
    o.waitMs = 60000;  // 200 flushed writes on a busy disk; the short limit has its own case
    for (int i = 0; i < 100; ++i) CHECK(ok(who.c_str(), k.add(d, who + "-" + std::to_string(i), o)));
    return 0;
}

// A record that is held gives a clear refusal within the limit; a program killed while holding it does not block it.
int heldAndKilled(const std::string& runner, const fs::path& root) {
    const Kind k{kEventsFile, false};
    const fs::path d = root / "held";
    CHECK(k.prepare(d));
    CHECK(ok("first", k.add(d, "first")));
    const std::string before = bytes(d / kEventsFile);
    Result<Json> late = Result<Json>::fail("not_run", "");
    std::chrono::milliseconds waited{0};
    RecordAppendOptions holder;
    holder.beforeWriteForTest = [&] {
        std::thread([&] {
            RecordAppendOptions o;
            o.waitMs = 200;
            const auto start = std::chrono::steady_clock::now();
            late = k.add(d / "." / "", "late", o);  // the same folder, named in another way
            waited = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        }).join();
    };
    CHECK(ok("holder", k.add(d, "holder", holder)));
    CHECK(!late);
    CHECK(late.error().code == "factory.record_busy");
    CHECK(late.error().message.find("this entry was not added") != std::string::npos);
    CHECK(waited.count() >= 200 && waited.count() < 5000);
    CHECK(lines(d / kEventsFile) == 2);
    CHECK(bytes(d / kEventsFile).rfind(before, 0) == 0);

    // Without a limit of its own a writer waits the promised 5 seconds. The upper bound leaves room for a busy computer.
    CHECK(RecordAppendOptions{}.waitMs == 5000);
    late = Result<Json>::fail("not_run", "");
    holder.beforeWriteForTest = [&] {
        std::thread([&] {
            const auto start = std::chrono::steady_clock::now();
            late = k.add(d, "late");
            waited = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        }).join();
    };
    CHECK(ok("second holder", k.add(d, "second holder", holder)));
    CHECK(!late);
    CHECK(late.error().code == "factory.record_busy");
    CHECK(waited.count() >= 5000 && waited.count() < 30000);
    CHECK(lines(d / kEventsFile) == 3);

    const auto killed = platform::runCommand(runner, {"record_append_check", "die", pathToUtf8(d)});
    CHECK(killed.exitCode == 7);
    CHECK(lines(d / kEventsFile) == 3);
    CHECK(ok("after the killed program", k.add(d, "after")));
    CHECK(clean(checkRecord(d.string())));
    return 0;
}

// Another program's header takes the name while ours is being written.
int headerRace(const fs::path& d) {
    platform::SaveOptions save;
    save.beforePublish = [&] { std::ofstream(d / kRecordFile, std::ios::binary) << "foreign\n"; };
    const auto r = writeHeader(d.string(), header(), save);
    CHECK(!r);
    CHECK(r.error().code == "factory.record_exists");
    CHECK(bytes(d / kRecordFile) == "foreign\n");
    for (const auto step : {platform::SaveStep::Create, platform::SaveStep::Write, platform::SaveStep::Flush, platform::SaveStep::Replace,
                            platform::SaveStep::FolderFlush}) {
        const fs::path f = d.parent_path() / ("header-" + std::to_string(static_cast<int>(step)));
        platform::SaveOptions failing;
        failing.failAt = step;
        CHECK(!writeHeader(f.string(), header(), failing));
        CHECK(fs::is_empty(f));  // no header and no temporary file
        CHECK(song(f));
    }
    return 0;
}

int brokenLog(const fs::path& d) {
    CHECK(song(d));
    CHECK(ok("first", appendEvent(d.string(), entry("first"))));
    std::ofstream(d / kEventsFile, std::ios::binary | std::ios::app) << "{\"schema\":\"mg.fac";
    const std::string before = bytes(d / kEventsFile);
    const auto r = appendEvent(d.string(), entry("second"));
    CHECK(!r);
    CHECK(r.error().code == "factory.record_chain");
    CHECK(bytes(d / kEventsFile) == before);
    // The last entry is whole except for its line end: refused as well, so that it never becomes valid by a later write.
    const fs::path e = d.parent_path() / "no-line-end";
    CHECK(song(e));
    CHECK(ok("first", appendEvent(e.string(), entry("first"))));
    fs::resize_file(e / kEventsFile, fs::file_size(e / kEventsFile) - 1);
    const std::string whole = bytes(e / kEventsFile);
    CHECK(!appendEvent(e.string(), entry("second")));
    CHECK(bytes(e / kEventsFile) == whole);
    return 0;
}

int writtenForm(const fs::path& root) {
    std::string pins[2];
    const char* const want[2] = {kPinnedLog, kPinnedDecisions};
    const Kind kinds[2] = {{kEventsFile, false}, {kDecisionsFile, true}};
    for (int i = 0; i < 2; ++i) {
        const fs::path d = root / ("form-" + std::to_string(i));
        CHECK(kinds[i].prepare(d));
        std::string text;
        for (const char* reason : {"one", "two"}) {
            const auto r = kinds[i].add(d, reason);
            CHECK(ok(reason, r));
            text += r.value().dump() + "\n";
        }
        CHECK(bytes(d / kinds[i].file) == text);
        pins[i] = sha256Hex(text);
    }
    for (int i = 0; i < 2; ++i)
        if (pins[i] != want[i]) {
            std::printf("record_append_check: %s: written form %s, pinned %s\n", kinds[i].file, pins[i].c_str(), want[i]);
            return 1;
        }
    return 0;
}

int all(const std::string& runner) {
    const mgtest::ScopedTempDir tmp("mg4757_");
    CHECK(tmp.ok());
    const Kind kinds[2] = {{kEventsFile, false}, {kDecisionsFile, true}};
    int failed = 0;  // every group runs, so that a plant shows all the cases it turns red
    for (const Kind& k : kinds) {
        const fs::path root = tmp.path() / (k.decisions ? "decisions" : "song");
        failed += between(root / "between", k);
        failed += failures(root, k);
        failed += foreignLine(root / "foreign", k);
        failed += foreignTail(root / "tail", k);
        failed += twoPrograms(runner, root / "two", k);
    }
    failed += heldAndKilled(runner, tmp.path());
    failed += headerRace(tmp.path() / "header-race");
    failed += brokenLog(tmp.path() / "broken");
    failed += writtenForm(tmp.path());
    if (failed == 0) std::printf("record_append_check: OK\n");
    return failed == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(record_append_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "add" && argc == 5) {
        const bool decisions = std::string(argv[3]) == "decisions";
        return addMany(pathFromUtf8(argv[2]), Kind{decisions ? kDecisionsFile : kEventsFile, decisions}, argv[4]);
    }
    if (mode == "die" && argc == 3) {
        RecordAppendOptions o;
        o.beforeWriteForTest = [] { platform::terminateNow(7); };
        (void)appendEvent(argv[2], entry("killed"), o);
        return 1;
    }
    return all(argv[0]);
}
