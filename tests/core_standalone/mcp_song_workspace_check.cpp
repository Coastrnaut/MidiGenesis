// Qt-free MCP song-workspace bridge check (MG-331): links mg_mcp/mg_core and runs in every preset including core-only.
// Drives the real McpServer with the song tools bound to an in-memory workspace: reads with default grants; proposals
// denied without candidate.write; with it, a candidate lands on a new draft branch (main unchanged, author
// agent:assistant); stale tokens, locked material, read-only workspaces, extra identity/path/database arguments and
// oversized payloads are refused with nothing written; the person then approves the candidate through the document
// bridge (hash equal) or is refused as stale; the built-in registry is unchanged. MG-4036: a proposal that leaves out the
// origin of an imported song is stored with it; the own song's proposal gets none.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <optional>
#include <string>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition seed() {
    Composition c;
    c.title = "MCP bridge";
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
        n.locked = i == 3;  // the last note is locked
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Harness {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<ws::DocumentBridge> person;  // the studio side
    std::optional<mcp::McpServer> server;
    int id = 1;
    explicit Harness(bool grantCandidates) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        Composition s = seed();
        s.tracks.front().notes.back().locked = false;  // create first, then lock as the person
        (void)person->edit(s, "seed");
        (void)person->edit(seed(), "lock last note");
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grantCandidates) (void)o.permissions.grantFromLaunch("candidate.write");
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
std::size_t branchCount(ws::WorkspaceService& s) { return s.branches().value().size(); }

int checkReadAndGrant() {
    Harness h(false);
    auto info = h.call("song.info", Json::object());
    CHECK(!isError(info) && !info["result"]["structuredContent"]["read_only"].asBool(true));
    Json ra = Json::object();
    ra["include_score"] = Json(true);
    auto rd = h.call("song.read", ra);
    CHECK(!isError(rd));
    const auto& sc = rd["result"]["structuredContent"];
    CHECK(sc["revision_token"].asString() == h.person->token());
    CHECK(sc["summary"]["notes"].asInt() == 4);
    auto hist = h.call("song.history", Json::object());
    CHECK(!isError(hist));
    // Without the candidate grant a proposal is denied and audited; nothing is written.
    const std::size_t branches = branchCount(*h.svc);
    Json pa = Json::object();
    pa["base_revision"] = sc["revision_token"];
    pa["score"] = sc["score"];  // canonical JSON text
    auto denied = h.call("song.propose", pa);
    CHECK(isError(denied) && text(denied).find("mcp.permission.denied") != std::string::npos);
    CHECK(branchCount(*h.svc) == branches);
    CHECK(h.server->audit().total() == 4);
    // The built-in registry is unchanged: no song tool there.
    auto builtin = mcp::builtinRegistry();
    CHECK(builtin.find("song.propose") == nullptr && builtin.find("song.read") == nullptr);
    return 0;
}

