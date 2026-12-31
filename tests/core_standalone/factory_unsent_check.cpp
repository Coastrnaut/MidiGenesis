// MG-5375 Qt-free check: which songs of a run folder are surely unsent, sent, or uncertain. All attempts of a song decide, a gap in the
// records makes a song uncertain, and a folder in use gives no list. Planted run folders, and for the count a real run over a planted
// route: no program is started, nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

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
using namespace mg::ai;
using namespace mg::ai::factory;

constexpr std::int64_t kNow = 1800000000;
const Liveness kDead{[](long long, const std::string&) { return false; }, "test-host"};
const Liveness kAlive{[](long long, const std::string&) { return true; }, "test-host"};

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}

struct Folder {
    fs::path dir;
    std::string log;

    void event(const std::string& kind, int cell = 0, int attempt = 0, const std::string& state = "", const std::string& code = "") {
        log += "2026-12-30T10:00:00Z\t" + kind + "\t" + std::to_string(cell) + "\t" + std::to_string(attempt) + "\t" + state + "\t" + code + "\n";
        writeFile(dir / "events.log", log);
    }
    fs::path attempt(int cell, int k) const { return attemptFolder(dir, cell, k); }
    void status(const std::string& state) const { writeFile(dir / "status.json", R"({"state":")" + state + "\"}"); }
    // state "sending" writes no end line
    void song(int cell, int k, const std::string& state, const std::string& more) {
        event("start", cell, k, "sending");
        writeFile(attempt(cell, k) / "record.json", R"({"schema":"mg.factory.attempt/1","cell":)" + std::to_string(cell) + R"(,"attempt":)" + std::to_string(k) +
                                                        R"(,"state":")" + state + "\"" + more + "}");
        if (state != "sending") event("end", cell, k, state);
    }
    void sent(int cell, int k) { song(cell, k, "replied", R"(,"cost_usd_eq":0.4,"budget":{"settled":true},"bench":{"reached_model":true})"); }
    void refused(int cell, int k) {
        song(cell, k, "refused", R"(,"code":"factory.argv_mismatch","sent":false,"cost_usd_eq":0,"budget":{"settled":true},"bench":{"reached_model":false})");
    }
};

// A planned folder of `songs` songs, as `factory plan` leaves it.
Folder planned(const fs::path& dir, int songs) {
    Folder f;
    f.dir = dir;
    std::string cells;
    for (int n = 1; n <= songs; ++n) cells += (n > 1 ? "," : "") + std::string(R"({"number":)") + std::to_string(n) + "}";
    writeFile(dir / "run.json", R"({"schema":"mg.factory.run/1","purpose":"dev","cells":[)" + cells + "]}");
    f.status("planned");
    return f;
}
// The same after a run whose songs `songs` writes; it ended as "paused".
Folder ran(const fs::path& dir, int songs, const std::function<void(Folder&)>& write) {
    Folder f = planned(dir, songs);
    writeFile(dir / "runner.epoch", R"({"epoch":1})");
    f.event("runner_start", 0, 0, "running", "epoch 1");
    write(f);
    f.event("pause", 0, 0, "paused", "factory.argv_mismatch");
    f.event("runner_end", 0, 0, "paused", "factory.argv_mismatch");
    f.status("paused");
    return f;
}
std::string groups(const fs::path& dir, const Liveness& live = kDead) {
    const SongGroups g = songGroups(dir, kNow, live);
    if (g.inUse) return "in use";
    return (g.taken.empty() ? "" : "taken " + songRanges(g.taken) + "; ") + "unsent " + songRanges(g.unsent) + "; uncertain " + songRanges(g.uncertain) + "; sent " + songRanges(g.sent);
}
void expect(const std::string& what, const std::string& got, const std::string& want) { check(got == want, what + ": \"" + got + "\", not \"" + want + "\""); }

