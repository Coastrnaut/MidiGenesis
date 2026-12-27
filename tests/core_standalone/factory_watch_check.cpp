// MG-3669 Qt-free check: runner.lock (busy, takeover of a dead or silent holder, unreadable lock), restart recovery
// (a send left without an outcome becomes uncertain and is never resent), events.log, status.tsv, watch (counts, new
// events once, end codes), the stall alarm (once, never acting) and the needs-a-person list (all seven kinds; a clean
// run lists nothing). Mock route only: no program is started, no model is called, no connection is opened.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai::factory;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) { return Json::parse(readFile(p)).value(); }
void writeJson(const fs::path& p, const Json& j) { writeFile(p, j.dump(1)); }
int countOf(const std::string& text, const std::string& what) {
    int n = 0;
    for (std::size_t i = text.find(what); i != std::string::npos; i = text.find(what, i + 1)) ++n;
    return n;
}

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    return v;
}

Arm mockArm(const fs::path& dir) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

const Liveness kDead{[](long long, const std::string&) { return false; }, "test-host"};
const Liveness kAlive{[](long long, const std::string&) { return true; }, "test-host"};

}  // namespace

MG_TEST_MAIN(factory_watch_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_watch_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    const std::int64_t t0 = 1800000000;

    // --- the lock
    {
        const fs::path d = root / "lock";
        fs::create_directories(d);
        auto first = takeRunnerLock(d, t0, kAlive);
        check(first.ok() && first.value()["reason"].asString().empty() && first.value()["epoch"].asInt() == 1, "a free folder: the lock is taken, no takeover");
        auto busy = takeRunnerLock(d, t0 + 10, kAlive);
        check(!busy.ok() && busy.error().code == "factory.runner_busy", "a live holder: busy");
        auto gone = takeRunnerLock(d, t0 + 10, kDead);
        check(gone.ok() && gone.value()["reason"].asString() == "not_alive", "a dead holder: taken over (not_alive)");
        auto old = takeRunnerLock(d, t0 + 10 + kTakeoverSeconds + 1, kAlive);
        check(old.ok() && old.value()["reason"].asString() == "heartbeat_old", "a silent holder: taken over (heartbeat_old)");
        Json other = readJson(d / "runner.lock");
        other["host"] = Json("another-host");
        writeJson(d / "runner.lock", other);
        check(!takeRunnerLock(d, t0 + 200, kDead).ok(), "another host's fresh lock is never taken by the process test");
        writeFile(d / "runner.lock", "{not json");
        auto unreadable = takeRunnerLock(d, t0, kDead);
        check(!unreadable.ok() && unreadable.error().code == "factory.runner_busy", "an unreadable lock is held, not freed");
        fs::remove(d / "runner.lock");
        (void)takeRunnerLock(d, t0, kAlive);
        releaseRunnerLock(d);
        check(!fs::exists(d / "runner.lock"), "the runner removes its own lock");
    }

    // --- restart recovery, events.log, status.tsv, watch end codes
    const Arm arm = mockArm(root);
    const RouteResolver mock = [](const Arm& a, const fs::path&) { return makeMockRoute(a); };
    {
        const fs::path d = root / "restart";
        RunOptions o;
        o.runDir = d;
        o.capCells = 2;
        o.jobs = 1;
        o.liveness = kDead;
        auto first = runFactory(arm, pool(3), "p", mock, o);
        check(first.ok() && first.value().code == "factory.cap" && !fs::exists(d / "runner.lock"), "cap pause; lock released");
        // A runner that died mid-send: cell 2's record still says `sending`, its lock is left behind.
        Json rec = readJson(d / "cells" / "002" / "attempt-1" / "record.json");
        rec["state"] = Json("sending");
        writeJson(d / "cells" / "002" / "attempt-1" / "record.json", rec);
        // A runner that dies mid-send has no reply yet, so it has no reply receipt either (MG-1373 writes the receipt only
        // after a valid reply); the completed first run left one, which recovery would rightly adopt as a saved reply.
        fs::remove(d / "cells" / "002" / "attempt-1" / "reply-receipt.json");
        writeJson(d / "runner.lock", Json(JsonObject{{"pid", Json(999999)}, {"start_time", Json("x")}, {"host", Json("test-host")},
                                                     {"started_at", Json(t0)}, {"heartbeat_at", Json(t0)}}));
        RunOptions again;
        again.runDir = d;
        again.jobs = 1;
        again.liveness = kDead;
        auto busy = [&] {
            RunOptions b = again;
            b.liveness = kAlive;
            b.clock = [&] { return t0 + 5; };
            return runFactory(arm, pool(3), "p", mock, b);
        }();
        check(!busy.ok() && busy.error().code == "factory.runner_busy", "a live runner's folder is refused");
        auto second = runFactory(arm, pool(3), "p", mock, again);
        check(second.ok() && second.value().sends == 1, "restart sends only the cell with no attempt");
        // MG-3675: the record stays as written (sending); the recovery is a separate file
        const Json r2 = readJson(d / "cells" / "002" / "attempt-1" / "recovery.json");
        check(readJson(d / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "sending" &&
                  r2["state"].asString() == "uncertain" && r2["code"].asString() == "factory.runner_gone" &&
                  !fs::exists(d / "cells" / "002" / "attempt-2"),
              "the dead runner's send is uncertain and never resent");
        const std::string events = readFile(d / "events.log");
        check(countOf(events, "\ttakeover\t") == 1 && countOf(events, "\tuncertain\t2\t1\t") == 1 &&
                  countOf(events, "\tstart\t") == 3 && countOf(events, "\tend\t") == 3,
              "events: takeover, uncertain, three starts and three ends");
        const std::string tsv = readFile(d / "status.tsv");
        check(tsv.rfind("cell\ttitle\tstate\tclass\tattempts\tlast_change_utc\tnext_action\n", 0) == 0 && countOf(tsv, "\n") == 4 &&
                  tsv.find("2\tSong 2\tuncertain\tuncertain\t1\t") != std::string::npos,
              "status.tsv: header and one row per cell");
        auto w = watchOnce(d, t0, kDefaultStallSeconds, 0);
        check(w.ok() && w.value().ended && w.value().exitCode == 3 && w.value().text.find("counts:") == 0 &&
                  countOf(w.value().text, "\ttakeover\t") == 1,
              "watch: needs a person (exit 3), counts and the events");
        auto w2 = watchOnce(d, t0, kDefaultStallSeconds, w.value().offset);
        check(w2.ok() && countOf(w2.value().text, "\n") == 2, "watch prints each event once (counts and completion lines only)");
        auto c = completion(d);
        check(c.ok() && c.value().delivered == 2 && c.value().cells == 3 && c.value().attended && c.value().target == 95 &&
                  !c.value().met && w.value().text.find("completion: delivered 2 of 3 (66%); target 95% attended: below") != std::string::npos,
              "decision 207: completion 2 of 3, attended target 95%, below");
        auto a = attention(d, t0, kDefaultStallSeconds, kDead);
        check(a.ok() && a.value()["items"].size() == 2 && a.value()["items"].asArray()[0]["kind"].asString() == "cell" &&
                  a.value()["items"].asArray()[0]["next"].asString().find("factory rerun --cell 2") != std::string::npos &&
                  a.value()["items"].asArray()[1]["kind"].asString() == "completion",
              "attention: the uncertain cell with its next command, then the batch below its target");
    }

    // --- a clean run: watch exit 0, nothing needs a person
    {
        RunOptions o;
        o.runDir = root / "clean";
        (void)runFactory(arm, pool(2), "p", mock, o);
        auto w = watchOnce(o.runDir, t0, kDefaultStallSeconds, 0);
        check(w.ok() && w.value().exitCode == 0 && w.value().ended, "watch: done (exit 0)");
        auto a = attention(o.runDir, t0, kDefaultStallSeconds);
        check(a.ok() && a.value()["items"].size() == 0, "attention: nothing needs a person");
        auto c = completion(o.runDir);
        check(c.ok() && c.value().met && c.value().percent == 100.0, "decision 207: a clean attended run meets 95%");
        check(runStatus(o.runDir).value()["completion"]["met"].asBool(false), "status JSON carries the completion");
    }

    // --- decision 207: a detached (unattended) runner is held to 80%; decision 208: never inside MidiGenesis-out
    {
        RunOptions o;
        o.runDir = root / "unattended";
        o.attended = false;
        o.capCells = 4;
        (void)runFactory(arm, pool(5), "p", mock, o);
        auto c = completion(o.runDir);
        check(c.ok() && !c.value().attended && c.value().target == 80 && c.value().delivered == 4 && c.value().met &&
                  completionLine(c.value()) == "completion: delivered 4 of 5 (80%); target 80% unattended: met",
              "decision 207: unattended 4 of 5 meets 80%");
        check(runStatus(o.runDir).value()["completion"]["joined_not_accepted"].asInt(-1) == 0, "no joined song: the field says 0 and the line is as before");
        Completion three = c.value();
        three.joinedNotAccepted = 3;
        check(completionLine(three) == completionLine(c.value()) + "; 3 of them were joined from several replies and not yet accepted by a person",
              "MG-4250 FR-014: the number of joined songs follows the line: " + completionLine(three));
        auto out = planRun(arm, pool(1), "p", root / "MidiGenesis-out" / "run1");
        check(!out.ok() && out.error().code == "factory.out_repo" && !fs::exists(root / "MidiGenesis-out"),
              "decision 208: a run folder inside MidiGenesis-out is refused and nothing is written");
    }

    // --- the stall alarm: once, never acting; and every needs-a-person kind
    {
        Json cli(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("m")}, {"cli_version", Json("0.0.0-fake")}});
        const Arm cliArm = parseArm(cli, root).value();
        const fs::path d = root / "stall";
        auto pin = planRun(cliArm, pool(3), "p", d, 1);
        check(pin.ok(), "planned");
        writeJson(d / "cells" / "001" / "attempt-1" / "record.json",
                  Json(JsonObject{{"schema", Json(kAttemptSchema)}, {"state", Json("held")}, {"code", Json("factory.seam_unresolved")},
                                  {"started_at", Json(t0)}, {"ended_at", Json(t0 + 5)}}));
        writeFile(d / "events.log", "2027-01-15T08:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
        writeJson(d / "status.json", Json(JsonObject{{"state", Json("running")}, {"started_at", Json(t0)}}));
        writeJson(d / "runner.lock", Json(JsonObject{{"pid", Json(999999)}, {"start_time", Json("x")}, {"host", Json("test-host")},
                                                     {"started_at", Json(t0)}, {"heartbeat_at", Json(t0)}}));
        const std::string before = readFile(d / "cells" / "001" / "attempt-1" / "record.json");
        auto quiet = watchOnce(d, t0 + 60, 600, 0);
        check(quiet.ok() && !quiet.value().ended && !quiet.value().stalled, "no stall before the limit");
        auto w = watchOnce(d, t0 + 5 + 700, 600, 0);
        check(w.ok() && w.value().stalled && w.value().exitCode == 6 && countOf(w.value().text, "STALL 11 minutes") == 1 &&
                  fs::exists(d / "stall.json"),
              "stall: exit 6, one STALL line, stall.json");
        auto w2 = watchOnce(d, t0 + 5 + 800, 600, w.value().offset, true);
        check(w2.ok() && w2.value().stalled && countOf(w2.value().text, "STALL") == 0 &&
                  countOf(readFile(d / "events.log"), "\tstall\t") == 1,
              "one stall is recorded and printed once");
        check(readFile(d / "cells" / "001" / "attempt-1" / "record.json") == before && !fs::exists(d / "cells" / "002" / "attempt-1"),
              "the watch changed no record and sent nothing");
        writeFile(d / "PAUSE", "x");
        writeFile(d / "STOP", "x");
        auto a = attention(d, t0 + 5 + 800, 600, kDead);
        std::set<std::string> kinds;
        for (const auto& i : a.value()["items"].asArray()) {
            kinds.insert(i["kind"].asString());
            check(!i["next"].asString().empty(), "every item has a next command: " + i["kind"].asString());
        }
        for (const char* k : {"cell", "consent", "usage", "release", "pause", "stop", "runner", "stall"})
            check(kinds.count(k) == 1, std::string("attention lists ") + k);
        check(!fs::exists(d / "consent.json") && !fs::exists(d / "release.json") && fs::exists(d / "PAUSE"),
              "the list decided nothing (no consent, no release, PAUSE kept)");
    }

    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_watch_check: OK\n");
    return failures == 0 ? 0 : 1;
}
