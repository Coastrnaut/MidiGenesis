// MG-3793: core.studio_song_plan_prompt. `studio song create --plan-prompt N` picks the prompt version of the plan request a
// provider gets. The proof is the digest the planner records before the send: with 4 it equals the digest of an independently built
// version 4 request, whose system text holds every role range and engine minimum (plan.ranges v1) and the lint-clean model
// reference; without the flag, and with 2, it equals the default request. A bad value, the offline planner and a flow that has a
// plan are refused before anything is saved or sent. In-memory songs, scripted mock provider; Qt-free, offline.
// Usage: studio_song_plan_prompt_check <work dir>. Prints "studio_song_plan_prompt_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto ms = std::make_shared<std::int64_t>(1764892800000);
    auto state = std::make_shared<std::uint64_t>(0x3793);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Plan prompt", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_plan_prompt_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_stores.find(dir);
        if (k == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? buildFresh() : k->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    const Json& result() const { return env["result"]; }
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string errMessage() const { return env["error"]["message"].asString(); }
    std::string describe() const { return "exit " + std::to_string(code) + " " + errCode() + " " + errMessage(); }
};

RunOut run(std::vector<std::string> args) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string planText(const std::string& bpm, const std::string& meter) {
    return "MGL 1\nCOMPOSITION \"Conflict study\"\nKEY A_MINOR\nTEMPO " + bpm + "\nMETER " + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..G4 }\n";
}

std::string mockScript(const std::string& name, const std::string& mgl) {
    Json reply = Json::object();
    reply["mgl"] = mgl;
    Json r = Json::object();
    r["text"] = reply.dump();
    Json authored = Json::object();
    authored["format"] = "mg.authored_replies";
    authored["version"] = 1;
    authored["replies"] = Json::array();
    authored["replies"].push(r);
    Json d = Json::object();
    d["format"] = "mg.mock_script";
    d["version"] = 1;
    d["name"] = name;
    d["replies"] = authored;
    return writeFile(name + ".mock.json", d.dump());
}

Json briefJson() {
    Json b = Json::object();
    b["schema"] = "mg.composer.brief/1";
    b["prompt"] = "A calm piece for piano and bass in A minor.";
    b["tempo"] = 84;
    Json m = Json::object();
    m["numerator"] = 4;
    m["denominator"] = 4;
    b["meter"] = m;
    return b;
}

std::string briefFile() { return writeFile("brief-84-44.json", briefJson().dump()); }

void project(const std::string& name) {
    g_stores[name] = buildFresh();
    EXPECT(run({"consent", "record", "--project", name, "--scope", "mock", "--i-agree"}).code == 0, "consent " + name);
    EXPECT(run({"budget", "set", "--project", name, "--session", "studio", "--max-requests", "10"}).code == 0, "budget " + name);
}

std::vector<std::string> create(const std::string& name, const std::string& script, const std::string& until, std::vector<std::string> extra = {}) {
    std::vector<std::string> a = {"song", "create", "--project", name, "--brief", briefFile(), "--provider", "mock:" + script, "--until", until,
                                  "--seed", "20261212", "--clock", "2026-12-12T00:00:00Z"};
    for (auto& e : extra) a.push_back(e);
    return a;
}

std::size_t songBranches(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    std::size_t n = 0;
    if (!svc.ok()) return n;
    auto bs = svc->branches();
    if (bs.ok())
        for (const auto& b : bs.value()) n += b.name.rfind("song-", 0) == 0;
    return n;
}

