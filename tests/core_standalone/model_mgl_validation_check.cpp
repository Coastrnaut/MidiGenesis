// MG-2338 (extends MG-150; threats T01 and T20): every way a model's MGL can reach a song checks it with the semantic
// validation of MG-150 first. The routes (specs/2338-.../research.md R1) are driven as a model drives them: the real
// MCP server's tools, the orchestration state a role's change is staged in, and the autonomous loop with a mock model.
// On each route a plan or patch that only semantic validation can refuse is refused with its diagnostic and leaves the
// song unchanged, and a valid one is accepted as a candidate or proposal, never as a change of the person's song.
// Qt-free, offline: the only provider is the scripted mock (never a real model), 0 outbound connections, 0 USD.
// Prints "model_mgl_validation_check: OK" on success.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/request_journal.h"
#include "session_mode_fixture.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

// ---------------- plans and patches ----------------
std::string planWith(const std::string& bassEngine, const std::string& bassRegister, const std::string& extra = {}) {
    return "MGL 1\nCOMPOSITION \"Threat\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\n"
           "SECTION A 4 BARS { TYPE VERSE; ENERGY 0.5 }\nSECTION B 4 BARS { TYPE CHORUS; ENERGY 0.7 }\n"
           "HARMONY main { C | G | Am | F }\nTHEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }\n"
           "TRACK BASS { ENGINE " + bassEngine + "; ROLE BASS; REGISTER " + bassRegister + " }\n"
           "TRACK LEAD { ROLE LEAD; THEME HOOK }\n" + extra;
}
const std::string kValid = planWith("bass_octave", "C2..C3");
struct BadPlan {
    const char* name;
    std::string text;
    const char* code;
};
const std::vector<BadPlan>& badPlans() {
    static const std::vector<BadPlan> kBad = {
        {"unknown engine", planWith("no_such_engine", "C2..C3"), "mgl.sem.unknown_engine"},
        {"register low above high", planWith("bass_octave", "C3..C2"), "mgl.sem.contradiction"},
        {"unknown section", planWith("bass_octave", "C2..C3", "TRACK PAD { ENGINE comp_block; ROLE PIANO; SECTIONS NOWHERE }\n"), "mgl.sem.unknown_reference"},
    };
    return kBad;
}
struct BadPatch {
    const char* name;
    const char* op;
    const char* code;
};
const BadPatch kBadPatches[] = {
    {"unknown engine", R"({"op":"adjust_track","track":"BASS","engine":"no_such_engine"})", "mgl.sem.unknown_engine"},
    {"unknown chord", R"({"op":"revise_chord","harmony":"main","bar":2,"chords":["Hxyz"]})", "mgl.sem.unknown_chord"},
};
const char* kGoodPatch = R"({"op":"adjust_track","track":"BASS","engine":"bass_root_fifth"})";
std::string patchText(const std::string& op, const std::string& base = "r1-0") {
    return "{\"mgl_patch\":1,\"base_revision\":\"" + base + "\",\"ops\":[" + op + "]}";
}

// ---------------- the MCP routes ----------------
struct Mcp {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::unique_ptr<mcp::WorkspaceSessions> sessions;
    std::optional<mcp::McpServer> server;
    fs::path root;
    int id = 1;
    Mcp() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        std::random_device rd;
        root = fs::temp_directory_path() / ("mg_model_mgl_" + std::to_string(rd()));
        fs::create_directories(root);
        mcp::WorkspaceConfig cfg;
        cfg.roots = {root};
        sessions = mcp::WorkspaceSessions::create(cfg).take();
        mcp::ToolRegistry r = mcp::builtinRegistry();
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        o.workspace = sessions.get();
        (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
    }
    ~Mcp() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    Json call(const char* tool, Json arguments) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        Json params = Json::object();
        params["name"] = Json(tool);
        params["arguments"] = std::move(arguments);
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json("tools/call");
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
    std::string session() { return call("workspace.open_session", Json::object())["result"]["structuredContent"]["session_id"].asString(); }
    std::string mainToken() { return svc->snapshot("main").value().token.str(); }
    std::size_t branches() { return svc->branches().value().size(); }
};
bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
const Json& sc(const Json& r) { return r["result"]["structuredContent"]; }
Json obj(std::initializer_list<std::pair<const char*, std::string>> kv) {
    Json o = Json::object();
    for (const auto& [k, v] : kv) o[k] = Json(v);
    return o;
}
bool refusedWith(const Json& r, const std::string& code) { return isError(r) && r.dump().find(code) != std::string::npos; }

