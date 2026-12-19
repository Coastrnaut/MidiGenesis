// MG-2057 (mcp.score_reader_draft): the MCP song reader reads draft branches through the shared `snapshot.read` handler,
// the one the command-line song route reaches with `studio do snapshot.read`. A candidate's draft branch (made by
// song.propose) is read over MCP and through the shared command with the command-line actor: both give the draft's
// branch, revision, token, plan state and canonical score; main and every other head stay unchanged; an unknown branch
// gets one error code on both routes; a read-only workspace still reads. A planted reader that ignores the branch and
// reads main fails the draft assertion. Qt-free, offline, in memory.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
namespace mcp = mg::mcp;

Composition seed() {
    Composition c;
    c.title = "Draft reader";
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
    Harness() {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        person.emplace(ws::DocumentBridge::attach(*svc).take());
        (void)person->edit(seed(), "seed");
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        (void)o.permissions.grantFromLaunch("candidate.write");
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
    // The command-line song route: the shared command entry point with the command-line actor (as `studio do`).
    Json cli(const std::string& branch) {
        Json p = Json::object();
        p["branch"] = Json(branch);
        return ws::executeCommand(*svc, ws::makeCommand("snapshot.read", std::move(p)), ws::hostActor(ws::Host::Cli));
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

Json readArgs(const std::string& branch) {
    Json a = Json::object();
    if (!branch.empty()) a["branch"] = Json(branch);
    a["include_score"] = Json(true);
    return a;
}

// The draft made the product way: song.propose of main with one added Lead note and one changed pitch.
std::string proposeDraft(Harness& h) {
    const Json sc = h.call("song.read", readArgs(""))["result"]["structuredContent"];
    Composition changed = compositionFromJson(Json::parse(sc["score"].asString()).value()).value();
    changed.tracks.front().notes[0].pitch += 2;
    Note extra;
    extra.id = changed.allocateId();
    extra.start = 4 * 480;
    extra.duration = 480;
    extra.pitch = 67;
    changed.tracks.front().notes.push_back(extra);
    Json pa = Json::object();
    pa["base_revision"] = sc["revision_token"];
    pa["score"] = Json(toJson(changed).dump());
    pa["reason"] = Json(std::string("add a fifth note"));
    const Json res = h.call("song.propose", pa);
    if (isError(res)) return {};
    return res["result"]["structuredContent"]["candidate_branch"].asString();
}

// User Story 1 (FR-002, FR-006, SC-001) for a reader answer `sc` of the draft.
int draftAnswerIsDraft(const Json& sc, const std::string& draft) {
    CHECK(sc["branch"].asString() == draft);
    CHECK(sc["summary"]["notes"].asInt() == 5);
    const Composition got = compositionFromJson(Json::parse(sc["score"].asString()).value()).value();
    CHECK(got.tracks.size() == 1 && got.tracks.front().notes.size() == 5);
    CHECK(got.tracks.front().notes.front().pitch == 62 && got.tracks.front().notes.back().pitch == 67);
    return 0;
}

int checkDraftRead() {
    Harness h;
    const std::string draft = proposeDraft(h);
    CHECK(!draft.empty() && draft != "main");
    const auto before = h.heads();
    auto rd = h.call("song.read", readArgs(draft));
    CHECK(!isError(rd));
    const Json& sc = rd["result"]["structuredContent"];
    if (draftAnswerIsDraft(sc, draft)) return 1;
    CHECK(sc["revision"].asString() == before.at(draft));
    // The default read is main, unchanged.
    auto rm = h.call("song.read", readArgs(""));
    CHECK(!isError(rm));
    CHECK(rm["result"]["structuredContent"]["branch"].asString() == "main");
    CHECK(rm["result"]["structuredContent"]["summary"]["notes"].asInt() == 4);
    CHECK(rm["result"]["structuredContent"]["revision"].asString() == before.at("main"));
    // song.history on the draft lists the draft head first.
    Json ha = Json::object();
    ha["branch"] = Json(draft);
    auto hist = h.call("song.history", ha);
    CHECK(!isError(hist));
    const Json& revs = hist["result"]["structuredContent"]["history"]["revisions"];
    CHECK(revs.isArray() && revs.size() >= 1 && revs.asArray()[0]["id"].asString() == before.at(draft));
    CHECK(h.heads() == before);  // reads never write
    return 0;
}

// User Story 2 (FR-004, FR-005, SC-002, SC-003, read-only edge case).
int routesAgree(Harness& h, const std::string& branch) {
    const Json m = h.call("song.read", readArgs(branch))["result"]["structuredContent"];
    const Json c = h.cli(branch);
    CHECK(c["ok"].asBool(false));
    const Json& r = c["result"];
    CHECK(m["branch"].asString() == r["branch"]["name"].asString());
    CHECK(m["revision"].asString() == r["revision"].asString());
    CHECK(m["revision_token"].asString() == r["token"].asString());
    CHECK(m["plan_state"].asString() == r["planState"].asString());
    CHECK(m["score"].asString() == r["score"].dump());
    return 0;
}

int checkRoutesAgree() {
    Harness h;
    const std::string draft = proposeDraft(h);
    CHECK(!draft.empty());
    const auto before = h.heads();
    if (routesAgree(h, draft) || routesAgree(h, "main")) return 1;
    // An unknown branch: one error code on both routes, nothing written.
    auto bad = h.call("song.read", readArgs("no-such-branch"));
    CHECK(isError(bad));
    const Json c = h.cli("no-such-branch");
    CHECK(!c["ok"].asBool(true));
    const std::string code = c["error"]["code"].asString();
    CHECK(!code.empty() && text(bad).find(code) != std::string::npos);
    CHECK(h.heads() == before);
    // A read-only workspace still reads, with the same answer on both routes.
    h.store.setReadOnly(true);
    if (routesAgree(h, draft)) return 1;
    CHECK(h.heads() == before);
    return 0;
}

// Planted: a reader that ignores the branch and reads main (the ledger's fail text) must fail the draft assertion.
int checkPlantedMainOnlyReader() {
    Harness h;
    const std::string draft = proposeDraft(h);
    CHECK(!draft.empty());
    Json planted = h.call("song.read", readArgs(""))["result"]["structuredContent"];  // main, whatever was asked
    planted["branch"] = Json(draft);  // even when it claims the asked name
    std::fprintf(stderr, "planted main-only reader (expected CHECK failure below):\n");
    CHECK(draftAnswerIsDraft(planted, draft) != 0);
    return 0;
}

}  // namespace

MG_TEST_MAIN(mcp_score_reader_draft_core_check) {
    int fails = 0;
    try {
        fails += checkDraftRead();
        fails += checkRoutesAgree();
        fails += checkPlantedMainOnlyReader();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mcp_score_reader_draft_check: exception: %s\n", e.what());
        return 1;
    }
    if (fails) {
        std::fprintf(stderr, "mcp_score_reader_draft_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mcp_score_reader_draft_check: OK\n");
    return 0;
}