void allAttempts(const fs::path& root) {
    expect("each song is in one group", groups(ran(root / "a", 7, [](Folder& f) {
               f.sent(1, 1);
               f.refused(2, 1);
               f.song(3, 1, "sending", "");
           }).dir), "unsent 2, 4-7; uncertain 3; sent 1");
    expect("attempt 1 was sent and attempt 2 refused: the song was sent", groups(ran(root / "b", 2, [](Folder& f) {
               f.sent(1, 1);
               f.refused(1, 2);
           }).dir), "unsent 2; uncertain ; sent 1");
    expect("attempt 1 failed at the model and attempt 2 was refused", groups(ran(root / "b2", 2, [](Folder& f) {
               f.song(1, 1, "failed", R"(,"cost_usd_eq":0,"bench":{"reached_model":true})");
               f.refused(1, 2);
           }).dir), "unsent 2; uncertain ; sent 1");
    expect("attempt 1 is uncertain and attempt 2 refused", groups(ran(root / "c", 2, [](Folder& f) {
               f.song(1, 1, "uncertain", "");
               f.refused(1, 2);
           }).dir), "unsent 2; uncertain 1; sent ");
    expect("both attempts were refused", groups(ran(root / "d", 2, [](Folder& f) {
               f.refused(1, 1);
               f.refused(1, 2);
           }).dir), "unsent 1-2; uncertain ; sent ");
    expect("a refusal of an older version counts by its code", groups(ran(root / "e", 1, [](Folder& f) {
               f.song(1, 1, "refused", R"(,"code":"factory.argv_mismatch","budget":{"settled":false})");
           }).dir), "unsent 1; uncertain ; sent ");
    expect("a refusal that doesn't say that nothing started", groups(ran(root / "e2", 1, [](Folder& f) {
               f.song(1, 1, "refused", R"(,"code":"cli.usage_limit")");
           }).dir), "unsent ; uncertain 1; sent ");
}

void damagedSongs(const fs::path& root) {
    const auto two = [&](const char* name, const std::function<void(Folder&)>& damage) {
        const Folder f = ran(root / name, 2, [&](Folder& x) {
            x.refused(1, 1);
            damage(x);
        });
        return groups(f.dir);
    };
    std::error_code ec;
    expect("no record", two("a", [&](Folder& f) { fs::remove(f.attempt(1, 1) / "record.json", ec); }), "unsent 2; uncertain 1; sent ");
    expect("a damaged record", two("b", [](Folder& f) { writeFile(f.attempt(1, 1) / "record.json", "{\"schema\":"); }), "unsent 2; uncertain 1; sent ");
    expect("the record of another attempt", two("c", [](Folder& f) {
               std::string r = readFile(f.attempt(1, 1) / "record.json");
               writeFile(f.attempt(1, 1) / "record.json", r.replace(r.find("\"attempt\":1"), 11, "\"attempt\":4"));
           }), "unsent 2; uncertain 1; sent ");
    expect("the first attempt is gone", two("d", [&](Folder& f) {
               f.refused(1, 2);
               fs::remove_all(f.attempt(1, 1), ec);
           }), "unsent 2; uncertain 1; sent ");
    expect("something that Claude Code wrote", two("e", [](Folder& f) { writeFile(f.attempt(1, 1) / "stream.jsonl", "{}\n"); }), "unsent 2; uncertain 1; sent ");
    expect("a folder that is no known attempt", two("f", [&](Folder& f) { fs::create_directories(f.attempt(1, 1).parent_path() / "attempt-1 old", ec); }),
           "unsent 2; uncertain 1; sent ");
}

