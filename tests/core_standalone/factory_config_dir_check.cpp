// MG-3911 Qt-free check of the Claude Code config folder (CLAUDE_CONFIG_DIR): recorded at consent, compared before a run
// starts, before every send and after a usage wait. A planted route counts the sends; no program is started, no model is
// called, no connection is opened. The variable is set for this test program only. Spec: specs/3911-mg-3911-cli-config-dir.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/claude_cli.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace {

// MG-4369: a run and its consent name the same program sum; an empty or "unknown" sum never matches (consent.stale binary).
const std::string kTestProgramSha256(64, 'e');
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

std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
void setDir(const std::string& dir) {
    if (dir.empty()) (void)platform::unsetEnv("CLAUDE_CONFIG_DIR");
    else (void)platform::setEnv("CLAUDE_CONFIG_DIR", dir);
}

struct Rig {
    fs::path run;
    Arm arm;
    std::vector<Cell> cells;
    std::atomic<std::int64_t> clock{1800000000};
    int sends = 0, resolved = 0;
    std::function<void()> afterSend;
    std::function<SendOutcome()> answer;  // unset: a short song
    std::string planSha;

    explicit Rig(const fs::path& folder, int songs = 1) : run(folder) {
        arm = parseArm(Json::parse(R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,)J"
                                   R"J("pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J").value(), folder.parent_path()).value();
        for (int i = 1; i <= songs; ++i) cells.push_back(Cell{i, "Song " + std::to_string(i), "a funk song", i});
        RunOptions plan;
        plan.dryRun = true;
        planSha = go(plan).value().planSha256;
    }
    Status approve() { return writeConsent(run, planSha, clock, kTestProgramSha256); }
    Result<RunResult> go(RunOptions o = {});
    Json consent() const { return Json::parse(readFile(run / "consent.json")).value(); }
    Json record(int cell) const {
        return Json::parse(readFile(run / "cells" / ("00" + std::to_string(cell)) / "attempt-1" / "record.json")).value();
    }
};

class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Rig& r) : r_(r) {}
    std::string name() const override { return "cli"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return true; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        struct Sender : RouteSender {
            Rig& r;
            explicit Sender(Rig& rig) : r(rig) {}
            SendOutcome send(const StructuredRequest&, const fs::path&) override {
                ++r.sends;
                if (r.afterSend) r.afterSend();
                if (r.answer) return r.answer();
                SendOutcome o;
                o.response.ok = true;
                o.response.text = "x";
                return o;
            }
        };
        return std::make_unique<Sender>(r_);
    }

private:
    Rig& r_;
};

Result<RunResult> Rig::go(RunOptions o) {
    o.runDir = run;
    if (o.programSha256.empty() || o.programSha256 == "unknown") o.programSha256 = kTestProgramSha256;  // MG-4369 (the default is "unknown")
    o.jobs = 1;
    o.clock = [this] { return clock += 5; };
    if (!o.usage) o.usage = [this]() -> std::optional<UsageReading> { return UsageReading{10, 10, clock, "reader"}; };
    return runFactory(arm, cells, "pool-sha",
                      [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
                          ++resolved;
                          return std::unique_ptr<Route>(new PlantedRoute(*this));
                      }, o);
}

bool refused(const Result<RunResult>& r, const std::string& code) {
    if (!r.ok() && r.error().code == code) return true;
    std::printf("  got %s\n", r.ok() ? (r.value().state + " " + r.value().code).c_str() : r.error().code.c_str());
    return false;
}

