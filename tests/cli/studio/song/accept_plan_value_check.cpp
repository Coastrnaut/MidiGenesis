// MG-1279: core.studio_song_accept_plan_value. `studio song create --accept-plan-value FIELD` takes the plan's value for
// exactly the named conflict field (brief 84 BPM in 4/4, mock plan 140 BPM in 3/4), records each decision and its source
// in the adoption record, the flow record and `song status`, and refuses an unknown field (exit 2, named) before anything
// is saved or sent. Planted failures: an ignored flag (brief tempo kept), a flag that takes every field (plan metre
// taken), a decision kept in memory only (not read back after reopening), an unknown field silently ignored.
// In-memory songs, scripted mock provider only; Qt-free, offline.
// Usage: studio_song_accept_plan_value_check <work dir>. Prints "studio_song_accept_plan_value_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/llm_song_plan.h"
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

std::string slurp(const std::string& path) {
    std::ifstream in(mg::pathFromUtf8(path), std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::shared_ptr<MemoryWorkspaceStore> buildFresh() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto ms = std::make_shared<std::int64_t>(1764892800000);
    auto state = std::make_shared<std::uint64_t>(0x1279);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Accept plan value", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "studio_song_accept_plan_value_check";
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

std::string planText(const std::string& bpm, const std::string& meter, const std::string& key = "A_MINOR") {
    return "MGL 1\nCOMPOSITION \"Conflict study\"\nKEY " + key + "\nTEMPO " + bpm + "\nMETER " + meter +
           "\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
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

std::string briefFile(const std::string& key = "") {
    Json b = Json::object();
    if (!key.empty()) {  // only a brief of targets has a field for the key
        b["schema"] = "midigenesis.r6.brief_targets.v1";
        b["brief_id"] = "made-up-key";
        for (const auto& [field, value] : {std::pair<const char*, Json>{"tempo_bpm", Json(84)}, {"key", Json(key)}}) {
            Json stated = Json::object();
            stated["value"] = value;
            stated["stated_in_text"] = Json(true);
            b[field] = stated;
        }
        return writeFile("brief-key.json", b.dump());
    }
    b["schema"] = "mg.composer.brief/1";
    b["prompt"] = "A calm piece for piano and bass in A minor.";
    b["tempo"] = 84;
    Json m = Json::object();
    m["numerator"] = 4;
    m["denominator"] = 4;
    b["meter"] = m;
    return writeFile("brief-84-44.json", b.dump());
}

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

// field -> "decision/source" from a decisions array.
std::map<std::string, std::string> decided(const Json& a) {
    std::map<std::string, std::string> m;
    if (!a.isArray()) return m;
    for (const auto& d : a.asArray()) m[d["field"].asString()] = d["decision"].asString() + "/" + d["source"].asString();
    return m;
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

}  // namespace

MG_TEST_MAIN_ARGS(studio_song_accept_plan_value_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: studio_song_accept_plan_value_check WORK_DIR\n");
        return 2;
    }
    g_work = argv[1];
    fs::create_directories(g_work);
    const std::string script = mockScript("plan-140-34", planText("140", "3/4"));
    const std::map<std::string, std::string> tempoOnly = {{"tempo", "plan_accepted/accept_plan_value"}, {"meter", "brief_kept/default"}};

    // US1 + US2: --accept-plan-value tempo takes the plan's tempo and keeps the brief's metre; recorded durably.
    project("tempo");
    const std::string genOut = mg::pathToUtf8(g_work / "tempo-generation.mgl");
    auto t = run(create("tempo", script, "generate", {"--accept-plan-value", "tempo", "--plan-out", genOut, "--overwrite"}));
    EXPECT(t.code == 0, "tempo run: " + t.describe());
    EXPECT(decided(t.result()["plan"]["decisions"]) == tempoOnly, "result decisions: " + t.result()["plan"]["decisions"].dump());
    const std::string gen = slurp(genOut);
    EXPECT(gen.find("TEMPO 140") != std::string::npos, "generation plan uses the plan's tempo");
    EXPECT(gen.find("METER 4/4") != std::string::npos && gen.find("METER 3/4") == std::string::npos, "generation plan keeps the brief's metre");
    {  // reopened song: the adoption record and the flow record (through song status) hold the decisions
        auto svc = WorkspaceService::open(*g_stores["tempo"]);
        EXPECT(svc.ok(), "reopen");
        if (svc.ok()) {
            mg::orch::SongSessionPlanner planner(svc.value());
            auto v = planner.attempt(t.result()["plan"]["attempt"].asString());
            EXPECT(v.ok() && v.value() && v.value()->adoptedPlan, "attempt adopted");
            if (v.ok() && v.value()) {
                EXPECT(decided(mg::orch::planValueDecisionsJson(v.value()->planValueDecisions)) == tempoOnly, "adoption record decisions");
                for (const auto& d : v.value()->planValueDecisions)
                    if (d.field == "tempo") EXPECT(d.brief == "84" && d.plan == "140", "tempo values recorded");
            }
        }
        auto s = run({"song", "status", "--project", "tempo", "--brief", briefFile()});
        EXPECT(s.code == 0 && decided(s.result()["plan"]["decisions"]) == tempoOnly, "status decisions: " + s.describe());
    }

    // US1-2: without the flag both conflicts keep the brief's value.
    project("none");
    const std::string genNone = mg::pathToUtf8(g_work / "none-generation.mgl");
    auto n = run(create("none", script, "generate", {"--plan-out", genNone, "--overwrite"}));
    EXPECT(n.code == 0, "no flag: " + n.describe());
    EXPECT((decided(n.result()["plan"]["decisions"]) == std::map<std::string, std::string>{{"tempo", "brief_kept/default"}, {"meter", "brief_kept/default"}}),
           "no flag decisions");
    EXPECT(slurp(genNone).find("TEMPO 84") != std::string::npos, "no flag keeps the brief tempo");

    // MG-3546 A1-FR-004: two instruments of the plan on one MIDI channel are said in the result; the plan above has none.
    EXPECT(!n.result().contains("shared_channels"), "no sentence without a shared channel");
    std::string oneChannel = planText("84", "4/4");
    for (const auto& [role, with] : {std::pair<std::string, std::string>{"ROLE BASS;", "ROLE BASS; CHANNEL 1; PROGRAM 33;"},
                                     std::pair<std::string, std::string>{"ROLE PIANO }", "ROLE PIANO; CHANNEL 1; PROGRAM 4 }"}})
        oneChannel.replace(oneChannel.find(role), role.size(), with);
    project("channel");
    auto c = run(create("channel", mockScript("plan-one-channel", oneChannel), "generate"));
    EXPECT(c.code == 0, "one channel: " + c.describe());
    EXPECT(c.result()["shared_channels"].asString().find("2 tracks share a MIDI channel") == 0, "shared channel sentence: " + c.result()["shared_channels"].dump());

    // US1-3: both flags take both plan values.
    project("both");
    auto b = run(create("both", script, "review", {"--accept-plan-value", "tempo", "--accept-plan-value", "meter"}));
    EXPECT(b.code == 0 &&
               (decided(b.result()["plan"]["decisions"]) ==
                std::map<std::string, std::string>{{"tempo", "plan_accepted/accept_plan_value"}, {"meter", "plan_accepted/accept_plan_value"}}),
           "both flags: " + b.describe());

    // MG-1966 US3/AC1: a brief in D minor and a plan in C major. The song itself is in D minor, and in C major only when the
    // person takes the plan's key. The key is read from the stored song, not from the plan text.
    const std::string cMajor = mockScript("plan-c-major", planText("84", "4/4", "C_MAJOR"));
    for (const bool take : {false, true}) {
        const std::string name = take ? "key-taken" : "key-kept";
        project(name);
        std::vector<std::string> args = {"song", "create", "--project", name, "--brief", briefFile("D minor"), "--provider", "mock:" + cMajor, "--until", "generate",
                                         "--seed", "20261212", "--clock", "2026-12-12T00:00:00Z"};
        if (take) args.insert(args.end(), {"--accept-plan-value", "key"});
        const auto r = run(args);
        EXPECT(r.code == 0, name + ": " + r.describe());
        EXPECT(decided(r.result()["plan"]["decisions"])["key"] == (take ? "plan_accepted/accept_plan_value" : "brief_kept/default"),
               name + ": " + r.result()["plan"]["decisions"].dump());
        auto svc = WorkspaceService::open(*g_stores[name]);
        auto head = svc.ok() ? svc->snapshot(r.result()["draft"].asString()) : mg::Result<mg::ws::Snapshot>(mg::Error{"test", "not opened"});
        EXPECT(head.ok(), name + ": the song is stored");
        if (!head.ok()) continue;
        const auto& key = head->envelope.score.key;
        EXPECT(key.tonic == (take ? 0 : 2) && key.scale == (take ? "major" : "minor"), name + ": the song's key is " + std::to_string(key.tonic) + " " + key.scale);
    }

    // US1-4: a field without a conflict changes nothing and warns.
    project("agree");
    const std::string agree = mockScript("plan-84-34", planText("84", "3/4"));
    auto a = run(create("agree", agree, "review", {"--accept-plan-value", "tempo"}));
    EXPECT(a.code == 0 && (decided(a.result()["plan"]["decisions"]) == std::map<std::string, std::string>{{"meter", "brief_kept/default"}}),
           "agreeing tempo: " + a.describe());
    EXPECT(a.env.dump().find("no tempo conflict") != std::string::npos, "no-conflict warning");

    // US3: an unknown field (and the British spelling) exits 2, names it, saves nothing and sends nothing.
    for (const std::string bad : {"keys", "metre"}) {  // MG-1966: key is a field now
        project("bad-" + bad);
        auto r = run(create("bad-" + bad, script, "generate", {"--accept-plan-value", bad}));
        EXPECT(r.code == 2 && r.errCode() == "studio.usage.accept_plan_value", "unknown field: " + r.describe());
        EXPECT(r.errMessage().find("'" + bad + "'") != std::string::npos && r.errMessage().find("tempo, meter, key") != std::string::npos, "message names it");
        EXPECT(songBranches("bad-" + bad) == 0, "no draft branch for " + bad);
    }

    // US3-2: a flag on a flow whose plan was already adopted is refused and changes nothing.
    auto late = run(create("tempo", script, "generate", {"--resume", "--accept-plan-value", "meter"}));
    EXPECT(late.code == 2 && late.errCode() == "studio.usage.accept_plan_value", "late flag: " + late.describe());
    auto after = run({"song", "status", "--project", "tempo", "--brief", briefFile()});
    EXPECT(decided(after.result()["plan"]["decisions"]) == tempoOnly, "late flag changed nothing");

    // MG-3985 on this route: the plan was approved in the studio with the person's edits, and the command goes on with it.
    // The song is made from the approved plan, never from the model's plan with this command's values.
    {
        const std::string name = "approved-edited";
        project(name);
        EXPECT(run(create(name, script, "review")).code == 0, "approved-edited: the plan is reviewed");
        {
            auto svc = WorkspaceService::open(*g_stores[name]);
            EXPECT(svc.ok(), "approved-edited: the song opens");
            if (!svc.ok()) return 1;
            mg::orch::SongSessionPlanner planner(svc.value());
            mg::orch::SessionService sessions(svc->store());
            auto all = planner.history();
            EXPECT(all.ok() && all->size() == 1 && all->front().draft && all->front().draft->sections.size() == 2, "approved-edited: one plan with two sections");
            if (!all.ok() || all->size() != 1 || !all->front().draft || all->front().draft->sections.empty()) return 1;
            mg::orch::PlanDraft mine = *all->front().draft;
            mine.brief.tempoBpm = 97;
            mine.sections.front().bars = 12;
            mg::orch::DurableSessionConfig cfg;
            cfg.mode = SessionMode::Guided;
            auto branches = svc->branches();
            if (branches.ok())
                for (const auto& branch : branches.value())
                    if (branch.name.rfind("song-", 0) == 0) cfg.branch = branch.name;
            auto adopted = planner.adoptAndStart(all->front().attempt, mine, std::vector<std::string>{}, cfg, sessions, mg::orch::TaskActor::user(), false);
            EXPECT(adopted.ok(), "approved-edited: approved with the person's values");
        }
        auto refused = run(create(name, script, "generate", {"--resume", "--accept-plan-value", "tempo"}));
        EXPECT(refused.code == 2 && refused.errCode() == "studio.usage.accept_plan_value" && refused.errMessage().find("already approved") != std::string::npos,
               "approved-edited: a flag never changes an approved plan: " + refused.describe());
        const std::string genPlan = mg::pathToUtf8(g_work / "approved-generation.mgl");
        auto r = run(create(name, script, "generate", {"--resume", "--plan-out", genPlan, "--overwrite"}));
        EXPECT(r.code == 0, "approved-edited: " + r.describe());
        const std::string text = slurp(genPlan);
        EXPECT(text.find("TEMPO 97") != std::string::npos && text.find("SECTION A 12 BARS") != std::string::npos, "approved-edited: made from the approved plan: " + text);
        EXPECT(decided(r.result()["plan"]["decisions"])["tempo"] == "editor_value/plan_editor", "approved-edited: " + r.result()["plan"]["decisions"].dump());
        EXPECT(r.env.dump().find("already approved with other values") != std::string::npos, "approved-edited: it is said");
        EXPECT(r.env.dump().find("a choice of roles") == std::string::npos, "approved-edited: this approval names no roles");
        auto svc = WorkspaceService::open(*g_stores[name]);
        const std::string branch = r.result()["draft"].asString();
        auto head = svc.ok() ? svc->snapshot(branch) : mg::Result<mg::ws::Snapshot>(mg::Error{"test", "not opened"});
        EXPECT(head.ok() && !head->envelope.score.sections.empty() && head->envelope.score.sections.front().bars == 12, "approved-edited: the song has the 12 bars");
    }

    // MG-3985 FR-015: the approval names roles that the person chose in the studio. The command runs none of them and says so.
    {
        const std::string name = "approved-roles";
        project(name);
        EXPECT(run(create(name, script, "review")).code == 0, "approved-roles: the plan is reviewed");
        {
            auto svc = WorkspaceService::open(*g_stores[name]);
            EXPECT(svc.ok(), "approved-roles: the song opens");
            if (!svc.ok()) return 1;
            mg::orch::SongSessionPlanner planner(svc.value());
            mg::orch::SessionService sessions(svc->store());
            auto all = planner.history();
            EXPECT(all.ok() && all->size() == 1 && all->front().draft, "approved-roles: one plan");
            if (!all.ok() || all->size() != 1 || !all->front().draft) return 1;
            mg::orch::DurableSessionConfig cfg;
            cfg.mode = SessionMode::Guided;
            auto branches = svc->branches();
            if (branches.ok())
                for (const auto& branch : branches.value())
                    if (branch.name.rfind("song-", 0) == 0) cfg.branch = branch.name;
            const mg::orch::ApprovedRun chosen{{"bass_specialist", "reviewer", "coordinator"}, std::nullopt, std::nullopt};
            auto adopted = planner.adoptAndStart(all->front().attempt, *all->front().draft, std::vector<std::string>{}, cfg, sessions,
                                                 mg::orch::TaskActor::user(), false, chosen);
            EXPECT(adopted.ok(), "approved-roles: approved with the chosen roles");
        }
        auto r = run(create(name, script, "generate", {"--resume"}));
        EXPECT(r.code == 0, "approved-roles: " + r.describe());
        EXPECT(r.env["warnings"].dump().find("approved in the studio with a choice of roles; this command makes the song from the plan alone and runs no role") !=
                   std::string::npos,
               "approved-roles: the command says that it runs no role: " + r.env["warnings"].dump());
    }

    if (g_failures) {
        std::printf("studio_song_accept_plan_value_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("studio_song_accept_plan_value_check: OK\n");
    return 0;
}
