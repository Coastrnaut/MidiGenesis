// MG-3848 mcp.gate_draft_branch: evaluate.gate accepts a candidate on a draft branch of the bound song.
// Contract: specs/3848-mg-3848-gate-accepts-draft-branch-candidate/contracts/evaluate-gate-branch.md.
//   1. a draft made by song.propose, gated by branch, gets the verdict, counts and diagnostics of the hard gate run on the
//      same score with main as the lock reference; the answer names the branch, its revision, lock_reference main,
//      promoted false; no branch head moves; the same score as a candidate of a workspace session gets the same answer;
//   2. the person locks a main note after the draft was made: the draft that changed that note fails the branch gate;
//   3. refusals: unknown branch, both target forms, no target, no bound song; gating main itself and a read-only song work;
//   4. promotion stays with the person: a planted silent promotion (the assistant committing the candidate onto main) is
//      refused with ws.service.not_permitted and main keeps its head; song.export of the candidate is refused as not approved.
// Qt-free, offline, in memory; no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition seed() {
    Composition c;
    c.title = "Draft gate";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Harness(bool bindSong = true) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        (void)person->edit(seed(), "seed");
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::registerEvaluationTools(r);
        mcp::ServerOptions o;
        if (bindSong) o.songWorkspace = &*svc;
        (void)o.permissions.grantFromLaunch("candidate.write");
        (void)o.permissions.grantFromLaunch("score.read");
        server.emplace(std::move(r), std::move(o));
    }
    Json call(const char* tool, Json arguments) { return callOn(*server, tool, std::move(arguments)); }
    Json callOn(mcp::McpServer& target, const char* tool, Json arguments) {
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
        return *target.handle(msg);
    }
    std::map<std::string, std::string> heads() {
        std::map<std::string, std::string> h;
        for (const auto& b : svc->branches().value()) h[b.name] = b.head ? b.head->str() : std::string();
        return h;
    }
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}

struct Draft {
    std::string branch, revision, hash;
};

// song.propose of main with note 0 two semitones up (and so the person's later lock on note 0 is broken by the draft).
Draft proposeDraft(Harness& h) {
    Json ra = Json::object();
    ra["include_score"] = Json(true);
    const Json sc = h.call("song.read", ra)["result"]["structuredContent"];
    Composition changed = compositionFromJson(Json::parse(sc["score"].asString()).value()).value();
    changed.tracks.front().notes[0].pitch += 2;
    Json pa = Json::object();
    pa["base_revision"] = sc["revision_token"];
    pa["score"] = Json(toJson(changed).dump());
    pa["reason"] = Json(std::string("raise the first note"));
    const Json res = h.call("song.propose", pa);
    if (isError(res)) {
        std::fprintf(stderr, "propose: %s\n", text(res).c_str());
        return {};
    }
    const Json& s = res["result"]["structuredContent"];
    return {s["candidate_branch"].asString(), s["candidate_revision"].asString(), s["candidate_hash"].asString()};
}

Json gateArgs(const std::string& branch) {
    Json a = Json::object();
    a["branch"] = Json(branch);
    return a;
}

std::string codes(const std::vector<Diagnostic>& d) {
    std::string s;
    for (const auto& x : d) s += x.code + "@" + std::to_string(x.tick) + "#" + std::to_string(x.noteId) + ";";
    return s;
}
std::string codes(const Json& d) {
    std::string s;
    for (const auto& x : d.asArray()) s += x["code"].asString() + "@" + std::to_string(x["tick"].asInt()) + "#" + std::to_string(x["note_id"].asInt()) + ";";
    return s;
}