void compileToSong() {  // mgl.compile_candidate, song target
    Mcp m;
    const std::string main = m.mainToken();
    const auto branches = m.branches();
    for (const auto& b : badPlans()) {
        const Json r = m.call("mgl.compile_candidate", obj({{"source", b.text}, {"base_revision", main}, {"reason", "model change"}}));
        EXPECT(refusedWith(r, b.code), std::string("compile_candidate (song) refuses: ") + b.name + " " + r.dump().substr(0, 400));
        EXPECT(m.mainToken() == main && m.branches() == branches, std::string("compile_candidate (song) stores nothing: ") + b.name);
    }
    const Json ok = m.call("mgl.compile_candidate", obj({{"source", kValid}, {"base_revision", main}, {"reason", "model change"}}));
    EXPECT(!isError(ok) && sc(ok)["approval"].asString() == "pending" && m.branches() == branches + 1, "a valid plan becomes a candidate that waits for the person");
    EXPECT(m.mainToken() == main, "the person's song is unchanged by a valid candidate");
}

void compileToSessionAndPatch() {  // mgl.compile_candidate, session target; edit.preview and edit.apply on its project
    Mcp m;
    const std::string sid = m.session();
    for (const auto& b : badPlans()) {
        const Json r = m.call("mgl.compile_candidate", obj({{"session_id", sid}, {"source", b.text}}));
        EXPECT(refusedWith(r, b.code), std::string("compile_candidate (session) refuses: ") + b.name + " " + r.dump().substr(0, 400));
        EXPECT(m.sessions->session(sid)->candidates.empty(), std::string("compile_candidate (session) stores nothing: ") + b.name);
    }
    const Json ok = m.call("mgl.compile_candidate", obj({{"session_id", sid}, {"source", kValid}}));
    EXPECT(!isError(ok) && !sc(ok)["project_changed"].asBool(true), "a valid plan becomes a session candidate " + ok.dump().substr(0, 400));
    const std::string pid = sc(ok)["project_id"].asString(), from = sc(ok)["candidate_id"].asString(), base = sc(ok)["revision"].asString();
    const auto stored = m.sessions->session(sid)->candidates.size();
    for (const auto& p : kBadPatches) {
        const Json r = m.call("edit.apply", obj({{"session_id", sid}, {"project_id", pid}, {"candidate_id", from}, {"patch", patchText(p.op, base)}}));
        EXPECT(refusedWith(r, p.code), std::string("edit.apply refuses: ") + p.name + " " + r.dump().substr(0, 400));
        EXPECT(m.sessions->session(sid)->candidates.size() == stored, std::string("edit.apply stores nothing: ") + p.name);
    }
    const Json good = m.call("edit.apply", obj({{"session_id", sid}, {"project_id", pid}, {"candidate_id", from}, {"patch", patchText(kGoodPatch, base)}}));
    EXPECT(!isError(good) && !sc(good)["project_changed"].asBool(true) && m.sessions->session(sid)->candidates.size() == stored + 1,
           "a valid patch becomes a candidate " + good.dump().substr(0, 400));
}

void createAndReviseSong() {  // workspace.create_song and workspace.revise_song
    Mcp m;
    const std::string sid = m.session();
    for (const auto& b : badPlans()) {
        const Json r = m.call("workspace.create_song", obj({{"session_id", sid}, {"title", "T"}, {"mgl", b.text}}));
        EXPECT(refusedWith(r, b.code), std::string("create_song refuses: ") + b.name + " " + r.dump().substr(0, 400));
        EXPECT(m.sessions->session(sid)->songs.empty(), std::string("create_song makes nothing: ") + b.name);
    }
    const Json made = m.call("workspace.create_song", obj({{"session_id", sid}, {"title", "T"}, {"mgl", kValid}}));
    EXPECT(!isError(made), "a valid plan makes the session's song " + made.dump().substr(0, 400));
    const std::string song = sc(made)["song_id"].asString(), rev = sc(made)["revision"].asString();
    auto now = [&] { return sc(m.call("workspace.open_song", obj({{"session_id", sid}, {"song_id", song}})))["revision"].asString(); };
    for (const auto& p : kBadPatches) {
        const Json r = m.call("workspace.revise_song", obj({{"session_id", sid}, {"song_id", song}, {"base_revision", rev}, {"transaction", patchText(p.op)}}));
        EXPECT(refusedWith(r, p.code), std::string("revise_song refuses: ") + p.name + " " + r.dump().substr(0, 400));
        EXPECT(now() == rev && m.sessions->session(sid)->songs.begin()->second.proposals.empty(), std::string("revise_song leaves the song alone: ") + p.name);
    }
    const Json good = m.call("workspace.revise_song", obj({{"session_id", sid}, {"song_id", song}, {"base_revision", rev}, {"transaction", patchText(kGoodPatch)}}));
    EXPECT(!isError(good) && !sc(good)["proposal_id"].asString().empty() && now() == rev, "a valid patch is a proposal, the song is unchanged");
}

