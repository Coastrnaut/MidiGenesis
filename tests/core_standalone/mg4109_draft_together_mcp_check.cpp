// MG-4109 AC-2 on the assistant's way: MCP song.propose with a storage failure planted at the write returns an error and
// leaves the branch and event counts as they were (today's order left a draft branch and its branch.created event); the same
// score afterwards is stored as a candidate on one new draft branch with two records (branch.created, revision.committed).
// Links mg_mcp (and through it only mg_core). No provider, no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 960;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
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

struct Counts {
    std::size_t branches = 0, events = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(ws::WorkspaceService& svc, ws::WorkspaceStore& store) {
    Counts c;
    if (auto b = svc.branches(); b.ok()) c.branches = b->size();
    if (auto rd = store.read(); rd.ok())
        if (auto e = rd.value()->events(1'000'000); e.ok()) c.events = e->size();
    return c;
}

int checkMcpDoor() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    {
        auto head = svc.snapshot("main").take();
        ws::ChangeRequest r;
        r.branch = "main";
        r.baseToken = head.token.str();
        r.proposed = ws::envelopeFromScore(song()).value();
        r.kind = ws::ChangeKind::ManualEdit;
        r.reason = "fixture";
        CHECK(svc.commit(r, ws::Actor::user()).ok());
    }
    mcp::ToolRegistry r;
    mcp::registerSongWorkspaceTools(r);
    mcp::ServerOptions o;
    o.songWorkspace = &svc;
    (void)o.permissions.grant("candidate.write");
    mcp::McpServer server(std::move(r), std::move(o));

    const auto head = svc.snapshot("main").take();
    Composition changed = head.envelope.score;
    changed.tracks[0].notes[1].pitch += 2;
    Json args = Json::object();
    args["base_revision"] = Json(head.token.str());
    args["score"] = Json(toJson(changed).dump());
    args["reason"] = Json("raise the second note");

    const Counts before = counts(svc, store);
    store.failNextCommitForTest();
    const Json failed = call(server, 1, "song.propose", args);
    CHECK(isError(failed));
    const std::string text = failed.dump();
    CHECK(text.find("ws.store") != std::string::npos);
    CHECK(counts(svc, store) == before);
    std::printf("AC-2 MCP song.propose with a planted store failure: refused, counts unchanged\n");

    const Json stored = call(server, 2, "song.propose", args);
    if (isError(stored)) std::fprintf(stderr, "song.propose refused: %s\n", stored.dump().c_str());
    CHECK(!isError(stored));
    const Json& sc = stored["result"]["structuredContent"];
    const Counts after = counts(svc, store);
    CHECK(after.branches == before.branches + 1 && after.events == before.events + 2);
    auto snap = svc.snapshot(sc["candidate_branch"].asString());
    CHECK(snap.ok() && snap->revision.id.str() == sc["candidate_revision"].asString());
    std::printf("MCP song.propose stored the candidate on %s with its first version\n", sc["candidate_branch"].asString().c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4109_draft_together_mcp_check) {
    if (checkMcpDoor()) return 1;
    std::printf("mg4109_draft_together_mcp_check: OK\n");
    return 0;
}