void environmentList() {
    const std::map<std::string, std::string> parent = {{"PATH", "p"}, {"CLAUDE_CONFIG_DIR", "/logins/b"}, {"CLAUDE_CODE_OTHER", "1"},
                                                       {"ANTHROPIC_API_KEY", "planted"}, {"SOMETHING", "1"}};
    const auto env = buildCliEnvironment(parent, {}, 1000);
    check(env.count("CLAUDE_CONFIG_DIR") == 1 && env.at("CLAUDE_CONFIG_DIR") == "/logins/b", "the folder reaches the program unchanged");
    check(!env.count("CLAUDE_CODE_OTHER") && !env.count("ANTHROPIC_API_KEY") && !env.count("SOMETHING"), "other variables are still dropped");
    check(!buildCliEnvironment({{"CLAUDE_CONFIG_DIR", ""}}, {}, 1000).count("CLAUDE_CONFIG_DIR"), "an empty value is not passed");
    // MG-4369: Claude Code repeats nothing by itself; the number is passed on purpose in every child environment, and a value
    // of the person's own (parent) or of a caller (extra, planted 5) never replaces it. It is no isolation variable.
    using Vars = std::map<std::string, std::string>;
    const Vars none, own = {{"CLAUDE_CODE_MAX_RETRIES", "7"}}, extra = {{"CLAUDE_CODE_MAX_RETRIES", "5"}};
    const std::pair<Vars, Vars> cases[] = {{none, none}, {own, none}, {none, extra}, {own, extra}};
    for (const auto& [p, x] : cases) {
        const auto e = buildCliEnvironment(p, x, 0);
        check(e.count("CLAUDE_CODE_MAX_RETRIES") == 1 && e.at("CLAUDE_CODE_MAX_RETRIES") == "0", "CLAUDE_CODE_MAX_RETRIES=0 reaches the program");
    }
    check(cliIsolationVariables().size() == 4 && cliIsolationVariables().count("CLAUDE_CODE_MAX_RETRIES") == 0,
          "the isolation list keeps its four names");
}
}  // namespace

