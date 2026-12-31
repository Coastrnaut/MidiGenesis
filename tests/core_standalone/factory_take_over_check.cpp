// MG-5386 Qt-free check: a new plan takes the surely unsent songs of an old run folder, and no song can be sent from both folders. Real
// runs over a planted route (no program is started, nothing is sent); every start is counted in one file. The program is ended before the
// note is stored in the old folder, between the note and the approval, and after the approval, and then both folders are started, in both
// orders.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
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

const std::string kProgram(64, 'e');
std::string self;
std::function<void(int song)> onSend;  // called while a song is being "sent"

std::int64_t nowIs() { return static_cast<std::int64_t>(std::time(nullptr)); }
void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) {
    auto j = Json::parse(readFile(p));
    return j.ok() ? j.value() : Json();
}
bool has(const std::string& text, const std::string& what) { return text.find(what) != std::string::npos; }

enum class Answer { Song, Broken };
struct PlantedRoute : Route {
    fs::path starts;
    std::string folder;
    Answer answer = Answer::Song;
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            const PlantedRoute r;
            explicit Sender(const PlantedRoute& route) : r(route) {}
            SendOutcome send(const StructuredRequest&, const fs::path& attemptDir) override {
                const int song = std::atoi(pathToUtf8(attemptDir.parent_path().filename()).c_str());
                std::ofstream(r.starts, std::ios::app) << r.folder << " " << song << "\n";
                if (onSend) onSend(song);
                SendOutcome o;
                if (r.answer == Answer::Broken) {
                    o.response.failure = makeFailure(FailureKind::Network, "cli.network", "planted");
                } else {
                    o.response.ok = true;
                    o.response.text = "SONG \"x\"\nEND OF SONG\n";
                    o.response.isMock = true;
                }
                o.reachedModel = true;
                return o;
            }
        };
        return std::make_unique<Sender>(*this);
    }
};

// One old folder with four songs: 1 sent, 2 uncertain, 3 and 4 unsent.
struct Place {
    fs::path root;
    fs::path old() const { return root / "old"; }
    fs::path fresh(const std::string& name = "new") const { return root / name; }
    fs::path store() const { return root / "consent-store.json"; }
    Arm arm() const {
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        return parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
    }
    static std::vector<Cell> songs() {
        std::vector<Cell> v;
        for (int i = 1; i <= 4; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 100 + i});
        return v;
    }
    RouteResolver resolver(Answer answer = Answer::Song) const {
        return [this, answer](const Arm&, const fs::path& run) -> Result<std::unique_ptr<Route>> {
            auto r = std::make_unique<PlantedRoute>();
            r->starts = root / "starts.txt";
            r->folder = pathToUtf8(run.filename());
            r->answer = answer;
            return std::unique_ptr<Route>(std::move(r));
        };
    }
    void fill(RunOptions& o) const {
        o.programSha256 = kProgram;
        o.consentStore = store();
        o.usage = [] { return std::optional<UsageReading>(UsageReading{1, 1, nowIs(), "reader"}); };
    }
    Result<RunResult> go(const fs::path& run, RunOptions o = {}, Answer answer = Answer::Song) const {
        o.runDir = run;
        o.jobs = 1;
        fill(o);
        return runFactory(arm(), songs(), "pool-sha", resolver(answer), o);
    }
    Status approve(const fs::path& run) const { return writeConsent(run, planSha256(readJson(run / "run.json")), nowIs(), kProgram, store()); }
    Result<UnsentPlan> unsent(const fs::path& run, const std::string& poolSha = "pool-sha") const { return planUnsentFrom(old(), run, poolSha, songs(), nowIs()); }
    // `factory plan --unsent-from old --run run`
    bool plan(const fs::path& run) const {
        const auto from = unsent(run);
        if (!from.ok()) return false;
        RunOptions o;
        o.dryRun = true;
        o.takenFrom = from.value().takenFrom;
        return go(run, o).ok();
    }
    std::vector<std::string> starts() const {
        std::vector<std::string> out;
        std::ifstream in(root / "starts.txt");
        for (std::string line; std::getline(in, line);) out.push_back(line);
        return out;
    }
    int startsOf(int song) const {
        int n = 0;
        for (const auto& line : starts()) n += line.substr(line.find(' ') + 1) == std::to_string(song);
        return n;
    }
    int startsIn(const std::string& folder) const {
        int n = 0;
        for (const auto& line : starts()) n += line.substr(0, line.find(' ')) == folder;
        return n;
    }
};