// The digest of the only plan request recorded in the song ("" when there is none or more than one).
std::string sentDigest(const std::string& name) {
    auto tx = g_stores[name]->read();
    if (!tx.ok()) return {};
    auto events = tx.value()->events(1000);
    std::string digest;
    int n = 0;
    if (events.ok())
        for (const auto& e : events.value())
            if (e.kind == mg::orch::kLlmPlanRequestEvent) {
                ++n;
                digest = Json::parse(e.payload).value()["requestDigest"].asString();
            }
    return n == 1 ? digest : std::string();
}

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_plan_prompt_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: studio_song_plan_prompt_check WORK_DIR\n");
        return 2;
    }
    g_work = mg::pathFromUtf8(argv[1]);
    fs::create_directories(g_work);
    const std::string script = mockScript("plan", planText("84", "4/4"));

    const auto brief = mg::composer::parseBrief(briefJson().dump());
    EXPECT(brief.ok(), "brief");
    if (!brief.ok()) return 1;
    const auto expected = [&](int version) {
        mg::orch::PlanPromptOptions o;
        o.version = version;
        return mg::orch::llmPlanRequest(mg::composer::planDraftFromBrief(brief.value()), "mock-plan", mg::orch::planTokensForLayers(0), {}, o);
    };
    const auto four = expected(mg::orch::kPlanPromptVersionRanges);
    EXPECT(four.system.find(mg::orch::planRoleRangesText()) != std::string::npos, "the version 4 request holds the role ranges");
    EXPECT(!mg::orch::planEngineMinimums().empty(), "engine minimums");
    for (const auto& e : mg::orch::planEngineMinimums()) EXPECT(four.system.find("- " + e.engine + ": ") != std::string::npos, "engine minimum " + e.engine);
    EXPECT(four.system.find(mg::mgl::modelReferenceLintClean()) != std::string::npos, "the version 4 request holds the lint-clean reference");

    const auto sent = [&](const std::string& name, std::vector<std::string> extra) {
        project(name);
        extra.insert(extra.end(), {"--model", "mock-plan"});
        const auto r = run(create(name, script, "plan", extra));
        EXPECT(r.code == 0 && r.result()["plan"]["status"].asString() == "proposed" && r.result()["calls"].asInt() == 1, name + ": " + r.describe());
        return r;
    };
    const auto r4 = sent("four", {"--plan-prompt", "4"});
    EXPECT(r4.result()["plan_prompt"].asInt() == 4, "the result names the prompt version");
    EXPECT(sentDigest("four") == mg::orch::llmPlanRequestDigest(four), "the recorded request is the version 4 request");
    const auto def = sent("default", {});
    EXPECT(!def.result().contains("plan_prompt"), "no flag: the result is unchanged");
    const std::string kit = mg::orch::llmPlanRequestDigest(expected(mg::orch::kPlanPromptVersionKit));
    EXPECT(sentDigest("default") == kit, "no flag: the default request");
    sent("two", {"--plan-prompt", "2"});
    EXPECT(sentDigest("two") == kit && sentDigest("two") != sentDigest("four"), "version 2 is the default request");

    // MG-3829: version 5 is version 2 with VOICING described as heard.
    const auto r5 = sent("five", {"--plan-prompt", "5"});
    EXPECT(r5.result()["plan_prompt"].asInt() == 5 && sentDigest("five") == mg::orch::llmPlanRequestDigest(expected(mg::orch::kPlanPromptVersionKitVoicing)),
           "the recorded request is the version 5 request");
    EXPECT(sentDigest("five") != kit, "version 5 is another request than the default");

    // MG-3950: version 8 is version 5 with the directions that change the notes.
    const auto r8 = sent("eight", {"--plan-prompt", "8"});
    EXPECT(r8.result()["plan_prompt"].asInt() == 8 && sentDigest("eight") == mg::orch::llmPlanRequestDigest(expected(mg::orch::kPlanPromptVersionKitDirections)),
           "the recorded request is the version 8 request");
    EXPECT(sentDigest("eight") != sentDigest("five") && sentDigest("eight") != kit, "version 8 is another request than version 5 and the default");

    // Refusals: nothing saved, nothing sent.
    project("bad");
    for (const std::string v : {"0", "11", "-1", "four", "2.5"}) {
        const auto r = run(create("bad", script, "plan", {"--plan-prompt", v}));
        EXPECT(r.code == 2, "--plan-prompt " + v + ": " + r.describe());
    }
    const auto offline = run({"song", "create", "--project", "bad", "--brief", briefFile(), "--until", "plan", "--plan-prompt", "4"});
    EXPECT(offline.code == 2 && offline.errCode() == "studio.usage.plan_prompt", "offline planner: " + offline.describe());
    EXPECT(sentDigest("bad").empty() && songBranches("bad") == 0, "a refusal saves nothing");
    const auto late = run(create("four", script, "review", {"--resume", "--plan-prompt", "3"}));
    EXPECT(late.code == 2 && late.errCode() == "studio.usage.plan_prompt", "a flow with a plan: " + late.describe());

    if (g_failures) {
        std::printf("studio_song_plan_prompt_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_song_plan_prompt_check: OK\n");
    return 0;
}
