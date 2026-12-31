// MG-3909 Qt-free check (core.factory_model_alias): factory CLI arms that name a model alias. No program is started, no
// model is called and no connection is opened: the runs go through a planted in-process route, and the catalogue scan
// reads planted files only. Cases: the arm parser pins model_alias (fixed ids byte-identical); buildCliArgs accepts
// opus, sonnet and haiku only with the factory opt-in; the stream parser's family and one-model-per-cell rules; a run whose
// resolved model changes records a boundary, pauses with factory.model.resolved_changed, refuses every later start and
// resumes only after a new consent, with no resend; the change counts as accepted only when consent.json stands for it, and a
// model-resolved.json that can't be read or is gone stops every send until a new consent; and the package scan, its likely ids and its version sources.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <string>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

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

// MG-4369 FR-013: an empty or "unknown" program sum never matches the consent, so a guarded test run names one sum, in its
// options and in its consent (as the other core.factory_* checks do).
const std::string kTestProgramSha256(64, 'e');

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

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 3900 + i});
    return v;
}

Arm cliArm(const fs::path& dir, const std::string& model) {
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json(model)}, {"cli_version", Json("2.1.355")}});
    return parseArm(j, dir).value();
}

// A planted subscription route named cli: the model of each answer comes from `modelOf(cell)`. Never a program.
struct Planted {
    int sends = 0;
    int swapCell = 0;  // this cell is answered by a model outside the family; 0: none
    std::map<int, int> sendsPerCell;
    std::function<std::string(int)> modelOf;
    std::function<void(int)> beforeStart;  // MG-4562: as the check of the program; then the runner's last look is asked
    int refusedLate = 0;
    std::map<std::string, int> numberByText;
    std::mutex m;
};
// MG-4562: something that happened once; the other side waits for it (bounded, so a fault ends as a red test).
class Signal {
public:
    void set() {
        { std::lock_guard<std::mutex> g(m_); on_ = true; }
        cv_.notify_all();
    }
    bool wait() {
        std::unique_lock<std::mutex> lk(m_);
        return cv_.wait_for(lk, std::chrono::seconds(60), [&] { return on_; });
    }

private:
    std::mutex m_;
    std::condition_variable cv_;
    bool on_ = false;
};
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        const int cell = p_.numberByText.at(req.turns.front().text);
        if (p_.beforeStart) {
            p_.beforeStart(cell);
            if (const auto told = lastLook ? lastLook() : std::nullopt) {
                std::lock_guard<std::mutex> lock(p_.m);
                ++p_.refusedLate;
                SendOutcome no;
                no.response.failure = makeFailure(FailureKind::PolicyRefused, told->code, told->message);
                no.reachedModel = false;
                return no;
            }
        }
        {
            std::lock_guard<std::mutex> lock(p_.m);
            ++p_.sends;
            ++p_.sendsPerCell[cell];
        }
        SendOutcome o;
        o.response.ok = true;
        o.response.text = "SONG \"x\"\nEND OF SONG\n";
        o.response.isMock = true;
        o.response.model = p_.modelOf(cell);
        o.reachedModel = true;
        if (p_.swapCell == cell) {  // an answer that the plan does not allow, as the stream reader refuses it
            o.response.ok = false;
            o.response.failure = makeFailure(FailureKind::PolicyRefused, "cli.model_swap", "planted: a model outside the family");
        }
        return o;
    }

private:
    Planted& p_;
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Planted& p) : p_(p) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<PlantedSender>(p_); }

private:
    Planted& p_;
};

struct Runner {
    fs::path run;
    Planted planted;
    std::int64_t clock = 1800000000;
    std::function<void(RunOptions&)> adjust;  // MG-4562
    Result<RunResult> go(const Arm& arm, const std::vector<Cell>& cells, bool dry = false, std::optional<int> rerun = std::nullopt) {
        for (const auto& c : cells) planted.numberByText[cellRequestText(c).value()] = c.number;
        RunOptions o;
        o.runDir = run;
        o.jobs = 1;
        o.dryRun = dry;
        o.rerunCell = rerun;
        o.clock = [this] { return clock; };
        o.programSha256 = kTestProgramSha256;
        o.usage = [this] {
            UsageReading r;
            r.fiveHourPercent = 10;
            r.weeklyPercent = 20;
            r.readAt = clock;
            r.source = "reader";
            return std::optional<UsageReading>(r);
        };
        RouteResolver res = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(planted));
        };
        if (adjust) adjust(o);
        return runFactory(arm, cells, "pool-sha", res, o);
    }
};