Place place(const fs::path& root) {
    const Place p{root};
    RunOptions dry, one;
    dry.dryRun = true;
    one.capCells = 1;
    check(p.go(p.old(), dry).ok() && p.approve(p.old()).ok(), "the old folder is planned and approved");
    (void)p.go(p.old(), one);
    (void)p.go(p.old(), one, Answer::Broken);
    const SongGroups g = songGroups(p.old(), nowIs());
    check(songRanges(g.sent) == "1" && songRanges(g.uncertain) == "2" && songRanges(g.unsent) == "3-4" && p.starts().size() == 2,
          "the old folder: sent " + songRanges(g.sent) + ", uncertain " + songRanges(g.uncertain) + ", unsent " + songRanges(g.unsent));
    return p;
}
std::string codeOf(const Result<RunResult>& r) { return r.ok() ? r.value().code : r.error().code; }
std::string textOf(const Result<RunResult>& r) { return r.ok() ? r.value().message : r.error().message; }

void planTakesThem(const fs::path& root) {
    const Place p = place(root / "a");
    const fs::path neu = p.fresh();
    const auto from = p.unsent(neu);
    check(from.ok() && songRanges(from.value().uncertain) == "2" && !fs::exists(neu) && !fs::exists(p.old() / "runner.lock.claim"),
          "the uncertain song is named, and looking writes nothing");
    check(p.plan(neu), "the new plan");
    const Json pin = readJson(neu / "run.json");
    check(pin["cells"].size() == 2 && pin["cells"].asArray()[0]["number"].asInt() == 3 && pin["cells"].asArray()[1]["number"].asInt() == 4,
          "the plan holds songs 3 and 4 only: " + pin["cells"].dump());
    check(pin["taken_from"]["songs"].dump() == "[3,4]" && pin["taken_from"]["plan_sha256"].asString() == planSha256(readJson(p.old() / "run.json")),
          "the plan names the old one: " + pin["taken_from"].dump());
    for (const char* song : {"cells/003/request.txt", "cells/004/request.txt"})
        check(!readFile(neu / song).empty() && readFile(neu / song) == readFile(p.old() / song), std::string("the same text: ") + song);
    check(!readJson(p.old() / "run.json").contains("taken_from") && !fs::exists(p.old() / kTakenOverFile), "a plan closes nothing in the old folder");
    const std::string sha = planSha256(pin);
    RunOptions dry;
    dry.dryRun = true;
    const auto again = p.go(neu, dry);
    check(again.ok() && again.value().planSha256 == sha, "the same song list again keeps the plan: " + textOf(again));
    check(p.plan(neu) && planSha256(readJson(neu / "run.json")) == sha, "the same command again keeps the plan");
    const auto early = p.go(neu);
    check(!early.ok() && early.error().code == "consent.required" && p.starts().size() == 2, "nothing is sent before the new plan is approved: " + textOf(early));
    const Status yes = p.approve(neu);
    check(yes.ok(), "the approval" + (yes.ok() ? std::string() : ": " + yes.error().message));
    (void)p.go(neu);
    check(p.startsIn("new") == 2 && p.startsOf(3) == 1 && p.startsOf(4) == 1, "the new folder sends songs 3 and 4 once each");
    check(p.approve(neu).ok(), "a second approval goes through");
}