// The answer equals the hard gate run directly on the branch's score with main as the lock reference.
int sameAsDirect(Harness& h, const std::string& branch, const Json& sc) {
    auto snap = h.svc->snapshot(branch);
    auto main = h.svc->snapshot("main");
    CHECK(snap.ok() && main.ok());
    analysis::GateConfig cfg;
    if (branch != "main") cfg.lockReference = &main->envelope.score;
    const auto g = analysis::hardGate(snap->envelope.score, cfg);
    std::int64_t errors = 0, warnings = 0;
    for (const auto& x : g.diagnostics) {
        errors += x.severity == Severity::Error ? 1 : 0;
        warnings += x.severity == Severity::Warning ? 1 : 0;
    }
    CHECK(sc["passed"].asBool() == g.passed);
    CHECK(sc["errors"].asInt() == errors && sc["warnings"].asInt() == warnings);
    CHECK(codes(sc["diagnostics"]) == codes(g.diagnostics));
    CHECK(sc["revision"].asString() == snap->token.str());
    CHECK(sc["branch"].asString() == branch && sc["lock_reference"].asString() == "main");
    CHECK(!sc["promoted"].asBool(true) && sc["promotion"].asString().find("only the person") != std::string::npos);
    return 0;
}

// SC-001: the draft's score as a session candidate, in a session project that holds main's score, gets the same verdict,
// counts and diagnostics from the same tool.
int sameAsSessionCandidate(Harness& h, const std::string& branch, const Json& sc) {
    auto draft = h.svc->snapshot(branch);
    auto main = h.svc->snapshot("main");
    CHECK(draft.ok() && main.ok());
    auto sessions = mcp::WorkspaceSessions::create(mcp::WorkspaceConfig{}).take();
    auto opened = sessions->openSession();
    CHECK(opened.ok());
    const std::string session = opened.value();
    auto project = sessions->createSessionProject(session, "same song");
    CHECK(project.ok());
    const std::string projectId = project.value()->id;
    sessions->session(session)->open.at(projectId).project.score = main->envelope.score;
    mgl::Project same;
    same.score = draft->envelope.score;
    auto candidate = sessions->storeCandidate(session, projectId, std::move(same), "", "mgl_compile", "");
    CHECK(candidate.ok());
    mcp::ToolRegistry r;
    mcp::registerEvaluationTools(r);
    mcp::ServerOptions o;
    o.workspace = sessions.get();
    (void)o.permissions.grantFromLaunch("score.read");
    mcp::McpServer server(std::move(r), std::move(o));
    Json a = Json::object();
    a["session_id"] = Json(session);
    a["project_id"] = Json(projectId);
    a["candidate_id"] = Json(candidate.value()->id);
    const Json res = h.callOn(server, "evaluate.gate", a);
    if (isError(res)) std::fprintf(stderr, "session candidate: %s\n", text(res).c_str());
    CHECK(!isError(res));
    const Json& other = res["result"]["structuredContent"];
    CHECK(other["lock_reference"].asString() == "project" && !other.contains("branch"));
    for (const char* field : {"passed", "errors", "warnings", "truncated", "diagnostics"}) CHECK(sc[field].dump() == other[field].dump());
    return 0;
}

int checkDraftGated() {
    Harness h;
    const Draft d = proposeDraft(h);
    CHECK(!d.branch.empty() && d.branch != "main");
    const auto before = h.heads();
    const Json res = h.call("evaluate.gate", gateArgs(d.branch));
    CHECK(!isError(res));
    const Json& sc = res["result"]["structuredContent"];
    CHECK(sc["passed"].asBool());
    if (sameAsDirect(h, d.branch, sc) || sameAsSessionCandidate(h, d.branch, sc)) return 1;
    CHECK(h.heads() == before);  // the gate wrote nothing
    std::printf("draft %s: passed=%d errors=%lld\n", d.branch.c_str(), sc["passed"].asBool() ? 1 : 0, static_cast<long long>(sc["errors"].asInt()));
    return 0;
}

