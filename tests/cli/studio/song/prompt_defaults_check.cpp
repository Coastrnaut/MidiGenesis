// MG-1965: ai.prompt_defaults_marked. The plan request sends tempo and metre plainly only when the person set them; a
// value nobody chose is sent as a marked, changeable default; a stated value is never replaced by the plan's; the request
// event records defaultsMarked; `studio song create` marks new flows only (new-songs-only rule: a flow record without
// plan_defaults keeps its old request). Planted fault: a request that states 120 BPM as if the person chose it (the
// registered rule without the marks) must be reported by the same check.
// Scripted mock provider only (isMock): nothing is sent over any network. Qt-free, offline.
// Usage: prompt_defaults_check <work dir>. Prints "prompt_defaults_check: OK".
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
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;
namespace orch = mg::orch;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

bool has(const std::string& t, const std::string& w) { return t.find(w) != std::string::npos; }

std::string userText(const mg::ai::StructuredRequest& r) {
    std::string all;
    for (const auto& t : r.turns) all += t.text + "\n";
    return all;
}

// The acceptance predicate: a value nobody chose is never stated as a plain line (as if the person chose it).
bool statesDefaultAsChosen(const std::string& text, const orch::PlanDraft& d) {
    const auto plain = [&](const std::string& line) {
        for (std::size_t at = text.find(line); at != std::string::npos; at = text.find(line, at + 1)) {
            const std::size_t end = at + line.size();
            if (end == text.size() || text[end] == '\n') return true;
        }
        return false;
    };
    return (d.defaults.tempo && plain("Tempo: " + std::to_string(d.brief.tempoBpm) + " BPM")) ||
           (d.defaults.metre && plain("Metre: " + std::to_string(d.brief.meterNumerator) + "/" + std::to_string(d.brief.meterDenominator)));
}

const std::string kTempoMarked = std::string("Tempo: 120 BPM") + orch::kPlanDefaultMark;
const std::string kMetreMarked = std::string("Metre: 4/4") + orch::kPlanDefaultMark;