void planRefused(const fs::path& root) {
    const auto refused = [&](const Place& p, const std::string& what, const Result<UnsentPlan>& r, const std::string& text) {
        check(!r.ok() && r.error().code == "factory.unsent_from" && has(r.error().message, text), what + ": " + (r.ok() ? "taken" : r.error().code + " " + r.error().message));
        check(!fs::exists(p.fresh()) && !fs::exists(p.old() / kTakenOverFile) && !fs::exists(p.old() / "runner.lock.claim"), what + ": nothing is written");
    };
    const Place p = place(root / "a");
    refused(p, "another song list", p.unsent(p.fresh(), "other"), "was planned with another song list");
    refused(p, "the same folder", p.unsent(p.old()), "names the new run folder itself");
    refused(p, "no run folder", planUnsentFrom(p.root / "nothing", p.fresh(), "pool-sha", Place::songs(), nowIs()), "is not a factory run folder");
    auto other = Place::songs();
    other[2].brief += " in a minor key";
    refused(p, "another text", planUnsentFrom(p.old(), p.fresh(), "pool-sha", other, nowIs()), "song 3");
    const std::string t = std::to_string(nowIs());
    writeFile(p.old() / "runner.lock", R"({"pid":1,"start_time":"s","host":"another-host","owner":"1-1","epoch":9,"started_at":)" + t + R"(,"heartbeat_at":)" + t + "}");
    refused(p, "a folder in use", p.unsent(p.fresh()), "is in use now");
    writeFile(p.old() / "runner.lock", "{");
    refused(p, "a lock that can't be read", p.unsent(p.fresh()), "is in use now");
    const Place q = place(root / "b");
    (void)q.go(q.old());
    refused(q, "nothing unsent", q.unsent(q.fresh()), "is surely unsent");
}

void approvalRefused(const fs::path& root) {
    const auto refused = [](const Place& p, const fs::path& neu, const std::string& what, const std::string& text) {
        const std::size_t before = p.starts().size();
        const Status s = p.approve(neu);
        check(!s.ok() && s.error().code == "factory.unsent_from" && has(s.error().message, text), what + ": " + (s.ok() ? "approved" : s.error().code + " " + s.error().message));
        const auto r = p.go(neu);
        check(!fs::exists(neu / "consent.json") && codeOf(r) == "consent.required" && p.starts().size() == before, what + ": nothing is approved or sent");
    };
    {
        const Place p = place(root / "sent");
        check(p.plan(p.fresh()), "the plan");
        RunOptions one;
        one.capCells = 1;
        (void)p.go(p.old(), one);
        check(p.startsOf(3) == 1, "the old folder sends song 3 after the plan was made");
        refused(p, p.fresh(), "a song was sent meanwhile", "song 3 of ");
        (void)p.go(p.old());
        check(p.startsOf(4) == 1, "the old folder stays open after a refused approval");
    }
    {
        const Place p = place(root / "two");
        check(p.plan(p.fresh()) && p.plan(p.fresh("second")), "two plans want the same songs");
        check(p.approve(p.fresh()).ok(), "the first one is approved");
        refused(p, p.fresh("second"), "the second one", "are in the plan ");
        std::error_code ec;
        fs::rename(p.fresh(), p.fresh("moved"), ec);
        check(!ec && p.approve(p.fresh("moved")).ok(), "a folder that was approved once can be moved and approved again");
    }
    {
        const Place p = place(root / "write");
        check(p.plan(p.fresh()), "the plan");
        platform::setSaveFaultForTest(platform::SaveStep::Replace, kTakenOverFile);
        refused(p, p.fresh(), "the note can't be written", "could not be written");
        platform::setSaveFaultForTest(platform::SaveStep::None);
        writeFile(p.old() / "runner.lock", "{");
        refused(p, p.fresh(), "the old folder is in use", "is in use now");
        std::error_code ec;
        fs::remove(p.old() / "runner.lock", ec);
        fs::rename(p.old(), p.root / "away", ec);
        refused(p, p.fresh(), "the old folder is gone", "isn't the run folder");
    }
}

