// MG-4155 AC-3, the MCP door: song.merge of a draft whose Bass the person locked (and a Lead note raised) previews clean, names the
// lock (lock:track:<n>, lock_not_merged) and stores the merge with the preview's token; the Bass stays unlocked in main and the score
// equals the one that runMergeAction stores for the same fixture. Links mg_mcp (and through it only mg_core). No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/merge_action.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition song() {
    Composition c;
    c.title = "Locks";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Bass" : "Lead";
        t.channel = k;
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 1920;
            n.duration = 480;
            n.pitch = 40 + 24 * k + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

bool commitOn(ws::WorkspaceService& svc, const std::string& branch, const Composition& c, ws::ChangeKind kind) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ws::ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = ws::envelopeFromScore(c).value();
    r.kind = kind;
    r.reason = "fixture";
    return svc.commit(r, ws::Actor::user()).ok();
}

bool build(ws::WorkspaceService& svc) {
    if (!commitOn(svc, "main", song(), ws::ChangeKind::ManualEdit)) return false;
    if (!svc.createBranch("draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok()) return false;
    Composition locked = svc.snapshot("draft").take().envelope.score;
    locked.tracks[0].locked = true;
    if (!commitOn(svc, "draft", locked, ws::ChangeKind::LockChange)) return false;
    locked.tracks[1].notes[3].pitch += 2;
    return commitOn(svc, "draft", locked, ws::ChangeKind::ManualEdit);
}

Json call(mcp::McpServer& server, int id, const char* tool, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json(tool);
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(id);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    return *server.handle(msg);
}
bool isError(const Json& r) { return r.contains("error") || r["result"]["isError"].asBool(false); }

bool namesLock(const Json& sc, const std::string& part) {
    for (const auto& l : sc["left_out"].asArray())
        if (l["part"].asString() == part && l["reason"].asString() == "lock_not_merged") return true;
    return false;
}

int checkMcpDoor() {
    // The same fixture through runMergeAction, for the score hash to compare with.
    std::string viaAction;
    {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "song").take();
        CHECK(build(svc));
        ws::MergeActionRequest req;
        req.into = "main";
        req.from = "draft";
        req.apply = true;
        req.baseToken = svc.snapshot("main").take().token.str();
        req.label = "merge draft";
        const auto out = runMergeAction(svc, req);
        CHECK(out.ok() && out.report.has_value());
        viaAction = (*out.report)["result"]["score_hash"].asString();
    }
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    CHECK(build(svc));
    const StableId bass = svc.snapshot("main").take().envelope.score.tracks[0].id;
    mcp::ToolRegistry r;
    mcp::registerSongWorkspaceTools(r);
    mcp::registerSongMergeTools(r);
    mcp::ServerOptions o;
    o.songWorkspace = &svc;
    (void)o.permissions.grant("project.mutate");
    o.songMergeTarget = std::string("main");
    mcp::McpServer server(std::move(r), std::move(o));

    Json args = Json::object();
    args["from"] = Json("draft");
    args["into"] = Json("main");
    const Json pv = call(server, 1, "song.merge", args);
    CHECK(!isError(pv));
    const Json& sc = pv["result"]["structuredContent"];
    CHECK(sc["conflicts"].asArray().empty());
    CHECK(namesLock(sc, "lock:track:" + std::to_string(bass)));
    args["base_revision"] = Json(sc["target"]["token"].asString());
    args["apply"] = Json(true);
    const Json ap = call(server, 2, "song.merge", args);
    if (isError(ap)) std::fprintf(stderr, "apply over MCP refused: %s\n", ap.dump().c_str());
    CHECK(!isError(ap));
    const std::string viaMcp = ap["result"]["structuredContent"]["result"]["score_hash"].asString();
    CHECK(!svc.snapshot("main").take().envelope.score.tracks[0].locked);
    CHECK(!viaMcp.empty() && viaMcp == viaAction);
    std::printf("MCP door: clean preview, lock named, stored score %s (same as the action)\n", viaMcp.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4155_draft_lock_mcp_check) {
    if (checkMcpDoor()) return 1;
    std::printf("mg4155_draft_lock_mcp_check: OK\n");
    return 0;
}