void incompleteRun(const fs::path& root) {
    std::error_code ec;
    const auto damaged = [&](const char* name, const std::function<void(const Folder&)>& damage) {
        const Folder f = ran(root / name, 3, [](Folder& x) { x.sent(1, 1); });
        damage(f);
        return groups(f.dir);
    };
    const std::string none = "unsent ; uncertain 2-3; sent 1";
    expect("NOT: whole records", damaged("whole", [](const Folder&) {}), "unsent 2-3; uncertain ; sent 1");
    expect("no start log", damaged("a", [&](const Folder& f) { fs::remove(f.dir / "events.log", ec); }), none);
    expect("an empty start log", damaged("a2", [](const Folder& f) { writeFile(f.dir / "events.log", ""); }), none);
    expect("a start log that is a folder", damaged("b", [&](const Folder& f) {
               fs::remove(f.dir / "events.log", ec);
               fs::create_directories(f.dir / "events.log", ec);
           }), none);
    expect("the last line is cut off", damaged("c", [](const Folder& f) { writeFile(f.dir / "events.log", f.log.substr(0, f.log.size() - 1)); }), none);
    expect("the end of the last run is missing", damaged("d", [](const Folder& f) {
               writeFile(f.dir / "events.log", f.log.substr(0, f.log.rfind('\n', f.log.size() - 2) + 1));
           }), none);
    expect("only another runner's end is there", damaged("d2", [](const Folder& f) {
               std::string t = f.log.substr(0, f.log.rfind('\n', f.log.size() - 2) + 1);
               writeFile(f.dir / "events.log", t + "2026-12-30T10:00:00Z\trunner_end\t0\t0\tstopped\tfactory.runner_superseded\n");
           }), none);
    expect("an attempt has no line", damaged("e", [](const Folder& f) {
               std::string t = f.log;
               for (const char* kind : {"\tstart\t1", "\tend\t1"}) {
                   const auto at = t.rfind('\n', t.find(kind)) + 1;
                   t.erase(at, t.find('\n', at) + 1 - at);
               }
               writeFile(f.dir / "events.log", t);
           }), none);
    expect("no state of the run", damaged("f", [&](const Folder& f) { fs::remove(f.dir / "status.json", ec); }), none);
    expect("a damaged state of the run", damaged("g", [](const Folder& f) { writeFile(f.dir / "status.json", "{\"sta"); }), none);
    expect("a state that names nothing", damaged("h", [](const Folder& f) { writeFile(f.dir / "status.json", "{}"); }), none);
    expect("the run ended without a word", damaged("i", [](const Folder& f) { f.status("running"); }), none);

    expect("planned and never run", groups(planned(root / "n1", 3).dir), "unsent 1-3; uncertain ; sent ");
    const Folder lost = planned(root / "n2", 3);
    writeFile(lost.dir / "runner.epoch", R"({"epoch":1})");
    expect("planned, but a run was there", groups(lost.dir), "unsent ; uncertain 1-3; sent ");
    const Folder stateless = planned(root / "n3", 3);
    stateless.status("paused");
    expect("no start log, and the state is not \"planned\"", groups(stateless.dir), "unsent ; uncertain 1-3; sent ");
}

void inUse(const fs::path& root) {
    std::error_code ec;
    const auto held = [&](const char* name) {
        const Folder f = ran(root / name, 2, [](Folder& x) { x.sent(1, 1); });
        writeFile(f.dir / "runner.lock", R"({"pid":4711,"start_time":"s","host":"test-host","owner":"4711-1","epoch":2,"started_at":1800000000,"heartbeat_at":1800000000})");
        return f;
    };
    const Folder live = held("live");
    expect("a live runner", groups(live.dir, kAlive), "in use");
    expect("a dead runner's lock", groups(live.dir, kDead), "unsent 2; uncertain ; sent 1");
    const Folder damaged = held("damaged");
    writeFile(damaged.dir / "runner.lock", "{");
    expect("a lock that can't be read", groups(damaged.dir), "in use");
    const Folder claimed = ran(root / "claimed", 2, [](Folder& x) { x.sent(1, 1); });
    fs::create_directories(claimed.dir / "runner.lock.claim", ec);
    expect("another run is taking the lock", groups(claimed.dir), "in use");

    const Folder free = ran(root / "free", 2, [](Folder& x) { x.sent(1, 1); });
    (void)groups(free.dir);
    check(!fs::exists(free.dir / "runner.lock") && !fs::exists(free.dir / "runner.lock.claim") && readFile(free.dir / "runner.epoch") == R"({"epoch":1})" &&
              readFile(free.dir / "events.log") == free.log,
          "the look leaves nothing in the folder");

    // The run that makes its own list holds the lock and has no end line yet.
    const Folder own = ran(root / "own", 3, [](Folder& x) { x.sent(1, 1); });
    std::string owner;
    check(takeRunnerLock(own.dir, kNow, kDead, &owner).ok(), "the lock is taken");
    writeFile(own.dir / "events.log", own.log + "2026-12-30T10:00:00Z\trunner_start\t0\t0\trunning\tepoch 2\n");
    own.status("running");
    const SongGroups mine = songGroups(own.dir, kNow, kAlive, owner);
    check(!mine.inUse && songRanges(mine.unsent) == "2-3", "the run's own list");
    check(songGroups(own.dir, kNow, kAlive, "another").inUse, "a run that lost its lock gives no list");
}