// The old folder after the approval: run, rerun, and a note that comes while it runs.
void oldFolderIsClosed(const fs::path& root) {
    const Place p = place(root / "a");
    check(p.plan(p.fresh()) && p.approve(p.fresh()).ok(), "the new plan is approved");
    const auto closed = [&](const std::string& what, const RunOptions& o) {
        const auto r = p.go(p.old(), o);
        check(codeOf(r) == "factory.songs_taken_over" && has(textOf(r), pathToUtf8(p.fresh().filename())) && has(textOf(r), "nothing was sent") && p.starts().size() == 2,
              what + ": " + codeOf(r) + " " + textOf(r));
    };
    closed("run", {});
    RunOptions rerun, only;
    rerun.rerunCell = 3;
    only.onlyCell = 4;
    closed("rerun of a taken song", rerun);
    closed("one position of an interleave", only);
    const SongGroups g = songGroups(p.old(), nowIs());
    check(g.unsent.empty() && songRanges(g.taken) == "3-4" && songRanges(g.uncertain) == "2", "taken songs aren't listed as unsent");
    rerun.rerunCell = 1;
    (void)p.go(p.old(), rerun);
    check(p.startsOf(1) == 2, "NOT: a rerun of the sent song 1 goes on as before");

    const Place q = place(root / "during");
    check(q.plan(q.fresh()), "the plan");
    onSend = [&](int song) {
        if (song == 3) writeFile(q.old() / kTakenOverFile, R"({"schema":"mg.factory.taken_over/1","plans":[{"run":"X","run_id":"r","plan_sha256":"p","songs":[4],"at":1}]})");
    };
    const auto during = q.go(q.old());
    onSend = nullptr;
    check(q.startsOf(3) == 1 && q.startsOf(4) == 0 && codeOf(during) == "factory.songs_taken_over", "a note that comes during the run holds song 4: " + codeOf(during) + " " + textOf(during));

    const Place u = place(root / "unreadable");
    writeFile(u.old() / kTakenOverFile, "{");
    const auto r = u.go(u.old());
    check(codeOf(r) == "factory.taken_over_unreadable" && u.starts().size() == 2, "with a damaged note nothing is sent: " + codeOf(r) + " " + textOf(r));
}

void interleaved(const fs::path& root) {
    const Place p{root};
    fs::create_directories(root);
    const auto plan = parseInterleave(Json(JsonObject{{"schema", Json(kInterleaveSchema)}, {"order_seed", Json(5)},
                                                      {"runs", Json(JsonArray{Json(JsonObject{{"name", Json("A")}, {"arm", Json("a.json")}, {"pool", Json("a.pool")}, {"run", Json("old")}}),
                                                                              Json(JsonObject{{"name", Json("B")}, {"arm", Json("a.json")}, {"pool", Json("b.pool")}, {"run", Json("other")}})})}}),
                                      root, "sha");
    if (!plan.ok()) return check(false, "the interleave: " + plan.error().message);
    const RunLoader load = [&](const InterleaveRun&) -> Result<LoadedRun> {
        LoadedRun l;
        l.arm = p.arm();
        l.cells = Place::songs();
        l.poolSha256 = "pool-sha";
        return l;
    };
    const auto go = [&](bool dry, std::optional<int> cap) {
        InterleaveOptions o;
        o.outDir = root / "il";
        o.dryRun = dry;
        o.capCells = cap;
        p.fill(o.base);
        return runInterleave(plan.value(), load, p.resolver(), o);
    };
    const auto first = go(true, std::nullopt);
    check(first.ok() && p.approve(root / "old").ok() && p.approve(root / "other").ok(), "the interleave is planned and approved" + (first.ok() ? std::string() : ": " + first.error().message));
    (void)go(false, 3);
    const std::size_t before = p.starts().size();
    check(before == 3 && p.plan(p.fresh()) && p.approve(p.fresh()).ok(), "the unsent songs of one run are taken");
    const auto after = go(false, std::nullopt);
    check(!after.ok() && after.error().code == "factory.songs_taken_over" && p.starts().size() == before,
          "the interleave sends no song of any run: " + (after.ok() ? after.value().message : after.error().code + " " + after.error().message));
}

