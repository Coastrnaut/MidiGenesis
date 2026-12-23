// MG-4170: a replay notices a different tool result, the person's way. A bass_specialist role session (song_read, then
// an answer) is recorded into a session audit with the library's RecordingProvider, building the same first request
// `studio role run` builds (no product command writes audits yet, MG-4171). Then, in-process through the studio command
// line:
//   1. `studio role run bass_specialist --provider replay:<audit>` on the unchanged song serves both recorded answers
//      (positive control: it also fails when this test's request drifts from the role run's);
//   2. after a person changes one note, the same command stops with studio.provider.replay_diverged (exit 10), names
//      the record, fingerprint version 2 and the cause (only a tool result differs; a new id or revision causes this),
//      stages nothing and leaves main as the person left it;
//   3. another task stops at the first record and names the prompt or text instead;
//   4. a session whose tool call held an invented password is recorded and replayed on the same, unchanged song: the file
//      does not hold the password, and the replay stops at record 2 and says that the recording was redacted.
// Planted faults: the version-2 fingerprint written as role and text only makes step 2 serve the old answer (exit 0); a
// password kept in clear, or a message that blames a tool with new ids, fails step 4.
// The in-process mock and replay only (labelled mock), 0 outbound connections, 0 USD.
//   mg4170_replay_tool_results_check <scratch dir>        core.mg4170_replay_tool_results
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"
#include "studio_provider.h"

namespace fs = std::filesystem;
using mg::Json;
namespace ai = mg::ai;
namespace st = mg::studio;
namespace ws = mg::ws;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

const char* const kRole = "bass_specialist";
const char* const kTask = "read the song and say what the bass does";

mg::Composition seed() {
    mg::Composition c;
    c.title = "Replay check";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = mg::TrackRole::Bass;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

st::Host testHost(const std::shared_ptr<ws::MemoryWorkspaceStore>& store) {
    st::Host h;
    h.program = "mg4170_replay_tool_results_check";
    h.openProject = [store](const std::string& dir, bool, bool) -> mg::Result<st::ProjectAccess> {
        if (dir != "p") return mg::Result<st::ProjectAccess>::fail("ws.cli.not_found", "no such test project");
        st::ProjectAccess a;
        a.store = store;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
    std::string errCode() const { return env["error"]["code"].asString(); }
    std::string errMessage() const { return env["error"]["message"].asString(); }
    const Json& result() const { return env["result"]; }
};

RunOut runStudio(std::vector<std::string> args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    args.push_back("--json");
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    if (auto j = Json::parse(r.out); j.ok()) r.env = j.value();
    return r;
}

std::string describe(const RunOut& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 900) + " " + r.err.substr(0, 300); }

// The system text `studio role run` sends (src/mcp/studio/studio_roles.cpp systemText). Step 1 fails if it drifts.
std::string roleSystemText(const mg::orch::RoleProfile& p) {
    std::string s = "You are the " + p.title + " of a MidiGenesis song (role " + p.id + ").";
    if (!p.responsibilities.empty()) {
        s += " Responsibilities:";
        for (const auto& r : p.responsibilities) s += " " + r + ";";
    }
    s += " Use only the offered tools. Every change you make is a staged proposal for the person's approval; you never change the song "
         "directly. End with a short summary.";
    return s;
}

ai::StructuredResponse reply(ai::StopReason stop, const std::string& text, std::vector<ai::ToolCall> calls = {}) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = stop;
    r.toolCalls = std::move(calls);
    r.model = st::kDefaultRequestModel;
    return r;
}

// Records one bass_specialist session (song_read with `input`, then an answer) on `service` and writes the audit file.
// `executed`: how many tool calls run (0 when the tool refuses the input and tells the model so).
bool recordAudit(ws::WorkspaceService& service, const fs::path& file, const Json& input = Json::object(), int executed = 1) {
    const auto* profile = mg::orch::findRoleProfile(kRole);
    if (!profile) return false;
    const auto registry = mg::mcp::inAppRegistry();
    mg::mcp::RoleToolRun run;
    auto tools = mg::mcp::buildRoleClientTools(registry, profile->id, service, run);
    if (!tools.ok()) return false;
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.toolUse = true;
    caps.systemPrompt = true;
    caps.maxOutputTokens = 4096;
    ai::ScriptedModelProvider inner("replay-check", caps,
                                    {reply(ai::StopReason::ToolUse, "", {{"call_1", "song_read", input}}),
                                     reply(ai::StopReason::EndTurn, "the bass walks up four notes")});
    ai::SessionAudit audit;
    audit.sessionId = "mg4170-replay";
    ai::RecordingProvider recording(inner, audit, true, ai::PrivacyPolicy{});
    ai::StructuredRequest req;  // as cmdRoleRun builds it (literal notes scope)
    req.model = st::kDefaultRequestModel;
    req.system = roleSystemText(*profile);
    req.turns = {{"user", kTask, {}, {}}};
    req.maxTokens = st::kDefaultMaxTokens;
    req.role = profile->id;
    ai::ToolLoopOptions opts;
    opts.maxIterations = 4;
    opts.correlationId = "studio-role-run";
    opts.finalTurnWithoutTools = true;
    const auto loop = ai::runToolLoop(recording, req, tools.value(), opts);
    EXPECT(loop.ok && loop.toolCallsExecuted == executed && audit.records.size() == 2, "the recorded session called song_read once and answered");
    EXPECT(audit.records.size() == 2 && audit.records[1].requestHashVersion == 2, "records carry fingerprint version 2");
    std::ofstream o(file, std::ios::binary);
    o << ai::auditToJson(audit).dump();
    return static_cast<bool>(o);
}