void texts() {
    expect("ranges", songRanges({2, 3, 4, 7, 9, 10}), "2-4, 7, 9-10");
    const std::string no = "Approving this plan again does not help, because it keeps the old command line. ";
    const std::string only = " Only this run folder was looked at; songs that were sent from another one can't be seen here.";
    SongGroups g;
    g.unsent = {2, 3};
    const std::string plan = "Plan the unsent songs (2-3) in a new run folder with `factory plan --unsent-from` and approve that plan. From then on this folder "
                             "doesn't send them any more." + only + " If there are such songs, don't approve the new plan and don't run this folder again, because both would send them again.";
    expect("unsent songs", wayOnText(g, false), no + plan);
    g.uncertain = {1};
    check(wayOnText(g, false).find(plan + " Not known whether these were sent: 1. Look at your account before you make them again.") != std::string::npos, "uncertain songs are named apart");
    g.unsent.clear();
    expect("no unsent song", wayOnText(g, false), no + "No song of this plan is surely unsent." + only + " Not known whether these were sent: 1. Look at your account before you make them again.");
    g.taken = {2, 3};
    g.takenText = "songs 2-3 are in the plan X now";
    check(wayOnText(g, false).find(only + " Songs 2-3 are in the plan X now. Not known") != std::string::npos, "taken songs are named with their plan");
    g.inUse = true;
    expect("a folder in use", wayOnText(g, false), no + "This run folder is in use now, so its unsent songs can't be listed. Give the command again when that run has ended.");
    g = SongGroups();
    g.unsent = {4};
    const std::string study = wayOnText(g, true), last = " A new plan of a study needs its own protocol record.";
    check(study.size() > last.size() && study.compare(study.size() - last.size(), last.size(), last) == 0, "a study");
}

// MG-5386: the note about songs that another plan has now.
void takenSongs(const fs::path& root) {
    const auto with = [&](const char* name, const std::string& note) {
        const Folder f = ran(root / name, 4, [](Folder& x) { x.sent(1, 1); });
        writeFile(f.dir / kTakenOverFile, note);
        return f.dir;
    };
    const std::string head = R"({"schema":"mg.factory.taken_over/1","plans":[)";
    const fs::path two = with("two", head + R"({"run":"X","run_id":"r","plan_sha256":"p","songs":[2,3],"at":1}]})");
    expect("songs 2 and 3 are taken", groups(two), "taken 2-3; unsent 4; uncertain ; sent 1");
    expect("the plan is named", songGroups(two, kNow, kDead).takenText, "songs 2-3 are in the plan X now");
    const auto refused = checkTakenOver(two, {3, 4});
    check(!refused.ok() && refused.error().code == "factory.songs_taken_over" &&
              refused.error().message == "song 3 is in the plan X now, so this folder doesn't send it any more; nothing was sent. The folder X isn't there any more. If you moved it, approve its plan again in its new place",
          "a start with song 3 is refused");
    check(checkTakenOver(two, {1, 4}).ok(), "NOT: songs that nobody took");
    int n = 0;
    for (const std::string& bad : {std::string("{\"schema\":"), std::string("{}"), std::string(), head + "{}]}", head + R"({"run":"X","songs":[]}]})", head + R"({"run":"X","songs":["2"]}]})",
                                   std::string(R"({"schema":"mg.factory.taken_over/2","plans":[]})")}) {
        const fs::path dir = with(("bad" + std::to_string(++n)).c_str(), bad);
        expect("a note that can't be read (" + bad + ")", groups(dir), "unsent ; uncertain 2-4; sent 1");
        const auto s = checkTakenOver(dir, {4});
        check(!s.ok() && s.error().code == "factory.taken_over_unreadable" && s.error().message == unreadableNoteText(dir, "; nothing was sent"), "with it nothing is sent (" + bad + ")");
        check(wayOnText(songGroups(dir, kNow, kDead), false).find("taken-over.json can't be read") != std::string::npos, "the text says why (" + bad + ")");
    }
    // `factory status` reads the note once and takes the text from here, also when the note is whole again by then.
    check(unreadableNoteText(two, "; nothing is sent from it").find("are in another plan; nothing is sent from it. Put back its copy, ") != std::string::npos, "the text needs no damaged note");
    std::error_code ec;
    const fs::path gone = with("gone", "");
    fs::rename(gone / kTakenOverFile, gone / kTakenOverCopy, ec);
    expect("only the copy of a note", groups(gone), "unsent ; uncertain 2-4; sent 1");
    const Folder asFolder = ran(root / "folder", 2, [](Folder& x) { x.sent(1, 1); });
    fs::create_directories(asFolder.dir / kTakenOverFile, ec);
    expect("a folder in the note's place", groups(asFolder.dir), "unsent ; uncertain 2; sent 1");
}