int endedProgram(const fs::path& root, const std::string& point) {
    const auto end = [] { std::_Exit(7); };
    if (point != "after") platform::setBeforeSaveForTest(point == "before" ? kTakenOverFile : "consent.json", end);
    const Place p{root};
    (void)p.approve(p.fresh());
    end();
    return 0;
}

void stops(const fs::path& root) {
    for (const std::string point : {"before", "between", "after"})
        for (const bool oldFirst : {true, false}) {
            const std::string what = "ended " + point + (oldFirst ? ", old first" : ", new first");
            const Place p = place(root / (point + (oldFirst ? "-old" : "-new")));
            check(p.plan(p.fresh()), what + ": the plan");
            const auto ended = platform::runBounded(self, {"factory_take_over_check", "end", pathToUtf8(p.root), point});
            check(ended.exitCode && *ended.exitCode == 7, what + ": the program ended there: " + ended.out + ended.err + ended.message);
            check(fs::exists(p.old() / kTakenOverFile) == (point != "before") && fs::exists(p.fresh() / "consent.json") == (point == "after"), what + ": the note comes before the approval");
            std::error_code ec;
            if (point == "before") {
                const auto busy = p.go(p.old());
                check(!busy.ok() && p.starts().size() == 2, what + ": the old folder waits until the claim is old");
                fs::last_write_time(p.old() / "runner.lock.claim", fs::file_time_type::clock::now() - std::chrono::hours(1), ec);
                check(!ec, what + ": the claim that was left behind grows old");
            }
            (void)p.go(oldFirst ? p.old() : p.fresh());
            (void)p.go(oldFirst ? p.fresh() : p.old());
            const int wantOld = point == "before" ? 4 : 2, wantNew = point == "after" ? 2 : 0;
            check(p.startsIn("old") == wantOld && p.startsIn("new") == wantNew,
                  what + ": the old folder started " + std::to_string(p.startsIn("old")) + " songs, the new one " + std::to_string(p.startsIn("new")));
            const Status again = p.approve(p.fresh());
            check(again.ok() == (point != "before"), what + ": the approval after that" + (again.ok() ? std::string() : ": " + again.error().message));
            (void)p.go(oldFirst ? p.old() : p.fresh());
            (void)p.go(oldFirst ? p.fresh() : p.old());
            check(p.startsOf(3) == 1 && p.startsOf(4) == 1, what + ": songs 3 and 4 were started once each in all, not " + std::to_string(p.startsOf(3)) + " and " + std::to_string(p.startsOf(4)));
        }
}

}  // namespace

MG_TEST_MAIN_ARGS(factory_take_over_check, int argc, char** argv) {
    self = argv[0];
    if (argc > 3 && std::string(argv[1]) == "end") return endedProgram(pathFromUtf8(argv[2]), argv[3]);
    const std::string mode = argc > 1 ? argv[1] : "";
    const fs::path root = fs::temp_directory_path() / ("mg_take_over_" + mode + "_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    if (mode == "plan") planTakesThem(root), planRefused(root / "refused");
    else if (mode == "approval") approvalRefused(root);
    else if (mode == "old_folder") oldFolderIsClosed(root), interleaved(root / "interleave");
    else if (mode == "stops") stops(root);
    else check(false, "mode is plan, approval, old_folder or stops");
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_take_over_check: OK %s\n", mode.c_str());
    return failures == 0 ? 0 : 1;
}
