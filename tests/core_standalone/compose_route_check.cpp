// Qt-free check of the full-song revision loop as a product route (research mismatch item 12): links mg_mcp (and through
// it only mg_core) and runs in every preset including core-only. The MG-375 workflow composes a requested song (not only
// the reference study) offline and runs the MG-374 critique/revision rounds; the MCP song tool song.compose_draft needs
// the candidate.write grant, contacts no provider, stores every stage and kept round as draft candidates, names the
// proposal branch and leaves main unchanged; the person then approves the proposal through the document bridge.
// No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Harness(bool grant) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grant) (void)o.permissions.grantFromLaunch("candidate.write");
        server.emplace(std::move(r), std::move(o));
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
};

bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }
std::string text(const Json& r) {
    if (r.contains("error")) return r["error"]["message"].asString();
    return r["result"]["content"].asArray()[0]["text"].asString();
}

gen::ComposeRequest shortSong() {
    gen::ComposeRequest q;
    q.title = "Short study";
    q.preset = "progressive_trance";
    q.form = "A:8,B:8";
    q.seed = 11;
    return q;
}

int checkWorkflowRequest() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    const auto mainBefore = svc.snapshot("main").take();
    orch::FullSongOptions o;
    o.request = shortSong();
    o.critiqueRounds = 2;
    auto r = orch::runFullSongWorkflow(svc, o);
    CHECK(r.ok());
    const auto& rep = r.value();
    CHECK(rep.title == "Short study" && rep.bars == 16 && rep.sectionBars == (std::vector<int>{8, 8}));
    CHECK(rep.calls == 0 && !rep.mock && rep.stages.size() == 5 && rep.stages[4].name == "review" && !rep.critiqueStop.empty());
    CHECK(rep.finalBranch != "main" && rep.notes > 0);
    if (rep.stages[4].merged > 0) {
        CHECK(!rep.stages[4].draftBranch.empty() && rep.stages[4].draftBranch != "main");
        auto head = svc.snapshot(rep.stages[4].draftBranch);
        CHECK(head.ok() && head.value().revision.envelopeHash == rep.stages[4].draftHash);
    }
    CHECK(svc.snapshot("main").take().revision.id == mainBefore.revision.id);
    // Unset request: the reference study, unchanged.
    orch::FullSongOptions ref;
    ref.critiqueRounds = 0;
    ws::MemoryWorkspaceStore store2;
    auto svc2 = ws::WorkspaceService::create(store2, "song").take();
    auto r2 = orch::runFullSongWorkflow(svc2, ref);
    CHECK(r2.ok() && r2.value().bars == 160 && r2.value().tracks == 7);
    return 0;
}

// The song of the journey tests (tests/journeys: compose --seed 7 --rounds 0) by both theme rules. By the rule before MG-3844
// it is the song that the journeys had until then, note for note; the default leaves out six notes of the quiet breakdown.
int checkJourneySong() {
    struct Want { bool earlier; std::size_t lead; const char* hash; };
    for (const Want& w : {Want{true, 948, "58b4b84fb023b5a4a5c1d107883630efa80ff05a293913b376e16aed0e3d1ac3"},
                          Want{false, 942, "621b47bea0c49d90181c835ab2e05764823417e3505885529076ca9ebfc32b92"}}) {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        orch::FullSongOptions o;
        o.workers = 1;
        o.critiqueRounds = 0;
        o.request = orch::referenceStudyRequest();
        o.request->seed = 7;
        o.request->title = "Progressive trance song";
        o.request->themeBelowEntryEnergy = w.earlier;
        auto r = orch::runFullSongWorkflow(svc, o);
        CHECK(r.ok());
        const auto draft = svc.snapshot(r->finalBranch);
        CHECK(draft.ok());
        std::printf("journey song, %s theme rule: %s\n", w.earlier ? "earlier" : "present", draft->revision.envelopeHash.c_str());
        std::size_t lead = 0;
        for (const auto& t : draft->envelope.score.tracks)
            if (t.role == TrackRole::Lead) lead = t.notes.size();
        CHECK(lead == w.lead);
        CHECK(draft->revision.envelopeHash == w.hash);
    }
    return 0;
}

int checkMcpTool() {
    {
        Harness denied(false);
        const auto branches = denied.svc->branches().value().size();
        auto r = denied.call("song.compose_draft", Json::object());
        CHECK(isError(r) && text(r).find("mcp.permission.denied") != std::string::npos);
        CHECK(denied.svc->branches().value().size() == branches);
    }
    Harness h(true);
    const auto mainBefore = h.svc->snapshot("main").take();
    // Strict input: unknown fields (identity, path, provider) are refused with nothing written.
    for (const char* extra : {"actor", "path", "provider", "variant"}) {
        Json a = Json::object();
        a[extra] = Json(std::string("x"));
        CHECK(isError(h.call("song.compose_draft", a)));
    }
    Json bad = Json::object();
    bad["critique_rounds"] = Json(9);
    CHECK(isError(h.call("song.compose_draft", bad)));
    Json unknownPreset = Json::object();
    unknownPreset["preset"] = Json("no_such_preset");
    auto up = h.call("song.compose_draft", unknownPreset);
    CHECK(isError(up) && text(up).find("mcp.song.preset") != std::string::npos);
    CHECK(h.svc->branches().value().size() == 1);

    Json a = Json::object();
    a["preset"] = Json("progressive_trance");
    a["form"] = Json("A:8,B:8");
    a["seed"] = Json(11);
    a["title"] = Json("Short study");
    a["critique_rounds"] = Json(1);
    auto r = h.call("song.compose_draft", a);
    CHECK(!isError(r));
    const Json& sc = r["result"]["structuredContent"];
    CHECK(sc["provider_calls"].asInt() == 0 && sc["bars"].asInt() == 16 && sc["title"].asString() == "Short study");
    const std::string branch = sc["proposal_branch"].asString();
    CHECK(!branch.empty() && branch != "main");
    auto head = h.svc->snapshot(branch);
    CHECK(head.ok() && head.value().revision.envelopeHash == sc["proposal_hash"].asString());
        CHECK(h.svc->snapshot("main").take().revision.id == mainBefore.revision.id);  // main never written by the tool
    // The person approves the proposal (test simulation of the studio's approval) and main takes its content.
    auto person = ws::DocumentBridge::attach(*h.svc).take();
    auto accepted = ws::acceptStoredCandidate(person, head.value().revision.id, sc["proposal_hash"].asString(),
                                              h.svc->snapshot("main").take().token.str(), "approve the composed song");
    CHECK(accepted.ok());
    CHECK(h.svc->snapshot("main").take().revision.envelopeHash == sc["proposal_hash"].asString());
    return 0;
}

}  // namespace

MG_TEST_MAIN(compose_route_check) {
    if (int rc = checkWorkflowRequest()) return rc;
    if (int rc = checkJourneySong()) return rc;
    if (int rc = checkMcpTool()) return rc;
    std::printf("compose_route_check: OK\n");
    return 0;
}
