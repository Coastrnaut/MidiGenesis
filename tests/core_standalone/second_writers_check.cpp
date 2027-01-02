// MG-4916: files of a person with a second writer. Copies of this program are the other programs. Offline, 0 sends; everything
// is written in the given work folder, which is emptied first.
//   second_writers_check run <self exe> <work folder>
//     events     8 programs add 100 entries each to one events.log that ends in a cut-off line: 800 whole entries (SC-001)
//     progress   the same for progress.tsv
//     stall      20 races of two watches of one stalled run: one stall entry (SC-002)
//     rollback   20 races of two programs that go back from one selection: one succeeds, one is told that it changed (SC-003)
//     held       another program holds the file: a log entry comes after the wait, a stall entry and a rollback are left (SC-005)
//   second_writers_check child <mode> <folder> <who>   the other programs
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
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/workspace/experiment_controller.h"
#include "midigenesis/workspace/experiment_monitor.h"
#include "midigenesis/workspace/revision_store.h"

namespace fs = std::filesystem;
namespace fac = mg::ai::factory;
using namespace mg;

namespace {

constexpr std::int64_t kStart = 1800000000;
constexpr int kLines = 100;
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
void put(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary | std::ios::trunc) << text;
}
fs::path fresh(const fs::path& work, const std::string& name) {
    std::error_code ec;
    fs::remove_all(work / name, ec);
    fs::create_directories(work / name);
    return work / name;
}
std::vector<std::string> entriesOf(const fs::path& p) {  // every line with text
    std::vector<std::string> out;
    std::istringstream in(slurp(p));
    for (std::string l; std::getline(in, l);)
        if (!l.empty()) out.push_back(l);
    return out;
}
int countOf(const std::string& text, const std::string& what) {
    int n = 0;
    for (std::size_t i = text.find(what); i != std::string::npos; i = text.find(what, i + 1)) ++n;
    return n;
}
bool waitForFile(const fs::path& p) {
    std::error_code ec;
    for (int i = 0; i < 60000; ++i) {
        if (fs::exists(p, ec)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

std::string progressLine(const std::string& who, int n) { return std::to_string(n) + "\t" + who + "\t1\treplied\tfactory.test"; }

int childMain(const std::string& mode, const fs::path& dir, const std::string& who) {
    if (mode == "rollback" || mode == "rollback_store") {
        std::int64_t seen = 5;
        if (mode == "rollback_store") {
            const auto at = rev::RevisionStore(dir).pointer("146");
            if (!at.ok() || !at.value()) return 8;
            seen = at.value()->generation;
        }
        put(dir / "race" / ("ready-" + who), "1");
        if (!waitForFile(dir / "race" / "go")) return 6;
        const auto r = monitor::FolderMonitorSource(dir).rollback("146", seen);
        if (!r.ok()) put(dir / "race" / ("why-" + who), r.error().message);
        std::printf("%s", r.ok() ? "done" : r.error().code.c_str());
        return 0;
    }
    put(dir / "race" / ("ready-" + who), "1");
    if (!waitForFile(dir / "race" / "go")) return 6;
    if (mode == "stall") {
        const auto w = fac::watchOnce(dir, kStart + 705, 600, 0);
        std::printf("%s", w.ok() && w.value().stalled ? "stalled" : "no");
        return 0;
    }
    bool ok = true;
    for (int i = 0; i < kLines; ++i)
        ok = (mode == "events" ? fac::appendEvent(dir, kStart, who, i, 1, "sending", "factory.test") : fac::appendProgressLine(dir, progressLine(who, i))) && ok;
    return ok ? 0 : 7;
}

// Holds the lock of a file in a thread of its own until let go: for every other thread and program it is a second program.
class Holder {
public:
    explicit Holder(const fs::path& file) : t_([this, file] {
        platform::NamedProcessLock lock(recordLockName(file));
        state_ = lock.acquire(true) ? 1 : 2;
        while (!done_) std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }) {
        while (state_ == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        check(state_ == 1, "the test holds the lock");
    }
    ~Holder() {
        done_ = true;
        t_.join();
    }

private:
    std::atomic<int> state_{0};
    std::atomic<bool> done_{false};
    std::thread t_;  // last: it uses the two above
};

// Starts one program per name at the same moment. `held`: a file whose lock is held for 300 ms after the start, so that every
// program has made the checks that it makes before that lock.
std::vector<std::string> race(const std::string& mode, const fs::path& dir, const std::vector<std::string>& names, const fs::path& held = {}) {
    std::error_code ec;
    fs::remove_all(dir / "race", ec);
    std::vector<platform::BoundedResult> out(names.size());
    std::vector<std::thread> threads;
    platform::BoundedOptions o;
    o.timeoutSeconds = 240;
    for (std::size_t i = 0; i < names.size(); ++i)
        threads.emplace_back([&, i] { out[i] = platform::runBounded(self, {"second_writers_check", "child", mode, dir.string(), names[i]}, o); });
    for (const auto& n : names) check(waitForFile(dir / "race" / ("ready-" + n)), mode + ": program " + n + " started");
    {
        std::unique_ptr<Holder> holder;
        if (!held.empty()) holder = std::make_unique<Holder>(held);
        put(dir / "race" / "go", "1");
        if (holder) std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    for (auto& t : threads) t.join();
    std::vector<std::string> text;
    for (const auto& r : out) {
        check(r.exitCode == 0, mode + ": every program ended well");
        text.push_back(r.out);
    }
    return text;
}

const std::vector<std::string> kEight{"a", "b", "c", "d", "e", "f", "g", "h"};

void logs(const fs::path& work) {
    const fs::path dir = fresh(work, "logs");
    // The bytes of a normal entry are as before: six fields, tabs, one line end.
    check(fac::appendEvent(dir, kStart, "start", 3, 1, "sending") && fac::appendEvent(dir, kStart, "end", 3, 1, "replied", "x\ty\nz"), "events: two entries");
    const std::string text = slurp(dir / "events.log"), time = text.substr(0, text.find('\t'));
    check(!time.empty() && text.rfind(time + "\tstart\t3\t1\tsending\t\n" + time + "\tend\t3\t1\treplied\t", 0) == 0 && countOf(text, "\n") == 2 && countOf(text, "\t") == 10,
          "events: the bytes of a normal entry");
    check(fac::appendProgressLine(dir / "new", "1\tA\t2\treplied\t") && slurp(dir / "new" / "progress.tsv") == "1\tA\t2\treplied\t\n", "progress: the bytes of a normal line");

    for (const std::string mode : {"events", "progress"}) {
        const fs::path d = fresh(work, mode), file = d / (mode == "events" ? "events.log" : "progress.tsv");
        put(file, "cut-off");
        (void)race(mode, d, kEight);
        check(slurp(file).rfind("cut-off\n", 0) == 0, mode + ": the cut-off line is unchanged");
        std::map<std::string, int> seen;
        for (const auto& l : entriesOf(file)) ++seen[mode == "events" ? l.substr(std::min(l.size(), l.find('\t'))) : l];
        std::size_t whole = 0;
        for (const auto& who : kEight)
            for (int i = 0; i < kLines; ++i)
                whole += seen[mode == "events" ? "\t" + who + "\t" + std::to_string(i) + "\t1\tsending\tfactory.test" : progressLine(who, i)] == 1;
        std::printf("%s: %zu of 800 lines whole, each once\n", mode.c_str(), whole);
        check(whole == 800 && entriesOf(file).size() == 801, mode + ": 800 whole lines, each once, and the cut-off one");
    }
}

// A run whose only attempt ended long ago while its status says running, as a stalled runner leaves it.
void stalledRun(const fs::path& d) {
    const Json cli(JsonObject{{"schema", Json(fac::kArmSchema)}, {"route", Json("cli")}, {"model", Json("m")}, {"cli_version", Json("0.0.0-fake")}});
    std::vector<fac::Cell> cells;
    for (int i = 1; i <= 3; ++i) cells.push_back(fac::Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    const auto arm = fac::parseArm(cli, d);
    check(arm.ok() && fac::planRun(arm.value(), cells, "p", d, 1).ok(), "stall: the run is planned");
    put(d / "cells" / "001" / "attempt-1" / "record.json",
        Json(JsonObject{{"schema", Json(fac::kAttemptSchema)}, {"state", Json("held")}, {"code", Json("factory.seam_unresolved")}, {"started_at", Json(kStart)}, {"ended_at", Json(kStart + 5)}}).dump());
    put(d / "status.json", Json(JsonObject{{"state", Json("running")}, {"started_at", Json(kStart)}}).dump());
    put(d / "runner.lock", Json(JsonObject{{"pid", Json(999999)}, {"start_time", Json("x")}, {"host", Json("test-host")}, {"started_at", Json(kStart)}, {"heartbeat_at", Json(kStart)}}).dump());
}

void stall(const fs::path& work) {
    const fs::path d = fresh(work, "stall");
    stalledRun(d);
    int good = 0;
    for (int i = 0; i < 20; ++i) {
        std::error_code ec;
        fs::remove(d / "events.log", ec);
        fs::remove(d / "stall.json", ec);
        const auto said = race("stall", d, {"a", "b"}, d / "events.log");
        if (said[0] == "stalled" && said[1] == "stalled" && countOf(slurp(d / "events.log"), "\tstall\t") == 1 && fs::exists(d / "stall.json")) ++good;
    }
    std::printf("stall: one entry in %d of 20 races\n", good);
    check(good == 20, "stall: one entry in every race, and both watches tell the person");
}

void oldResults(const fs::path& d) {
    put(d / "revisions" / "r1.json", R"({"id":"r1","title":"146","verified":true})");
    put(d / "revisions" / "r2.json", R"({"id":"r2","title":"146","verified":true})");
    put(d / "pointers" / "146.json", R"({"title":"146","revision":"r2","generation":5,"prior":["r1"]})");
}

std::int64_t storeGeneration = 0;
// A revision store whose title 146 has moved from its first version to a second one. Returns the first version's id.
std::string storeResults(const fs::path& d) {
    rev::RevisionStore store(d);
    const auto chart1 = store.putArtifact("TITLE 146\nBASS a\n"), midi1 = store.putArtifact("MThd-1");
    const auto chart2 = store.putArtifact("TITLE 146\nBASS b\n"), midi2 = store.putArtifact("MThd-2");
    if (!chart1.ok() || !midi1.ok() || !chart2.ok() || !midi2.ok()) return check(false, "rollback: the store's files"), std::string();
    rev::Revision a;
    a.title = "146";
    a.kind = "original";
    a.pair = exper::DigestPair{chart1.value(), midi1.value()};
    const auto first = store.addRevision(a);
    if (!first.ok() || !store.setTrusted("146", first.value().id).ok()) return check(false, "rollback: the store's first version"), std::string();
    rev::Revision b;
    b.title = "146";
    b.kind = "step";
    b.parent = first.value().id;
    b.pair = exper::DigestPair{chart2.value(), midi2.value()};
    const auto second = store.addRevision(b);
    const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (!second.ok() || !exper::takeLease(d, "146", "test", now, 3600).ok()) return check(false, "rollback: the store's second version"), std::string();
    rev::RevisionStore::Promotion p;
    p.title = "146";
    p.candidate = second.value().id;
    p.expectedParent = first.value().id;
    p.holder = "test";
    p.expectedGeneration = 0;
    const bool moved = store.promote(p).ok() && exper::releaseLease(d, "146", "test").ok();
    const auto at = store.pointer("146");
    if (!moved || !at.ok() || !at.value()) return check(false, "rollback: the store's selection"), std::string();
    storeGeneration = at.value()->generation;
    return first.value().id;
}

// What the two programs of a failed race answered, and what they left.
void tellRace(const std::string& mode, int number, const fs::path& d, const std::vector<std::string>& said, const fs::path& selection, const fs::path& journal) {
    std::printf("%s: race %d failed: answers '%s' and '%s'; reasons a '%s', b '%s'\n  selection: %s\n  journal: %s\n", mode.c_str(), number + 1,
                said[0].c_str(), said[1].c_str(), slurp(d / "race" / "why-a").c_str(), slurp(d / "race" / "why-b").c_str(), slurp(selection).c_str(),
                slurp(journal).c_str());
}

void rollback(const fs::path& work) {
    int good = 0;
    for (int i = 0; i < 20; ++i) {
        const fs::path d = fresh(work, "rollback");
        oldResults(d);
        auto said = race("rollback", d, {"a", "b"}, d / "pointers" / "146.journal");
        std::sort(said.begin(), said.end());
        const auto now = Json::parse(slurp(d / "pointers" / "146.json"));
        const auto journal = entriesOf(d / "pointers" / "146.journal");
        if (said == std::vector<std::string>{"done", "monitor.rollback.stale"} && now.ok() && now.value()["generation"].asInt() == 6 &&
            now.value()["revision"].asString() == "r1" && journal.size() == 1 && Json::parse(journal[0]).ok())
            ++good;
        else tellRace("rollback", i, d, said, d / "pointers" / "146.json", d / "pointers" / "146.journal");
    }
    std::printf("rollback: one step in %d of 20 races\n", good);
    check(good == 20, "rollback: one succeeds, the other is told that the selection changed");

    // The same in a folder with a revision store.
    int stored = 0;
    for (int i = 0; i < 20; ++i) {
        const fs::path d = fresh(work, "rollback_store");
        const std::string first = storeResults(d);
        if (first.empty()) break;
        auto said = race("rollback_store", d, {"a", "b"}, d / "journal" / "146.jsonl");
        std::sort(said.begin(), said.end());
        const auto now = rev::RevisionStore(d).pointer("146");
        int prepared = 0;
        for (const auto& l : entriesOf(d / "journal" / "146.jsonl")) prepared += l.find("rollback_prepared") != std::string::npos;
        if (said == std::vector<std::string>{"done", "monitor.rollback.stale"} && now.ok() && now.value() && now.value()->revision == first &&
            now.value()->generation == storeGeneration + 1 && prepared == 1)
            ++stored;
        else tellRace("rollback_store", i, d, said, d / "pointers" / "146.json", d / "journal" / "146.jsonl");
    }
    std::printf("rollback: one step in %d of 20 races with a revision store\n", stored);
    check(stored == 20, "rollback: the same with a revision store");
}

double seconds(const std::chrono::steady_clock::time_point& since) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - since).count(); }

void held(const fs::path& work) {
    {
        const fs::path d = fresh(work, "held_log");
        stalledRun(d);
        put(d / "events.log", "cut-off");
        {
            Holder other(d / "events.log");
            auto t = std::chrono::steady_clock::now();
            check(fac::appendEvent(d, kStart, "start", 1, 1, "sending"), "held: the entry is there");
            check(seconds(t) < 4, "held: the entry came within 4 seconds");
            const auto lines = entriesOf(d / "events.log");
            check(lines.size() == 2 && lines[0] == "cut-off" && lines[1].find("\tstart\t1\t1\tsending\t") != std::string::npos, "held: the entry has a line of its own");
            const auto w = fac::watchOnce(d, kStart + 705, 600, 0);
            check(w.ok() && w.value().stalled && w.value().text.find("STALL") != std::string::npos, "held: the person is told about the stall");
            check(countOf(slurp(d / "events.log"), "\tstall\t") == 0 && !fs::exists(d / "stall.json"), "held: the stall entry waits for the next watch");
        }
        (void)fac::watchOnce(d, kStart + 706, 600, 0);
        (void)fac::watchOnce(d, kStart + 707, 600, 0);
        check(countOf(slurp(d / "events.log"), "\tstall\t") == 1 && fs::exists(d / "stall.json"), "held: the next watch adds it once");
        Holder other(d / "progress.tsv");
        check(fac::appendProgressLine(d, "7\tA\t1\treplied\t") && entriesOf(d / "progress.tsv").size() == 1, "held: the progress line is there");
    }
    {  // The log tells about the stall, not stall.json: an entry that a stop left out comes at the next watch, and no second one when stall.json can't be written.
        const fs::path d = fresh(work, "stall_log_decides");
        stalledRun(d);
        (void)fac::watchOnce(d, kStart + 705, 600, 0);
        std::error_code ec;
        fs::remove(d / "events.log", ec);
        (void)fac::watchOnce(d, kStart + 706, 600, 0);
        check(countOf(slurp(d / "events.log"), "\tstall\t") == 1, "stall: a noted stall without its entry gets the entry");
        const std::string anew = slurp(d / "events.log");  // ruling 349: the new log says first that the earlier one is lost
        check(countOf(anew, "\tlog_lost\t0\t1\tunknown\t") == 1 && anew.find("\tlog_lost\t") < anew.find("\tstall\t"), "stall: a new log begins with the loss of the earlier one");
        fs::remove(d / "stall.json", ec);
        fs::create_directories(d / "stall.json" / "in the way", ec);
        (void)fac::watchOnce(d, kStart + 707, 600, 0);
        (void)fac::watchOnce(d, kStart + 708, 600, 0);
        check(countOf(slurp(d / "events.log"), "\tstall\t") == 1, "stall: one entry when stall.json can't be written");
    }
    {  // a revision store: its journal is held before the change
        const fs::path d = fresh(work, "held_store_journal");
        const std::string first = storeResults(d);
        const std::string before = slurp(d / "pointers" / "146.json"), lines = slurp(d / "journal" / "146.jsonl");
        Holder other(d / "journal" / "146.jsonl");
        const auto t = std::chrono::steady_clock::now();
        const auto r = monitor::FolderMonitorSource(d).rollback("146", storeGeneration);
        check(!first.empty() && !r.ok() && r.error().message.find("nothing changed") != std::string::npos && seconds(t) < 8, "held: a held store journal refuses within 8 seconds");
        check(slurp(d / "pointers" / "146.json") == before && slurp(d / "journal" / "146.jsonl") == lines, "held: the store's selection and journal are unchanged");
    }
    {  // the journal is held after the change: going back is done, once, and the person is told
        const fs::path d = fresh(work, "held_store_closing");
        const std::string first = storeResults(d);
        std::unique_ptr<Holder> other;
        monitor::FolderMonitorSource source(d);
        source.setStoreBoundaryForTest([&](const std::string& at) {
            if (at == "rollback_swap") other = std::make_unique<Holder>(d / "journal" / "146.jsonl");
            return false;
        });
        const auto r = source.rollback("146", storeGeneration);
        check(other && r.ok() && r.value().revision == first && r.value().generation == storeGeneration + 1, "held: the selection went back one step");
        check(r.ok() && r.value().note.find("went back to " + first) != std::string::npos && r.value().note.find("Don't go back again") != std::string::npos &&
                  r.value().note.find("nothing changed") == std::string::npos, "held: the person is told that only the journal is open");
        other.reset();
        const auto again = source.rollback("146", storeGeneration);
        check(!again.ok() && again.error().code == "monitor.rollback.stale", "held: the same step can't be made twice");
        rev::RevisionStore store(d);
        const auto ended = store.recover("146");
        const auto at = store.pointer("146");
        check(ended.ok() && at.ok() && at.value() && at.value()->revision == first, "held: the store ends its journal and keeps the selection");
    }
    {  // an error after the change: never "nothing changed"
        const fs::path d = fresh(work, "store_error_after_change");
        const std::string first = storeResults(d);
        monitor::FolderMonitorSource source(d);
        source.setStoreBoundaryForTest([](const std::string& at) { return at == "rollback_swap"; });
        const auto r = source.rollback("146", storeGeneration);
        check(!r.ok() && r.error().message.find("nothing changed") == std::string::npos && r.error().message.find("the selection is now " + first) != std::string::npos,
              "held: an error after the change names the selection");
    }
    {  // the journal of the selection is held
        const fs::path d = fresh(work, "held_journal");
        oldResults(d);
        const std::string before = slurp(d / "pointers" / "146.json");
        Holder other(d / "pointers" / "146.journal");
        const auto t = std::chrono::steady_clock::now();
        const auto r = monitor::FolderMonitorSource(d).rollback("146", 5);
        check(!r.ok() && r.error().code == "monitor.rollback.journal" && seconds(t) < 8 && slurp(d / "pointers" / "146.json") == before &&
                  !fs::exists(d / "pointers" / "146.journal"),
              "held: a held journal refuses within 8 seconds and changes nothing");
    }
    // An older result folder, and a folder of the revision store (its selection names one earlier version): nothing changes.
    for (const std::string prior : {R"(["r1"])", R"("r1")"}) {
        const fs::path d = fresh(work, "held_selection");
        oldResults(d);
        const std::string before = R"({"title":"146","revision":"r2","generation":5,"prior":)" + prior + "}";
        put(d / "pointers" / "146.json", before);
        Holder other(d / "pointers" / "146.json");
        const auto t = std::chrono::steady_clock::now();
        const auto r = monitor::FolderMonitorSource(d).rollback("146", 5);
        check(!r.ok() && r.error().code == "monitor.rollback.busy" && r.error().message.find("nothing changed") != std::string::npos, "held: going back is refused (prior " + prior + ")");
        check(seconds(t) < 8 && slurp(d / "pointers" / "146.json") == before && !fs::exists(d / "pointers" / "146.journal"), "held: the selection and its journal are unchanged");
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(second_writers_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "child" && argc == 5) return childMain(argv[2], argv[3], argv[4]);
    if (mode != "run" || argc != 4) {
        std::printf("usage: second_writers_check run <self exe> <work folder>\n");
        return 2;
    }
    self = argv[2];
    const fs::path work = argv[3];
    logs(work);
    stall(work);
    rollback(work);
    held(work);
    if (failures) {
        std::printf("second_writers_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("second_writers_check: OK\n");
    return 0;
}