int check(const fs::path& dir) {
    auto store = std::make_shared<ws::MemoryWorkspaceStore>();
    auto service = ws::WorkspaceService::create(*store, "Replay check").value();
    {
        auto snap = service.snapshot("main").value();
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(seed()).value(), ws::ChangeKind::ManualEdit, "seed", "song", {}};
        EXPECT(service.commit(req, ws::Actor::user()).ok(), "seed commit");
    }
    const st::Host host = testHost(store);
    const fs::path audit = dir / "role-session.audit.json";
    EXPECT(recordAudit(service, audit), "audit recorded");
    const std::vector<std::string> replay = {"studio", "role", "run", kRole, "--task", kTask, "--provider", "replay:" + audit.generic_string(), "--project", "p"};

    // 1. Same song: every recorded answer is served (positive control).
    RunOut r = runStudio(replay, host);
    EXPECT(r.code == 0 && r.result()["provider_calls"].asInt() == 2 && r.result()["proposals"].size() == 0,
           "the unchanged song replays both answers: " + describe(r));

    // 2. A person changes one note: song_read returns another result; the replay stops at record 2 and names the cause.
    {
        auto s = ws::WorkspaceService::open(*store).value();
        auto snap = s.snapshot("main").value();
        mg::Composition c = snap.envelope.score;
        c.tracks[0].notes[1].pitch += 2;
        ws::ChangeRequest req{"main", snap.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::ManualEdit, "edit", "song", {}};
        EXPECT(s.commit(req, ws::Actor::user()).ok(), "the person's note change");
    }
    const auto headBefore = ws::WorkspaceService::open(*store).value().snapshot("main").value().revision.id;
    r = runStudio(replay, host);
    EXPECT(r.code == 10 && r.errCode() == "studio.provider.replay_diverged", "a different tool result stops the replay: " + describe(r));
    EXPECT(r.errMessage().find("record 2") != std::string::npos, "the message names the record: " + r.errMessage());
    EXPECT(r.errMessage().find("fingerprint version 2") != std::string::npos, "the message names the version: " + r.errMessage());
    EXPECT(r.errMessage().find("only in a tool call or tool result") != std::string::npos &&
               r.errMessage().find("new id or revision") != std::string::npos,
           "the message names the cause: " + r.errMessage());
    EXPECT(r.result()["proposals"].size() == 0, "nothing is staged: " + describe(r));
    EXPECT(ws::WorkspaceService::open(*store).value().snapshot("main").value().revision.id == headBefore, "main is as the person left it");

    // 3. Another task: the first request differs in its text, and the message says so.
    std::vector<std::string> other = replay;
    other[5] = "write a new bass line";
    r = runStudio(other, host);
    EXPECT(r.code == 10 && r.errCode() == "studio.provider.replay_diverged", "another task stops the replay: " + describe(r));
    EXPECT(r.errMessage().find("record 1") != std::string::npos && r.errMessage().find("prompt, text, model or offered tools") != std::string::npos,
           "the message names the prompt or text: " + r.errMessage());

    // 4. A redacted recording on the unchanged song: the replaced password goes back instead of the recorded one.
    const fs::path redacted = dir / "redacted-session.audit.json";
    Json input = Json::object();
    input["password"] = Json("quiet-otter-1");  // invented; song_read has no such field and answers with an error
    {
        auto s = ws::WorkspaceService::open(*store).value();
        EXPECT(recordAudit(s, redacted, input, 0), "redacted session recorded");
    }
    std::ifstream f(redacted, std::ios::binary);
    std::stringstream kept;
    kept << f.rdbuf();
    EXPECT(kept.str().find("song_read") != std::string::npos && kept.str().find("quiet-otter") == std::string::npos,
           "the written file does not hold the password");
    other = replay;
    other[7] = "replay:" + redacted.generic_string();
    r = runStudio(other, host);
    EXPECT(r.code == 10 && r.errCode() == "studio.provider.replay_diverged", "a redacted recording stops: " + describe(r));
    EXPECT(r.errMessage().find("record 2") != std::string::npos &&
               r.errMessage().find("was redacted when this session was recorded") != std::string::npos,
           "the message says the recording was redacted: " + r.errMessage());
    EXPECT(r.errMessage().find("new id or revision") == std::string::npos, "no other cause is named: " + r.errMessage());
    return g_failures == 0 ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4170_replay_tool_results_check, int argc, char** argv) {
    if (argc != 2) {
        std::printf("usage: mg4170_replay_tool_results_check <scratch dir>\n");
        return 2;
    }
    const fs::path dir = fs::path(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    try {
        if (check(dir) != 0) return 1;
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("mg4170_replay_tool_results_check: OK\n");
    return 0;
}