// Three songs with the alias opus: song 1 answered by 5-5, song 2 by 5-6. The run is paused and the change waits; 2 sends.
std::string waitForPerson(Runner& r, const fs::path& run, const Arm& arm) {
    r.run = run;
    r.planted.modelOf = [](int cell) { return cell == 1 ? std::string("claude-opus-5-5") : std::string("claude-opus-5-6"); };
    auto planned = r.go(arm, pool(3), true);
    const std::string sha = planned.ok() ? planned.value().planSha256 : std::string();
    check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok(), "setup: first consent");
    auto first = r.go(arm, pool(3));
    check(first.ok() && first.value().code == kModelChangedCode && r.planted.sends == 2, "setup: the change waits after two sends");
    r.clock += 5;
    return sha;
}
bool stops(const Result<RunResult>& r, const char* code) { return r.ok() && r.value().code == code && r.value().state != "done"; }
bool names(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

std::string stream(const std::string& initModel, const std::vector<std::string>& assistantModels) {
    std::string s = R"({"type":"system","subtype":"init","session_id":"s","model":")" + initModel +
                    R"(","tools":[],"mcp_servers":[],"plugins":[],"apiKeySource":"none","claude_code_version":"0.0.0-fake"})" "\n";
    for (const auto& m : assistantModels)
        s += R"({"type":"assistant","message":{"model":")" + m + R"(","content":[{"type":"text","text":"x"}],"stop_reason":"end_turn"}})" "\n";
    s += R"({"type":"result","subtype":"success","is_error":false,"num_turns":1,"result":"x","stop_reason":"end_turn"})" "\n";
    return s;
}

}  // namespace