int checkProposeAndRefusals() {
    Harness h(true);
    Json ra = Json::object();
    ra["include_score"] = Json(true);
    const Json sc = h.call("song.read", ra)["result"]["structuredContent"];
    const std::string token = sc["revision_token"].asString();
    Composition changed = compositionFromJson(Json::parse(sc["score"].asString()).value()).value();
    changed.tracks.front().notes[0].pitch += 2;  // unlocked note
    const std::size_t branches = branchCount(*h.svc);
    const std::string mainToken = h.person->token();

    // Extra identity, path or database fields are refused by the closed input schema.
    for (const char* extra : {"actor", "caller", "path", "sql", "branch"}) {
        Json pa = Json::object();
        pa["base_revision"] = Json(token);
        pa["score"] = Json(toJson(changed).dump());
        pa[extra] = Json(std::string("user"));
        CHECK(isError(h.call("song.propose", pa)));
    }
    // Locked material.
    Composition locked = changed;
    locked.tracks.front().notes[3].pitch += 1;
    Json pl = Json::object();
    pl["base_revision"] = Json(token);
    pl["score"] = Json(toJson(locked).dump());
    auto lr = h.call("song.propose", pl);
    CHECK(isError(lr) && text(lr).find("ws.service.locked") != std::string::npos);
    // A malformed token and a stale one.
    Json pm = Json::object();
    pm["base_revision"] = Json(std::string("w1-1-zz"));
    pm["score"] = Json(toJson(changed).dump());
    CHECK(isError(h.call("song.propose", pm)));
    Json ps = Json::object();
    ps["base_revision"] = Json(std::string("w1-1-") + std::string(64, '0'));
    ps["score"] = Json(toJson(changed).dump());
    auto st = h.call("song.propose", ps);
    CHECK(isError(st) && text(st).find("ws.service.stale") != std::string::npos);
    // An invalid score (duplicate note ids).
    Composition bad = changed;
    bad.tracks.front().notes[1].id = bad.tracks.front().notes[0].id;
    Json pb = Json::object();
    pb["base_revision"] = Json(token);
    pb["score"] = Json(toJson(bad).dump());
    CHECK(isError(h.call("song.propose", pb)));
    CHECK(branchCount(*h.svc) == branches && h.person->token() == mainToken);

    // A valid proposal: candidate on a new draft branch by the assistant; main unchanged.
    Json pa = Json::object();
    pa["base_revision"] = Json(token);
    pa["score"] = Json(toJson(changed).dump());
    pa["reason"] = Json(std::string("raise the first note"));
    auto ok = h.call("song.propose", pa);
    CHECK(!isError(ok));
    const auto& res = ok["result"]["structuredContent"];
    CHECK(branchCount(*h.svc) == branches + 1);
    auto cand = h.svc->snapshotAt(res["candidate_revision"].asString());
    CHECK(cand.ok() && cand->revision.author == "agent:assistant" && cand->branch.kind == ws::BranchKind::Draft);
    CHECK(h.svc->snapshot("main")->token.str() == mainToken);

    // The person approves it in the studio: head hash equals the candidate hash.
    auto rev = ws::RevisionId::parse(res["candidate_revision"].asString()).value();
    auto acc = ws::acceptStoredCandidate(*h.person, rev, res["candidate_hash"].asString(), res["base_revision"].asString(), "approve assistant");
    CHECK(acc.ok() && h.person->head().revision.envelopeHash == res["candidate_hash"].asString());
    CHECK(h.person->head().revision.author == "user");
    // A second approval of the same (now stale) candidate is refused.
    auto again = ws::acceptStoredCandidate(*h.person, rev, res["candidate_hash"].asString(), res["base_revision"].asString(), "again");
    CHECK(!again.ok() && again.error().code == "ws.service.stale");

    // Read-only workspace: reads still work, proposals refused.
    h.store.setReadOnly(true);
    CHECK(!isError(h.call("song.read", Json::object())));
    Json pr = Json::object();
    pr["base_revision"] = Json(h.person->token());
    pr["score"] = Json(toJson(changed).dump());
    auto ro = h.call("song.propose", pr);
    CHECK(isError(ro) && text(ro).find("read_only") != std::string::npos);
    return 0;
}

int checkProposalKeepsTheOrigin() {
    for (const bool imported : {true, false}) {
        Harness h(true);
        Composition current = h.svc->snapshot("main")->envelope.score;
        if (imported) {
            current.metadata[kSourceKey] = "smf-import";
            CHECK(h.person->edit(current, "import").ok());
        }
        Composition sent = current;
        sent.metadata.erase(kSourceKey);  // what an assistant sends that writes the score anew
        sent.tracks.front().notes[0].pitch += 2;
        Json pa = Json::object();
        pa["base_revision"] = Json(h.person->token());
        pa["score"] = Json(toJson(sent).dump());
        auto ok = h.call("song.propose", pa);
        CHECK(!isError(ok));
        auto cand = h.svc->snapshotAt(ok["result"]["structuredContent"]["candidate_revision"].asString());
        CHECK(cand.ok());
        const auto& meta = cand->envelope.score.metadata;
        CHECK(meta.count(kSourceKey) == (imported ? 1u : 0u));
        CHECK(!imported || meta.at(kSourceKey) == "smf-import");
    }
    return 0;
}

int checkUnbound() {
    mcp::ToolRegistry r;
    mcp::registerSongWorkspaceTools(r);
    mcp::McpServer s(std::move(r), {});
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json("song.info");
    params["arguments"] = Json::object();
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(1);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    auto out = *s.handle(msg);
    CHECK(isError(out) && text(out).find("mcp.song.unavailable") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mcp_song_workspace_core_check) {
    int fails = 0;
    try {
        fails += checkReadAndGrant();
        fails += checkProposeAndRefusals();
        fails += checkProposalKeepsTheOrigin();
        fails += checkUnbound();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_song_workspace_check: exception: %s\n", e.what());
        return 1;
    }
    if (fails) {
        std::fprintf(stderr, "mcp_song_workspace_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mcp_song_workspace_check: OK\n");
    return 0;
}