int checkLockedNote() {
    Harness h;
    const Draft d = proposeDraft(h);
    CHECK(!d.branch.empty());
    Composition locked = h.svc->snapshot("main")->envelope.score;
    locked.tracks.front().notes[0].locked = true;
    auto lk = h.person->edit(locked, "lock the first note");
    CHECK(lk.ok());
    const Json res = h.call("evaluate.gate", gateArgs(d.branch));
    CHECK(!isError(res));
    const Json& sc = res["result"]["structuredContent"];
    CHECK(!sc["passed"].asBool(true) && sc["errors"].asInt() >= 1);
    if (sameAsDirect(h, d.branch, sc) || sameAsSessionCandidate(h, d.branch, sc)) return 1;
    std::printf("locked note: %s\n", codes(sc["diagnostics"]).c_str());
    return 0;
}

int checkRefusals() {
    Harness h;
    const Draft d = proposeDraft(h);
    CHECK(!d.branch.empty());
    const auto before = h.heads();
    const Json unknown = h.call("evaluate.gate", gateArgs("no-such-branch"));
    CHECK(isError(unknown));
    Json both = gateArgs(d.branch);
    both["session_id"] = Json("s_" + std::string(32, 'a'));
    both["project_id"] = Json("p_" + std::string(32, 'b'));
    const Json bothRes = h.call("evaluate.gate", both);
    if (!isError(bothRes) || text(bothRes).find("mcp.evaluate.target") == std::string::npos) std::fprintf(stderr, "both: %s\n", text(bothRes).c_str());
    CHECK(isError(bothRes) && text(bothRes).find("mcp.evaluate.target") != std::string::npos);
    const Json none = h.call("evaluate.gate", Json::object());
    CHECK(isError(none) && text(none).find("mcp.evaluate.target") != std::string::npos);
    Harness unbound(false);
    const Json noSong = unbound.call("evaluate.gate", gateArgs("main"));
    CHECK(isError(noSong) && text(noSong).find("mcp.song.unavailable") != std::string::npos);
    // main itself, and a read-only song, are gated too.
    const Json onMain = h.call("evaluate.gate", gateArgs("main"));
    CHECK(!isError(onMain));
    if (sameAsDirect(h, "main", onMain["result"]["structuredContent"])) return 1;
    h.store.setReadOnly(true);
    const Json ro = h.call("evaluate.gate", gateArgs(d.branch));
    CHECK(!isError(ro) && ro["result"]["structuredContent"]["passed"].asBool());
    CHECK(h.heads() == before);
    return 0;
}

int checkPromotionNeedsPerson() {
    Harness h;
    const Draft d = proposeDraft(h);
    CHECK(!d.branch.empty());
    const Json res = h.call("evaluate.gate", gateArgs(d.branch));
    CHECK(!isError(res) && res["result"]["structuredContent"]["passed"].asBool());
    const auto before = h.heads();
    // Planted silent promotion: the assistant writes the gated candidate onto main.
    auto main = h.svc->snapshot("main");
    auto draft = h.svc->snapshot(d.branch);
    CHECK(main.ok() && draft.ok());
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = main->token.str();
    req.proposed = draft->envelope;
    req.kind = ws::ChangeKind::AgentPatch;
    req.reason = "promote after a passing gate";
    auto promoted = h.svc->commit(req, ws::hostActor(ws::Host::Mcp));
    CHECK(!promoted.ok() && promoted.error().code == "ws.service.not_permitted");
    CHECK(h.heads() == before);
    // The candidate still cannot leave without the person's approval.
    Json ea = Json::object();
    ea["candidate_revision"] = Json(d.revision);
    ea["candidate_hash"] = Json(d.hash);
    const Json ex = h.call("song.export", ea);
    CHECK(isError(ex) && text(ex).find("mcp.song.not_approved") != std::string::npos);
    return 0;
}
}  // namespace

MG_TEST_MAIN(mcp_gate_draft_branch_check) {
    if (checkDraftGated() || checkLockedNote() || checkRefusals() || checkPromotionNeedsPerson()) {
        std::printf("mcp_gate_draft_branch_check: FAILED\n");
        return 1;
    }
    std::printf("mcp_gate_draft_branch_check: OK\n");
    return 0;
}