MG_TEST_MAIN(factory_model_alias_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_model_alias_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);

    // --- the arm: an alias is pinned as model_alias; a fixed id is unchanged
    {
        const Arm alias = cliArm(root, "opus");
        const Arm fixed = cliArm(root, "claude-opus-5-5");
        check(alias.modelAlias == "opus" && alias.json["model_alias"].asString() == "opus", "opus is an alias arm pinned with model_alias");
        check(fixed.modelAlias.empty() && !fixed.json.contains("model_alias"), "a fixed id gains no model_alias");
        Json raw(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("cli")}, {"model", Json("claude-opus-5-5")}, {"cli_version", Json("2.1.355")}});
        Json pinned = raw;
        pinned["wall_limit_s"] = Json(3600);
        check(fixed.label == sha256Hex(pinned.dump()), "a fixed-id label is the sha256 of the pinned arm as before (byte-identical)");
        check(alias.label != cliArm(root, "claude-opus-5-6").label, "the alias label differs from any fixed id's");
        check(cliArm(root, "sonnet").modelAlias == "sonnet" && cliArm(root, "haiku").modelAlias == "haiku", "sonnet and haiku are aliases");
        check(cliArm(root, "opus-latest").modelAlias.empty() && cliArm(root, "m").modelAlias.empty(), "other names are not aliases");
        Json mock(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("opus")}, {"mock", Json("mock.json")}});
        writeFile(root / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
        auto m = parseArm(mock, root);
        check(m.ok() && m.value().modelAlias.empty() && !m.value().json.contains("model_alias"), "a mock arm's model stays a label");
        Json spoof = raw;
        spoof["model_alias"] = Json("opus");
        check(!parseArm(spoof, root).ok(), "an arm file cannot carry model_alias itself");
    }

    // --- the command line: aliases only with the factory opt-in
    {
        CliInvocation inv;
        inv.model = "opus";
        auto refused = buildCliArgs(inv);
        check(refused.failure.code == "cli.model_invalid", "without the opt-in opus is refused (studio path unchanged)");
        inv.allowModelAlias = true;
        inv.support.helpNotAsked = true;  // MG-4116: a unit test of the command line says openly that it read no help
        auto passed = buildCliArgs(inv);
        bool hasModel = false;
        if (passed.args)
            for (std::size_t i = 0; i + 1 < passed.args->args.size(); ++i)
                hasModel = hasModel || (passed.args->args[i] == "--model" && passed.args->args[i + 1] == "opus");
        check(passed.failure.code.empty() && hasModel, "with the opt-in --model opus is passed unchanged");
        for (const char* bad : {"opus-latest", "gpt-4", "Opus", "", "opus --bare"}) {
            inv.model = bad;
            check(!buildCliArgs(inv).failure.code.empty(), std::string("still refused with the opt-in: ") + bad);
        }
        check(isCliModelAlias("haiku") && !isCliModelAlias("claude-haiku-4-5"), "isCliModelAlias names exactly the three aliases");
    }

    // --- the stream: family and one model per cell
    {
        CliExpectations e;
        e.modelAlias = "opus";
        auto good = parseCliStream(stream("claude-opus-5-6", {"claude-opus-5-6"}), e, true);
        check(good.response.ok && good.response.model == "claude-opus-5-6", "an opus-family answer is accepted and names the model");
        auto family = parseCliStream(stream("claude-sonnet-5-6", {"claude-sonnet-5-6"}), e, true);
        check(!family.response.ok && family.response.failure.code == "cli.model_swap", "an answer outside the family is cli.model_swap");
        auto two = parseCliStream(stream("claude-opus-5-6", {"claude-opus-5-6", "claude-opus-5-5"}), e, true);
        check(!two.response.ok && two.response.failure.code == "cli.model_swap", "two models in one cell is cli.model_swap");
        CliExpectations fixed;
        fixed.model = "claude-opus-5-5";
        auto f = parseCliStream(stream("claude-opus-5-6", {"claude-opus-5-6"}), fixed, true);
        check(f.response.failure.code == "cli.model_swap", "a fixed id still refuses another model");
    }

    // --- the run: a resolved-model change pauses, records a boundary, resumes only after consent, never resends
    {
        Runner r;
        r.run = root / "boundary";
        const Arm arm = cliArm(root, "opus");
        r.planted.modelOf = [](int cell) { return cell == 1 ? std::string("claude-opus-5-5") : std::string("claude-opus-5-6"); };
        auto planned = r.go(arm, pool(3), true);
        check(planned.ok() && readJson(r.run / "run.json")["arm"]["model_alias"].asString() == "opus", "the plan pins the alias");
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "consent for the alias plan");
        check(!readJson(r.run / "consent.json").contains("model_boundaries_accepted"), "a first consent has no boundary field");
        auto first = r.go(arm, pool(3));
        check(first.ok() && first.value().code == kModelChangedCode && first.value().exitCode == 4,
              "the change pauses the run (exit 4); got " + (first.ok() ? first.value().state + " " + first.value().code + " exit " +
                                                                std::to_string(first.value().exitCode) + ": " + first.value().message
                                                          : first.error().code + ": " + first.error().message));
        // The plan writes every cell's frozen request into cells/NNN before any send (MG-3654), so an unsent cell is one with no
        // attempt folder.
        check(r.planted.sends == 2 && r.planted.sendsPerCell[3] == 0 && !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "cell 3 was not sent after the change; sends " + std::to_string(r.planted.sends) + ", cell 3 attempt folder " +
                  (fs::exists(r.run / "cells" / "003" / "attempt-1") ? "exists" : "absent"));
        const Json rec1 = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        const Json rec2 = readJson(r.run / "cells" / "002" / "attempt-1" / "record.json");
        check(rec1["model_alias"].asString() == "opus" && rec1["model_resolved"].asString() == "claude-opus-5-5" && !rec1.contains("model_boundary"),
              "cell 1 records the alias and the answering model");
        check(rec2["state"].asString() == "replied" && rec2["model_boundary"]["from"].asString() == "claude-opus-5-5" &&
                  rec2["model_boundary"]["to"].asString() == "claude-opus-5-6",
              "cell 2 is kept as delivered and flagged with the boundary");
        const Json state = readJson(r.run / kModelResolvedFile);
        check(state["schema"].asString() == kModelResolvedSchema && state["model"].asString() == "claude-opus-5-5" &&
                  state["boundaries"].size() == 1 && state["boundaries"].asArray()[0]["accepted_at"].isNull() &&
                  state["boundaries"].asArray()[0]["cell"].asInt() == 2,
              "model-resolved.json holds one pending boundary at cell 2");
        check(pendingModelBoundaries(r.run).size() == 1, "pendingModelBoundaries names it");
        r.clock += 5;
        auto again = r.go(arm, pool(3));
        check(again.ok() && again.value().code == kModelChangedCode && r.planted.sends == 2, "a new run start with the boundary pending sends nothing");
        auto rerun = r.go(arm, pool(3), false, 1);
        check(rerun.ok() && rerun.value().code == kModelChangedCode && r.planted.sends == 2, "a rerun with the boundary pending sends nothing");
        check(writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "a new consent");
        const Json consent = readJson(r.run / "consent.json");
        check(consent["model_boundaries_accepted"].size() == 1 &&
                  consent["model_boundaries_accepted"].asArray()[0]["to"].asString() == "claude-opus-5-6",
              "the consent records the accepted boundary");
        check(pendingModelBoundaries(r.run).size() == 0 && readJson(r.run / kModelResolvedFile)["model"].asString() == "claude-opus-5-6",
              "the boundary is accepted and the run's model is the new one");
        r.clock += 5;
        auto resumed = r.go(arm, pool(3));
        check(resumed.ok() && resumed.value().state == "done" && r.planted.sends == 3, "after consent the run sends cell 3 only");
        check(r.planted.sendsPerCell[1] == 1 && r.planted.sendsPerCell[2] == 1 && r.planted.sendsPerCell[3] == 1, "no cell was resent");
        check(writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok() &&
                  !readJson(r.run / "consent.json").contains("model_boundaries_accepted"),
              "a consent with nothing pending writes no boundary field");
    }

    // --- MG-4562: two jobs; song 1 is answered by another model while the other job reads the usage before song 3 (it holds the start
    // lock). Usage reads: #1 and #2 before songs 1 and 2, #3 after song 2, #4 before song 3. Song 3 is never sent.
    {
        Runner r;
        r.run = root / "boundary-during-read";
        Arm arm = cliArm(root, "opus");
        arm.usagePointsPerSong = 0.1;  // MG-5323: planned, so that songs go side by side from the start
        Signal gateReads, stopKnown;
        std::atomic<bool> sawRead{false}, sawStop{false};
        std::atomic<int> reads{0};
        r.planted.modelOf = [&](int cell) {
            if (cell != 1) return std::string("claude-opus-5-5");
            sawRead = gateReads.wait();
            return std::string("claude-opus-5-6");
        };
        auto planned = r.go(arm, pool(4), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-4562: consent for the alias plan");
        r.adjust = [&](RunOptions& o) {
            o.jobs = 2;
            o.onStopComing = [&](const std::string& why) {
                if (why == "model") stopKnown.set();
            };
            o.usage = [&, usual = o.usage] {
                if (++reads == 4) {
                    gateReads.set();
                    sawStop = stopKnown.wait();
                }
                return usual();
            };
        };
        auto res = r.go(arm, pool(4));
        check(sawRead && sawStop, "MG-4562: the reading before song 3 was held until the other model was known");
        check(res.ok() && res.value().code == kModelChangedCode && r.planted.sends == 2 && !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "MG-4562: a model change during the reading: 2 sends, song 3 never booked (sends " + std::to_string(r.planted.sends) + ", " +
                  (res.ok() ? res.value().code : std::string("error")) + ")");
    }
    // The model changes while song 3 is booked and its program is being checked: song 3 never starts.
    {
        Runner r;
        r.run = root / "boundary-before-start";
        Arm arm = cliArm(root, "opus");
        arm.usagePointsPerSong = 0.1;  // MG-5323: planned, so that songs go side by side from the start
        Signal checking, stopKnown;
        std::atomic<bool> sawCheck{false}, sawStop{false};
        r.planted.modelOf = [&](int cell) {
            if (cell != 1) return std::string("claude-opus-5-5");
            sawCheck = checking.wait();
            return std::string("claude-opus-5-6");
        };
        r.planted.beforeStart = [&](int cell) {
            if (cell != 3) return;
            checking.set();
            sawStop = stopKnown.wait();
        };
        auto planned = r.go(arm, pool(4), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-4562: consent for the alias plan");
        r.adjust = [&](RunOptions& o) {
            o.jobs = 2;
            o.onStopComing = [&](const std::string& why) {
                if (why == "model") stopKnown.set();
            };
        };
        auto res = r.go(arm, pool(4));
        check(sawCheck && sawStop && res.ok() && res.value().code == kModelChangedCode && r.planted.sends == 2 && r.planted.refusedLate == 1 &&
                  !fs::exists(r.run / "cells" / "004" / "attempt-1"),
              "MG-4562: a model change during the check of the program: song 3 never starts (sends " + std::to_string(r.planted.sends) + ")");
    }
    // The model changes in the song that also ends at the five-hour limit's reading; the run may wait for the reset, but song 2 is
    // never sent under the other model.
    {
        Runner r;
        r.run = root / "boundary-and-wait";
        const Arm arm = cliArm(root, "opus");
        std::atomic<int> reads{0};
        r.planted.modelOf = [&](int cell) { return std::string(cell == 1 ? "claude-opus-5-5" : "claude-opus-5-6"); };
        auto planned = r.go(arm, pool(3), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "MG-4562: consent for the alias plan");
        r.adjust = [&](RunOptions& o) {
            o.waitForReset = true;
            o.resetTickMs = 1;
            o.clock = [&] { return r.clock += 5; };
            o.usage = [&, usual = o.usage] {  // reads 1 and 2 before and after song 1, 3 and 4 before and after song 2
                auto u = usual();
                if (++reads == 4) u->fiveHourPercent = 100;
                return u;
            };
        };
        auto res = r.go(arm, pool(3));
        check(res.ok() && res.value().code == kModelChangedCode && r.planted.sends == 2 && !fs::exists(r.run / "cells" / "003" / "attempt-1"),
              "MG-4562: another model and a reached limit in one song: song 3 is not sent, wait or not (sends " + std::to_string(r.planted.sends) + ", " +
                  (res.ok() ? res.value().code : std::string("error")) + ")");
    }

    // --- X-5: a consent that could not be stored accepts nothing
    {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        const std::string sha = waitForPerson(r, root / "unsaved_consent", arm);
        const std::string before = readFile(r.run / kModelResolvedFile);
        fs::rename(r.run / "consent.json", r.run / "consent.kept");
        writeFile(r.run / "consent.json" / "in-the-way", "x");  // a folder in its place: the consent can't be written
        check(!writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok(), "a consent that can't be stored is refused");
        check(readFile(r.run / kModelResolvedFile) == before, "the refused consent marked nothing accepted");
        fs::remove_all(r.run / "consent.json");
        fs::rename(r.run / "consent.kept", r.run / "consent.json");
        check(pendingModelBoundaries(r.run).size() == 1 && stops(r.go(arm, pool(3)), kModelChangedCode) && r.planted.sends == 2,
              "after a refused consent the change still waits and nothing is sent");

        // A folder in which an earlier version left the mark and no consent.
        Json marked = readJson(r.run / kModelResolvedFile);
        JsonArray bs = marked["boundaries"].asArray();
        bs[0]["accepted_at"] = Json(r.clock);
        marked["boundaries"] = Json(bs);
        marked["model"] = Json("claude-opus-5-6");
        writeFile(r.run / kModelResolvedFile, marked.dump(1));
        check(pendingModelBoundaries(r.run).size() == 1 && stops(r.go(arm, pool(3)), kModelChangedCode) && r.planted.sends == 2,
              "a mark later than the consent accepts nothing");
        r.clock += 5;
        check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok() && readJson(r.run / "consent.json")["model_boundaries_accepted"].size() == 1,
              "the new consent names the change");
        auto on = r.go(arm, pool(3));
        check(on.ok() && on.value().state == "done" && r.planted.sends == 3 && r.planted.sendsPerCell[3] == 1, "then song 3 is sent, once");
    }

    // --- X-5: the consent names the change, but the mark in model-resolved.json could not be written
    {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        const std::string sha = waitForPerson(r, root / "unsaved_mark", arm);
        const std::string before = readFile(r.run / kModelResolvedFile);
        check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok(), "mark: consent");
        writeFile(r.run / kModelResolvedFile, before);
        check(pendingModelBoundaries(r.run).size() == 0, "the consent alone settles the change");
        r.clock += 5;
        check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok() && readJson(r.run / "consent.json")["model_boundaries_accepted"].size() == 1,
              "the next consent still names the change");
        writeFile(r.run / kModelResolvedFile, before);
        auto on = r.go(arm, pool(3));
        check(on.ok() && on.value().state == "done" && r.planted.sends == 3, "the run goes on with song 3");
    }

    // --- MG-5006 owns cli.model_swap: such an answer sets no model and draws no boundary, and a change that waits goes on waiting
    {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        waitForPerson(r, root / "swap", arm);
        const std::string before = readFile(r.run / kModelResolvedFile);
        const Json swap(JsonObject{{"schema", Json(kAttemptSchema)}, {"cell", Json(3)}, {"attempt", Json(1)}, {"state", Json("failed")}, {"code", Json("cli.model_swap")},
                                   {"model_alias", Json("opus")}, {"model_resolved", Json("claude-sonnet-5-6")}, {"ended_at", Json(r.clock)}});
        writeFile(r.run / "cells" / "003" / "attempt-1" / "record.json", swap.dump(1));
        writeFile(r.run / "events.log", readFile(r.run / "events.log") + "2027-01-15T08:00:00Z\tstart\t3\t1\tsending\t\n");  // as the runner writes it (MG-4833)
        check(pendingModelBoundaries(r.run).size() == 1 && modelRecordProblem(r.run).empty(), "a refused model adds no boundary");
        check(stops(r.go(arm, pool(3), false, 1), kModelChangedCode), "the change still waits");
        check(r.planted.sends == 2 && readFile(r.run / kModelResolvedFile) == before, "nothing is sent and the record stays");

        Runner first;
        first.run = root / "swap_first";
        first.planted.swapCell = 1;
        first.planted.modelOf = [](int cell) { return cell == 1 ? std::string("claude-sonnet-5-6") : std::string("claude-opus-5-6"); };
        auto planned = first.go(arm, pool(1), true);
        check(planned.ok() && writeConsent(first.run, planned.value().planSha256, first.clock, kTestProgramSha256).ok(), "swap: consent");
        (void)first.go(arm, pool(1));
        check(first.planted.sends == 1 && !fs::exists(first.run / kModelResolvedFile) && modelRecordProblem(first.run).empty(),
              "a refused model is not counted as the first model");
    }

    // --- X-5: a change that stands only in the song's record still waits
    {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        waitForPerson(r, root / "only_in_record", arm);
        Json state = readJson(r.run / kModelResolvedFile);
        state["boundaries"] = Json(JsonArray{});
        writeFile(r.run / kModelResolvedFile, state.dump(1));
        check(pendingModelBoundaries(r.run).size() == 1 && stops(r.go(arm, pool(3)), kModelChangedCode) && r.planted.sends == 2,
              "a change missing in model-resolved.json is taken from the record");
    }

    // --- MG-1373: the runner ended before song 2's record, and the change stands only in the receipt of the stored answer: it still waits
    {
        Runner r;
        r.run = root / "only_in_receipt";
        const Arm arm = cliArm(root, "opus");
        r.planted.modelOf = [](int cell) { return cell == 1 ? std::string("claude-opus-5-5") : std::string("claude-opus-5-6"); };
        auto planned = r.go(arm, pool(3), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "receipt: consent");
        r.adjust = [](RunOptions& o) { o.failWriteAt = 4; };  // songs 1 and 2 write two records each
        (void)r.go(arm, pool(3));
        check(r.planted.sends == 2 && readJson(r.run / "cells" / "002" / "attempt-1" / "record.json")["state"].asString() == "sending",
              "receipt: song 2's record still says sending");
        r.adjust = nullptr;
        Json state = readJson(r.run / kModelResolvedFile);
        state["boundaries"] = Json(JsonArray{});
        writeFile(r.run / kModelResolvedFile, state.dump(1));
        r.clock += 5;
        check(stops(r.go(arm, pool(3)), kModelChangedCode) && r.planted.sends == 2 && pendingModelBoundaries(r.run).size() == 1,
              "a change that stands only in the receipt still waits and nothing is sent");
    }

    // --- ruling 294: a model-resolved.json that can't be read, is damaged or is gone stops every send and is named
    for (const std::string& kind : std::vector<std::string>{"cut", "wrong", "folder", "gone"}) {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        const std::string sha = waitForPerson(r, root / ("record_" + kind), arm);
        const fs::path file = r.run / kModelResolvedFile;
        fs::remove(file);
        if (kind == "cut") writeFile(file, "{\"schema\":\"mg.fac");
        if (kind == "wrong") writeFile(file, "[]");
        if (kind == "folder") writeFile(file / "in-the-way", "x");
        auto stopped = r.go(arm, pool(3));
        check(stops(stopped, kModelRecordUnreadableCode) && names(stopped.value().message, kModelResolvedFile) && r.planted.sends == 2 &&
                  names(stopped.value().message, "a damaged file is kept under another name. If a folder has this name, move it away first"),
              kind + ": the run stops, names the file and sends nothing");
        auto rerun = r.go(arm, pool(3), false, 1);
        check(stops(rerun, kModelRecordUnreadableCode) && r.planted.sends == 2, kind + ": a rerun sends nothing either");
        check(kind == "cut" ? readFile(file) == "{\"schema\":\"mg.fac" : kind == "wrong" ? readFile(file) == "[]" : kind == "folder" ? fs::is_directory(file) : !fs::exists(file),
              kind + ": the run leaves the file as it is");
        if (kind == "folder") fs::remove_all(file);  // the person clears it away
        check(!modelRecordProblem(r.run).empty(), kind + ": the problem is reported before the consent");
        check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok(), kind + ": consent");
        const Json consent = readJson(r.run / "consent.json");
        check(consent["model_boundaries_accepted"].size() == 1 && names(consent["model_record_rebuilt"].asString(), kModelResolvedFile),
              kind + ": the consent names the change and the file made again");
        check(modelRecordProblem(r.run).empty() && readJson(file)["model"].asString() == "claude-opus-5-6", kind + ": the record is made again");
        check(names(readFile(guard::decisionsFile(file)), "rebuild_from_cells"), kind + ": the decision is on record");
        if (kind == "cut") check(readFile(r.run / (std::string(kModelResolvedFile) + ".unreadable-1")) == "{\"schema\":\"mg.fac", "the damaged file is kept");
        auto on = r.go(arm, pool(3));
        check(on.ok() && on.value().state == "done" && r.planted.sends == 3 && r.planted.sendsPerCell[3] == 1, kind + ": then song 3 is sent, once");
    }

    // --- outside reading W2: the consent is stored, and then the damaged file can't be kept or made again. The words say what stands.
    for (const std::string& kind : std::vector<std::string>{"decision", "folder"}) {
        Runner r;
        const Arm arm = cliArm(root, "opus");
        const std::string sha = waitForPerson(r, root / ("half_" + kind), arm);
        const fs::path file = r.run / kModelResolvedFile;
        fs::remove(file);
        if (kind == "decision") {
            writeFile(file, "[]");
            writeFile(guard::decisionsFile(file) / "in-the-way", "x");
        } else {
            writeFile(file / "in-the-way", "x");
        }
        const Status half = writeConsent(r.run, sha, r.clock, kTestProgramSha256);
        const std::string said = half.ok() ? std::string() : half.error().message;
#ifndef _WIN32
        if (kind == "folder" && half.ok()) continue;  // here a folder can be kept under another name as well
#endif
        check(!half.ok() && names(said, "your approval is stored") && names(said, kModelResolvedFile) && names(said, "approve again") &&
                  !names(said, "nothing was changed"),
              kind + ": the consent says that the approval is stored and what is missing: " + said);
        check(readJson(r.run / "consent.json")["model_boundaries_accepted"].size() == 1, kind + ": the approval is stored");
        check(stops(r.go(arm, pool(3)), kModelRecordUnreadableCode) && r.planted.sends == 2, kind + ": nothing is sent while the record can't be read");
        fs::remove_all(kind == "decision" ? guard::decisionsFile(file) : file);
        r.clock += 5;
        check(writeConsent(r.run, sha, r.clock, kTestProgramSha256).ok() && modelRecordProblem(r.run).empty(), kind + ": the next approval makes the record");
        auto on = r.go(arm, pool(3));
        check(on.ok() && on.value().state == "done" && r.planted.sends == 3, kind + ": then song 3 is sent, once");
    }

    // --- X-5: the record can't be written while songs are made: the run stops after the song under way
    {
        Runner r;
        r.run = root / "unsaved_record";
        const Arm arm = cliArm(root, "opus");
        r.planted.modelOf = [&](int cell) {
            if (cell == 1) writeFile(r.run / kModelResolvedFile / "in-the-way", "x");
            return std::string("claude-opus-5-5");
        };
        auto planned = r.go(arm, pool(3), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "unsaved record: consent");
        auto first = r.go(arm, pool(3));
        check(stops(first, kModelRecordUnsavedCode) && names(first.value().message, kModelResolvedFile) && r.planted.sends == 1,
              "an unwritten model record stops the run after one song and names the file");
        check(readJson(r.run / "cells" / "001" / "attempt-1" / "record.json")["state"].asString() == "replied", "the song that came back is kept");
        fs::remove_all(r.run / kModelResolvedFile);
        r.clock += 5;
        check(stops(r.go(arm, pool(3)), kModelRecordUnreadableCode) && r.planted.sends == 1, "a missing record is no first start once a song was answered");
    }

    // --- a fixed-id run writes no model state and no alias fields
    {
        Runner r;
        r.run = root / "fixed";
        const Arm arm = cliArm(root, "claude-opus-5-5");
        r.planted.modelOf = [](int) { return std::string("claude-opus-5-5"); };
        auto planned = r.go(arm, pool(2), true);
        check(planned.ok() && writeConsent(r.run, planned.value().planSha256, r.clock, kTestProgramSha256).ok(), "fixed: consent");
        auto res = r.go(arm, pool(2));
        const Json rec = readJson(r.run / "cells" / "001" / "attempt-1" / "record.json");
        check(res.ok() && res.value().state == "done" && !fs::exists(r.run / kModelResolvedFile) && !rec.contains("model_alias") &&
                  !rec.contains("model_resolved") && rec["model_served"].asString() == "claude-opus-5-5",
              "a fixed-id run has no model-resolved.json and no alias fields; model_served names the answering model");
    }

    // --- the package scan
    {
        std::vector<std::string> ids;
        collectModelIds("xx claude-opus-5-6 claude-opus-5-5 claude-opus-4-1-20250805 us.anthropic.claude-sonnet-5-6-v1 claude-haiku-4-5- "
                        "claude-opus- claude-fable-5-2 claude-opus-5-6[1m]",
                        ids);
        std::sort(ids.begin(), ids.end());
        ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
        check(std::find(ids.begin(), ids.end(), "claude-opus-5-6") != ids.end() && std::find(ids.begin(), ids.end(), "claude-haiku-4-5") != ids.end() &&
                  std::find(ids.begin(), ids.end(), "claude-opus-4-1-20250805") != ids.end() &&
                  std::find(ids.begin(), ids.end(), "claude-sonnet-5-6") != ids.end(),
              "ids are found, trailing hyphens trimmed");
        check(std::none_of(ids.begin(), ids.end(), [](const std::string& s) { return s.find("fable") != std::string::npos || s == "claude-opus"; }),
              "other families and bare prefixes are not ids");
        check(likelyModel({"claude-opus-4-8", "claude-opus-5", "claude-opus-5-5", "claude-opus-5-6", "claude-opus-4-1-20250805"}, "opus") ==
                  "claude-opus-5-6",
              "the likely id is the highest version, dated ids excluded");
        check(likelyModel({"claude-opus-4-1-20250805"}, "opus").empty() && likelyModel({}, "haiku").empty(), "no plain id: no likely id");

        // A planted native install: ~/.local/bin/claude.exe is a byte copy of ~/.local/share/claude/versions/2.1.355.
        const fs::path home = root / "home";
        std::string body(9u << 20, 'z');  // 9 MiB of filler: ids at the start, across the 8 MiB chunk edge and at the end
        body.replace(10, 15, "claude-opus-5-5");
        body.replace((8u << 20) - 13, 15, "claude-opus-5-6");  // the first chunk ends after "claude-opus-5"
        body += "claude-sonnet-5-6";
        writeFile(home / ".local" / "share" / "claude" / "versions" / "2.1.355", body);
        writeFile(home / ".local" / "share" / "claude" / "versions" / "2.1.353", body.substr(0, 1000));
        writeFile(home / ".local" / "bin" / "claude.exe", body);
        writeFile(home / ".claude" / "settings.json", "{\"never\":\"claude-opus-9-9\"}");
        const ModelCatalog c = scanCliPackage(home / ".local" / "bin" / "claude.exe");
        check(c.readable && c.version == "2.1.355" && c.versionSource == "versions_same_size", "the launcher's version comes from the same-size versions file");
        check(c.likelyOpus == "claude-opus-5-6" && c.likelySonnet == "claude-sonnet-5-6" && c.likelyHaiku.empty(), "likely ids per alias");
        check(c.ids.size() == 3 && std::find(c.ids.begin(), c.ids.end(), "claude-opus-5") == c.ids.end() &&
                  std::find(c.ids.begin(), c.ids.end(), "claude-opus-9-9") == c.ids.end(), "only the package's ids");
        check(c.filesRead.size() == 1 && c.filesRead.front() == home / ".local" / "bin" / "claude.exe", "only the package file was opened");
        const ModelCatalog direct = scanCliPackage(home / ".local" / "share" / "claude" / "versions" / "2.1.355");
        check(direct.version == "2.1.355" && direct.versionSource == "versions_folder", "a versions file names its version");
        const ModelCatalog capped = scanCliPackage(home / ".local" / "bin" / "claude.exe", 1000);
        check(capped.bytesRead == 1000 && capped.ids.size() == 1, "the scan stops at its byte cap");
        const Json j = c.json();
        check(j["schema"].asString() == kModelsSchema && j["sent"].asBool(true) == false && j["started"].asBool(true) == false &&
                  j["likely"]["opus"].asString() == "claude-opus-5-6",
              "the JSON report");
        check(c.text().find("alias opus: likely claude-opus-5-6") != std::string::npos &&
                  c.text().find("the CLI resolves the alias at send time") != std::string::npos,
              "the text report");

        // An npm install: claude.cmd beside node_modules/@anthropic-ai/claude-code/cli.js with its package.json.
        const fs::path npm = root / "npm";
        writeFile(npm / "claude.cmd", "@echo off\n");
        writeFile(npm / "node_modules" / "@anthropic-ai" / "claude-code" / "cli.js", "var m=\"claude-opus-5-6\",n=\"claude-haiku-5-5\";");
        writeFile(npm / "node_modules" / "@anthropic-ai" / "claude-code" / "package.json", R"({"name":"@anthropic-ai/claude-code","version":"2.1.355"})");
#ifdef _WIN32
        const std::string pathVar = mg::pathToUtf8(root / "empty") + ";" + mg::pathToUtf8(npm);
#else
        const std::string pathVar = mg::pathToUtf8(root / "empty") + ":" + mg::pathToUtf8(npm);
#endif
        const fs::path found = findCliPackage(pathVar);
        check(found.filename() == "cli.js", "an npm shim maps to its cli.js bundle");
        const ModelCatalog b = scanCliPackage(found);
        check(b.version == "2.1.355" && b.versionSource == "package_json" && b.likelyHaiku == "claude-haiku-5-5", "a bundle's version from package.json");

        const ModelCatalog none = scanCliPackage(root / "missing" / "claude.exe");
        check(!none.readable && none.ids.empty() && none.version == "unknown" &&
                  none.text().find("unreadable") != std::string::npos && none.text().find("resolves the alias at send time") != std::string::npos,
              "an unreadable package reports resolution at send time");
        check(scanCliPackage(fs::path()).text().find("package none") != std::string::npos && findCliPackage("").empty(), "no package found");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_model_alias_check: OK\n");
    return failures == 0 ? 0 : 1;
}