// ---------------- in-process studio ----------------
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
    auto state = std::make_shared<std::uint64_t>(0x1965);
    IdGenerator ids([ms] { return *ms += 7; },
                    [state](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [ms] { return UtcTime{*ms += 11}; };
    auto svc = WorkspaceService::create(*store, "Prompt defaults", ids, clock);
    if (!svc.ok()) return {};
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "prompt_defaults_check";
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
    std::string describe() const { return "exit " + std::to_string(code) + " " + env["error"]["code"].asString() + " " + env["error"]["message"].asString(); }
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

std::string mockScript() {
    Json reply = Json::object();
    reply["mgl"] = std::string(
        "MGL 1\nCOMPOSITION \"Defaults study\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\n"
        "SECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
        "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n");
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
    d["name"] = "defaults";
    d["replies"] = authored;
    return writeFile("defaults.mock.json", d.dump());
}

std::string briefFile() {
    Json b = Json::object();
    b["schema"] = "mg.composer.brief/1";
    b["prompt"] = "A calm piece for piano and bass in A minor.";
    return writeFile("brief-unstated.json", b.dump());
}

void project(const std::string& name) {
    g_stores[name] = buildFresh();
    EXPECT(run({"consent", "record", "--project", name, "--scope", "mock", "--i-agree"}).code == 0, "consent " + name);
    EXPECT(run({"budget", "set", "--project", name, "--session", "studio", "--max-requests", "10"}).code == 0, "budget " + name);
}

std::vector<std::string> create(const std::string& name, const std::string& script, const std::string& until, bool resume = false) {
    std::vector<std::string> a = {"song", "create", "--project", name, "--brief", briefFile(), "--provider", "mock:" + script, "--until", until,
                                  "--seed", "20261222", "--clock", "2026-12-22T00:00:00Z"};
    if (resume) a.push_back("--resume");
    return a;
}

std::string songBranch(WorkspaceService& svc) {
    auto bs = svc.branches();
    if (bs.ok())
        for (const auto& b : bs.value())
            if (b.name.rfind("song-", 0) == 0) return b.name;
    return {};
}

// defaultsMarked of every plan.llm.request event of the song ("1" true, "0" absent).
std::string requestMarks(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    if (!svc.ok()) return "?";
    auto rd = g_stores[name]->read();
    if (!rd.ok()) return "?";
    auto evs = rd.value()->eventsFor(svc->info().id.str());
    if (!evs.ok()) return "?";
    std::string marks;
    for (const auto& e : evs.value()) {
        if (e.kind != orch::kLlmPlanRequestEvent) continue;
        auto p = Json::parse(e.payload);
        marks += p.ok() && p.value()["defaultsMarked"].isBool() && p.value()["defaultsMarked"].asBool() ? "1" : "0";
    }
    return marks;
}

Json flowRecord(const std::string& name) {
    auto svc = WorkspaceService::open(*g_stores[name]);
    if (!svc.ok()) return Json();
    auto bundle = latestDrafts(svc.value(), songBranch(svc.value()));
    if (!bundle.ok()) return Json();
    auto text = bundle->get("studio.song");
    if (!text) return Json();
    auto j = Json::parse(*text);
    return j.ok() ? j.value() : Json();
}

}  // namespace

MG_TEST_MAIN_ARGS(prompt_defaults_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: prompt_defaults_check WORK_DIR\n");
        return 2;
    }
    g_work = argv[1];
    fs::create_directories(g_work);

    orch::PlanPromptOptions marked;
    marked.markDefaults = true;
    const orch::PlanPromptOptions plain;  // the library default: off

    // ---- US1: nothing stated: both values are marked defaults, in the first request and in a repair turn ----
    mg::composer::SongBrief none;
    none.prompt = "A bright pop song with a warm piano.";
    const orch::PlanDraft unstated = mg::composer::planDraftFromBrief(none);
    EXPECT(unstated.defaults.tempo && unstated.defaults.metre, "unstated draft");
    const std::string first = userText(orch::llmPlanRequest(unstated, {}, orch::kDefaultLlmPlanMaxTokens, {}, marked));
    EXPECT(has(first, kTempoMarked) && has(first, kMetreMarked), "first request marks both: " + first);
    EXPECT(!statesDefaultAsChosen(first, unstated), "no plain default line in the first request");
    orch::PlanRepairPayload repair;
    repair.reasons = {orch::PlanReason{"mgl.invalid", "", "The MGL plan does not validate.", ""}};
    const std::string again = userText(orch::llmPlanRepairRequest(unstated, {}, orch::kDefaultLlmPlanMaxTokens, repair, marked));
    EXPECT(has(again, kTempoMarked) && has(again, kMetreMarked) && !statesDefaultAsChosen(again, unstated), "repair turn marks both");
    // C1: the stored session brief never carries the mark.
    EXPECT(!has(orch::planBriefText(unstated), orch::kPlanDefaultMark), "session brief unmarked");
    // Version 1 ignores the option.
    orch::PlanPromptOptions v1 = marked;
    v1.version = orch::kPlanPromptVersionMg593;
    EXPECT(!has(userText(orch::llmPlanRequest(unstated, {}, orch::kDefaultLlmPlanMaxTokens, {}, v1)), orch::kPlanDefaultMark), "v1 unmarked");

    // ---- planted fault: the registered rule without the marks states 120 BPM as if chosen; the check reports it ----
    orch::PlanDraft registered = unstated;
    registered.defaults.planDecides = false;
    const std::string regPlain = userText(orch::llmPlanRequest(registered, {}, orch::kDefaultLlmPlanMaxTokens, {}, plain));
    EXPECT(statesDefaultAsChosen(regPlain, registered), "planted fault caught: " + regPlain);
    const std::string regMarked = userText(orch::llmPlanRequest(registered, {}, orch::kDefaultLlmPlanMaxTokens, {}, marked));
    EXPECT(has(regMarked, kTempoMarked) && !statesDefaultAsChosen(regMarked, registered), "registered rule with marks");

    // ---- US2: stated values are plain, never marked, never replaced ----
    mg::composer::SongBrief stated;
    stated.prompt = "A waltz.";
    stated.tempo = 90.0;
    stated.meter = mg::composer::Meter{3, 4};
    const orch::PlanDraft chosen = mg::composer::planDraftFromBrief(stated);
    const std::string s = userText(orch::llmPlanRequest(chosen, {}, orch::kDefaultLlmPlanMaxTokens, {}, marked));
    EXPECT(has(s, "Tempo: 90 BPM\n") && has(s, "Metre: 3/4\n") && !has(s, orch::kPlanDefaultMark), "stated lines plain: " + s);
    const auto check = orch::checkLlmPlanReply(
        "```\nMGL 1\nCOMPOSITION \"Waltz\"\nTEMPO 140\nMETER 3/4\nSECTION A 4 BARS\nTRACK P { ENGINE comp_block; ROLE PIANO }\n```", chosen);
    EXPECT(check.ok && check.draft.brief.tempoBpm == 90, "stated tempo kept");
    bool tempoDivergence = false;
    for (const auto& d : check.divergences) tempoDivergence |= d.field == orch::kDivergenceTempo && d.brief == "90" && d.plan == "140";
    EXPECT(tempoDivergence, "tempo divergence recorded");
    mg::composer::SongBrief half;
    half.prompt = "A pop song.";
    half.tempo = 100.0;
    const orch::PlanDraft oneStated = mg::composer::planDraftFromBrief(half);
    const std::string h = userText(orch::llmPlanRequest(oneStated, {}, orch::kDefaultLlmPlanMaxTokens, {}, marked));
    EXPECT(has(h, "Tempo: 100 BPM\n") && has(h, kMetreMarked), "one stated, one marked: " + h);
    // U1 smoke check: the option off builds the request of the library default, byte for byte.
    EXPECT(orch::llmPlanRequestDigest(orch::llmPlanRequest(unstated, {}, orch::kDefaultLlmPlanMaxTokens, {}, plain)) ==
               orch::llmPlanRequestDigest(orch::llmPlanRequest(unstated, {}, orch::kDefaultLlmPlanMaxTokens, {}, orch::PlanPromptOptions{})),
           "option off = default request");

    // ---- US3: new flows are marked and recorded; a flow record from before keeps its old request ----
    const std::string script = mockScript();
    project("new");
    auto n = run(create("new", script, "plan"));
    EXPECT(n.code == 0, "new flow: " + n.describe());
    EXPECT(flowRecord("new")["plan_defaults"].isString() && flowRecord("new")["plan_defaults"].asString() == "marked", "flow record field");
    EXPECT(requestMarks("new") == "1", "new flow request marked: " + requestMarks("new"));

    project("old");
    auto b = run(create("old", script, "brief"));
    EXPECT(b.code == 0, "old flow to brief: " + b.describe());
    {
        auto svc = WorkspaceService::open(*g_stores["old"]);
        EXPECT(svc.ok(), "open old");
        if (svc.ok()) {
            Json rec = flowRecord("old");
            EXPECT(rec["plan_defaults"].isString(), "field written at brief");
            Json stripped = Json::object();
            for (const auto& [k, v] : rec.asObject())
                if (k != "plan_defaults") stripped[k] = v;
            EXPECT(saveDraft(svc.value(), songBranch(svc.value()), "studio.song", stripped.dump()).ok(), "store a record from before");
        }
    }
    auto o = run(create("old", script, "plan", true));
    EXPECT(o.code == 0, "old flow resumed: " + o.describe());
    EXPECT(requestMarks("old") == "0", "old flow request unmarked: " + requestMarks("old"));
    EXPECT(!flowRecord("old")["plan_defaults"].isString(), "a resume does not add the field");

    if (g_failures) {
        std::printf("prompt_defaults_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("prompt_defaults_check: OK\n");
    return 0;
}