MG_TEST_MAIN(factory_config_dir_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_config_dir_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const std::string a = pathToUtf8(root / "login A"), b = pathToUtf8(root / "login B");
    environmentList();

    {  // not set: no new field anywhere
        setDir("");
        Rig r(root / "unset");
        check(r.approve().ok() && !r.consent().contains("claude_config_dir"), "not set: consent.json has no new field");
        auto res = r.go();
        check(res.ok() && res.value().state == "done" && r.sends == 1 && !r.record(1).contains("claude_config_dir"), "not set: the run is as before");
    }
    {  // set: recorded at consent and in the attempt; run.json does not change
        setDir("");
        Rig r(root / "set");
        const std::string plan = readFile(r.run / "run.json");
        setDir(a);
        check(r.approve().ok() && r.consent()["claude_config_dir"].asString() == a && consentConfigDir(r.run) == a, "set: the consent names the folder");
        auto res = r.go();
        check(res.ok() && res.value().state == "done" && r.record(1)["claude_config_dir"].asString() == a, "set: the attempt names the folder");
        check(readFile(r.run / "run.json") == plan, "the plan is the same for either login");
        check(!fs::exists(pathFromUtf8(a)), "the folder is never created");
    }
    {  // every difference is refused before the route is asked for; a new consent goes on
        struct Case { const char* name; std::string approved, now; };
        int n = 0;
        for (const Case& c : {Case{"another folder", a, b}, Case{"set, then not set", a, ""}, Case{"not set, then set", "", a}}) {
            setDir(c.approved);
            Rig r(root / ("differs" + std::to_string(++n)));
            check(r.approve().ok(), "consent");
            setDir(c.now);
            check(refused(r.go(), "factory.config_dir_changed") && r.sends == 0 && r.resolved == 0 && startedSends(r.run) == 0 &&
                      !fs::exists(r.run / "runner.lock"),
                  std::string(c.name) + ": refused, nothing started or sent");
            check(r.approve().ok(), "consent again");
            auto res = r.go();
            check(res.ok() && res.value().state == "done" && r.sends == 1 && r.record(1)["claude_config_dir"].asString() == c.now,
                  std::string(c.name) + ": a new consent goes on with the new folder");
        }
    }
    {  // a session limit of one login (MG-4047) does not hold the other one
        setDir(a);
        Rig r(root / "limit", 2);
        check(r.approve().ok(), "consent");
        r.answer = [] {
            CliLimit limit;
            limit.kind = "session";
            limit.source = "event";
            limit.resetsAt = 1800003600;
            SendOutcome o;
            o.response.failure = makeFailure(FailureKind::SpendLimit, "cli.session_limit", "planted");
            o.limit = cliLimitJson(limit);
            return o;
        };
        (void)r.go();
        r.answer = nullptr;
        auto same = r.go();
        check(same.ok() && same.value().code == "factory.session_limit" && r.sends == 1, "the same login waits for its reset");
        setDir(b);
        check(r.approve().ok(), "consent for the other login");
        auto other = r.go();
        check(other.ok() && r.sends == 2 && r.record(2)["claude_config_dir"].asString() == b && r.record(2)["state"].asString() == "replied",
              "the other login goes on with the cell that was never sent");
    }
    {  // the comparison: text only
        const Json consent(JsonObject{{"claude_config_dir", Json(a)}});
        check(configDirDiffers(consent, a + "/").empty() && configDirDiffers(consent, pathToUtf8(root / "x" / ".." / "." / "login A")).empty(),
              "a slash at the end and dot parts do not count");
        std::string upper = a;
        upper.back() = 'a';
        check(!configDirDiffers(consent, upper).empty(), "upper and lower case count");
        const std::string why = configDirDiffers(consent, "");
        check(why.find(a) != std::string::npos && why.find("no CLAUDE_CONFIG_DIR") != std::string::npos && why.find("factory consent") != std::string::npos,
              "the message names both sides and the way on");
    }
    {  // a relative path: neither approved nor run
        setDir("");
        Rig r(root / "relative");
        check(r.approve().ok(), "consent");
        const std::string before = readFile(r.run / "consent.json");
        setDir("logins/b");
        auto s = r.approve();
        check(!s.ok() && s.error().code == "factory.config_dir_invalid" && readFile(r.run / "consent.json") == before, "relative: no consent is written");
        check(refused(r.go(), "factory.config_dir_invalid") && r.sends == 0, "relative: the run is refused");
    }
    {  // approved anew for another login while the run goes on: the next send is held back
        setDir(a);
        Rig r(root / "midrun", 2);
        check(r.approve().ok(), "consent");
        r.afterSend = [&] {
            setDir(b);
            (void)r.approve();
            setDir(a);
        };
        auto res = r.go();
        check(res.ok() && res.value().state == "paused" && res.value().code == "factory.config_dir_changed" && res.value().exitCode == 4 && r.sends == 1,
              "changed during the run: paused before the second send");
    }
    {  // the same during a wait for a usage reset (MG-3910)
        setDir(a);
        Rig r(root / "wait", 1);
        check(r.approve().ok(), "consent");
        int call = 0;
        RunOptions o;
        o.waitForReset = true;
        o.resetTickMs = 1;
        o.usage = [&]() -> std::optional<UsageReading> {
            if (++call == 1) return UsageReading{10, 100, r.clock, "reader"};
            setDir(b);
            (void)r.approve();
            setDir(a);
            return UsageReading{1, 1, r.clock, "reader"};
        };
        auto res = r.go(o);
        check(res.ok() && res.value().state == "paused" && res.value().code == "factory.config_dir_changed" && r.sends == 0,
              "changed during the wait: stays paused, nothing sent");
    }
    {  // a mock arm has no login
        setDir("logins/b");
        const Arm mock = [&] {
            std::ofstream(root / "mock.json") << R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})";
            return parseArm(Json(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}}), root).value();
        }();
        check(checkConfigDir(root / "none", mock).ok(), "a mock arm is not checked");
    }
    setDir("");
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_config_dir_check: OK\n");
    return failures == 0 ? 0 : 1;
}