// ---------------- the orchestration state (role changes) ----------------
mgl::Project project(const std::string& text) {
    auto parsed = mgl::parseText(text);
    auto c = mgl::compile(*parsed.document, {});
    return mgl::Project{*parsed.document, *c.composition};
}

void roleChanges() {
    auto made = orch::CompositionState::create(project(kValid));
    EXPECT(made.state != nullptr, "the orchestration state opens");
    if (!made.state) return;
    auto& state = *made.state;
    const auto head = state.current();
    auto refused = [&](const orch::StageResult& r, const std::string& code) {
        std::string all;
        for (const auto& d : r.error.diagnostics) all += d.code + " " + d.message + " ";
        return !r.ok() && r.error.code == "orch.state.mgl" && all.find(code) != std::string::npos;
    };
    for (const auto& b : badPlans()) {
        auto req = orch::requestOn(*head, "bass_specialist", orch::ChangeKind::PlanRevision);
        req.plan = *mgl::parseText(b.text).document;
        EXPECT(refused(state.stage(req), b.code), std::string("a role's plan is refused: ") + b.name);
    }
    for (const auto& p : kBadPatches) {
        auto req = orch::requestOn(*head, "bass_specialist", orch::ChangeKind::Transaction);
        req.transaction = *mgl::loadTransactionJson(patchText(p.op, head->contentRevision)).transaction;
        EXPECT(refused(state.stage(req), p.code), std::string("a role's patch is refused: ") + p.name);
    }
    EXPECT(state.current()->contentRevision == head->contentRevision, "refused role changes leave the song unchanged");
    auto req = orch::requestOn(*head, "bass_specialist", orch::ChangeKind::Transaction);
    req.transaction = *mgl::loadTransactionJson(patchText(kGoodPatch, head->contentRevision)).transaction;
    const auto ok = state.stage(req);
    EXPECT(ok.ok() && state.current()->contentRevision == head->contentRevision, "a valid role change waits for approval; nothing is applied");
}

// ---------------- the autonomous loop (a mock model's reply is the plan) ----------------
void autonomousLoop() {
    auto run = [](const std::string& reply, std::string& outcome, std::string& codes, std::size_t& staged, bool& mainSame) {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        ws::WorkspaceService song = ws::WorkspaceService::create(store, "auto", ids).take();
        auto person = ws::DocumentBridge::attach(song);
        (void)person.value().edit(mgtest::modeSong(), "seed");
        (void)song.createBranch("draft-auto", ws::BranchKind::Draft, "main", ws::Actor::user());
        orch::SessionService sessions(store, ids, mgtest::StepClock{});
        ws::RequestJournal journal(store, ids, mgtest::StepClock{});
        orch::AutonomousMode autonomy(song, sessions, journal, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Autonomous, "draft-auto").value();
        EXPECT(autonomy.start(sid, {10, 3600, 0}, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), "run").ok(), "the person starts the loop");
        const std::string main = song.snapshot("main").value().token.str();
        const auto before = song.history("draft-auto", 100).value().size();
        Json script = Json::parse(R"J({"schema":"mg.auto.mock_script/1","id":"threat","description":"one planned reply","seed":1,"max_iterations":1,
            "limits":{"requests":10,"seconds":3600,"cost_micros":0},"provider_repairs":false,"located":[],"recurrence_ceiling":null,
            "responses":[{"kind":"plan","mgl":""}],"expect":{"outcome":"satisfied","steps":["plan"]}})J").value();
        script["responses"].mutArray()[0]["mgl"] = Json(reply);
        auto parsed = orch::mockScriptFromJson(script);
        EXPECT(parsed.ok(), parsed.ok() ? std::string() : parsed.error().message);
        if (!parsed.ok()) return;
        auto mock = parsed->provider();
        orch::AutonomyLoop loop(song, sessions, autonomy);
        auto r = loop.run(sid, parsed->options(mock.get()));
        EXPECT(r.ok(), r.ok() ? std::string() : r.error().message);
        if (!r.ok()) return;
        outcome = r->outcome;
        for (const auto& s : r->steps) codes += s.code + " ";
        staged = song.history("draft-auto", 100).value().size() - before;
        mainSame = song.snapshot("main").value().token.str() == main;
        EXPECT(r->providerLabel == "mock", "the reply is labelled mock");
    };
    for (const auto& b : badPlans()) {
        std::string outcome, codes;
        std::size_t staged = 99;
        bool same = false;
        run(b.text, outcome, codes, staged, same);
        EXPECT(outcome == "plan_malformed" && staged == 0 && same, std::string("the loop refuses the reply: ") + b.name + " " + outcome + " " + codes);
        // The loop lints before it compiles; both run the MG-150 checks, and a lint name may stand for the finding.
        EXPECT(codes.find("plan_malformed:") != std::string::npos, std::string("the refusal names its finding: ") + b.name + " " + codes);
    }
    std::string outcome, codes;
    std::size_t staged = 0;
    bool same = false;
    run(kValid, outcome, codes, staged, same);
    EXPECT(outcome != "plan_malformed" && staged >= 1 && same, "a valid reply is staged on the draft; the person's song is unchanged: " + outcome + " " + codes);
}