// The runner's own records: a route answers song 1 with this failure, then the person stops the run, so song 2 is never sent.
struct FailingRoute : Route {
    SendOutcome answer;
    std::shared_ptr<RunControl> control;
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            FailingRoute& r;
            explicit Sender(FailingRoute& route) : r(route) {}
            SendOutcome send(const StructuredRequest&, const fs::path&) override {
                r.control->stop = true;
                return r.answer;
            }
        };
        return std::make_unique<Sender>(*this);
    }
};

void startedAndFailed(const fs::path& root) {
    const std::string program(64, 'e');
    writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
    const Arm arm = parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
    const std::vector<Cell> cells{Cell{1, "Song 1", "a funk song", 1}, Cell{2, "Song 2", "another funk song", 2}};
    struct Case {
        const char* what;
        FailureKind kind;
        const char* code;
        std::optional<bool> reached;
        const char* want;
        double usdEq;
        int songsSent;
    };
    for (const Case& c : {
             Case{"started, then the turn limit", FailureKind::LimitExceeded, "cli.max_turns", true, "unsent 2; uncertain ; sent 1", 7, 1},
             Case{"started, then the connection broke", FailureKind::Network, "cli.network", true, "unsent 2; uncertain 1; sent ", 7, 1},
             Case{"the turn limit, and nobody says whether it started", FailureKind::LimitExceeded, "cli.max_turns", std::nullopt, "unsent 2; uncertain 1; sent ", 7, 1},
             Case{"refused, and nobody says whether it started", FailureKind::PolicyRefused, "cli.planted", std::nullopt, "unsent 2; uncertain 1; sent ", 7, 1},
             Case{"NOT: known that it never started", FailureKind::PolicyRefused, "factory.argv_mismatch", false, "unsent 1-2; uncertain ; sent ", 0, 0},
         }) {
        const fs::path run = root / (std::string(c.code) + (c.reached ? (*c.reached ? "-yes" : "-no") : "-unknown"));
        const auto control = std::make_shared<RunControl>();
        const auto go = [&](RunOptions o) {
            o.runDir = run;
            o.programSha256 = program;
            o.jobs = 1;
            o.control = control;
            o.usage = [] { return std::optional<UsageReading>(UsageReading{1, 1, static_cast<std::int64_t>(std::time(nullptr)), "reader"}); };
            return runFactory(arm, cells, "pool-sha",
                              [&](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
                                  auto r = std::make_unique<FailingRoute>();
                                  r->answer.response.failure = makeFailure(c.kind, c.code, "planted");
                                  r->answer.reachedModel = c.reached;
                                  r->control = control;
                                  return std::unique_ptr<Route>(std::move(r));
                              },
                              o);
        };
        RunOptions plan;
        plan.dryRun = true;
        plan.caps = usdCaps("50", "7").value();
        const auto planned = go(plan);
        if (!planned.ok() || !writeConsent(run, planned.value().planSha256, static_cast<std::int64_t>(std::time(nullptr)), program).ok()) {
            check(false, std::string(c.what) + ": the plan");
            continue;
        }
        const auto ended = go({});
        check(ended.ok() && ended.value().songsSent == c.songsSent, std::string(c.what) + ": counts as sent: " + (ended.ok() ? std::to_string(ended.value().songsSent) : ended.error().message));
        check(fs::exists(attemptFolder(run, 1, 1) / "record.json") && !fs::exists(attemptFolder(run, 2, 1)), std::string(c.what) + ": song 1 only was tried");
        expect(c.what, groups(run), c.want);
        check(c.reached || readFile(attemptFolder(run, 1, 1) / "record.json").find("nothing was sent") == std::string::npos, std::string(c.what) + ": the record doesn't say that nothing was sent");
        const double counted = spendSoFar(run, 7).usdEq;
        check(counted == c.usdEq, std::string(c.what) + ": counts " + std::to_string(counted));
    }
}

}  // namespace

MG_TEST_MAIN(factory_unsent_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_unsent_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    allAttempts(root / "attempts");
    damagedSongs(root / "songs");
    incompleteRun(root / "run");
    inUse(root / "lock");
    texts();
    takenSongs(root / "taken");
    startedAndFailed(root / "count");
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_unsent_check: OK\n");
    return failures == 0 ? 0 : 1;
}