// ---------------- warnings and stored songs ----------------
void warningsAndStoredSongs() {
    // A warning never refuses: this plan names a genre and an unused density setting, or any other warning of today.
    const std::string warned = planWith("bass_octave", "C2..C3", "TRACK KEYS { ENGINE comp_block; ROLE DRUMS }\n");
    const auto sem = mgl::validateSemantics(*mgl::parseText(warned).document);
    bool warning = false;
    for (const auto& d : sem.diagnostics) warning = warning || d.severity == mgl::Severity::Warning;
    EXPECT(sem.ok() && warning, "the control plan has a warning and no error");
    Mcp m;
    const Json r = m.call("mgl.compile_candidate", obj({{"session_id", m.session()}, {"source", warned}}));
    EXPECT(!isError(r) && sc(r)["warnings"].asInt() >= 1, "a warning travels with the candidate " + r.dump().substr(0, 600));

    // A song accepted earlier with a plan today's checks would refuse opens and stays as it is.
    ws::MemoryWorkspaceStore store;
    std::string token, hash;
    {
        auto svc = ws::WorkspaceService::create(store, "old").take();
        const auto head = svc.snapshot("main").value();
        auto p = project(kValid);
        ws::RevisionEnvelope env = ws::envelopeFromScore(p.score).value();
        env.plan = *mgl::parseText(badPlans()[0].text).document;
        env.planState = ws::PlanState::Attached;
        ws::ChangeRequest req{"main", head.token.str(), env, ws::ChangeKind::ManualEdit, "accepted earlier", "song", {}};
        const auto done = svc.commit(req, ws::Actor::user());
        EXPECT(done.ok(), "store the earlier song" + (done.ok() ? std::string() : ": " + done.error().message));
        const auto now = svc.snapshot("main").value();
        token = now.token.str();
        hash = now.revision.envelopeHash;
    }
    auto again = ws::WorkspaceService::open(store);
    EXPECT(again.ok(), "the earlier song opens");
    if (!again.ok()) return;
    const auto now = again->snapshot("main").value();
    EXPECT(now.token.str() == token && now.revision.envelopeHash == hash && now.envelope.plan.has_value(), "the earlier song is not refused or rewritten");
}

}  // namespace

MG_TEST_MAIN(model_mgl_validation_check) {
    try {
        for (const auto& b : badPlans()) {  // each planted plan parses: only semantic validation refuses it
            const auto parsed = mgl::parseText(b.text);
            EXPECT(parsed.ok(), std::string("the planted plan is well-formed text: ") + b.name);
            if (!parsed.ok()) return 1;
        }
        EXPECT(mgl::compile(*mgl::parseText(kValid).document, {}).ok(), "the control plan compiles");
        compileToSong();
        compileToSessionAndPatch();
        createAndReviseSong();
        roleChanges();
        autonomousLoop();
        warningsAndStoredSongs();
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    if (g_failures) return 1;
    std::printf("model_mgl_validation_check: OK\n");
    return 0;
}
