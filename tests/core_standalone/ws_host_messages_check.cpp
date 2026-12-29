// MG-1713 (specs/1713-mg-1713-mcp-and-role-tools-operator-present): messages of the song workspace host, Qt-free through
// the real McpServer with the song tools and the host's options.
//   error-once           a failing tool call states its message once (no repeated "(root): message" line); an
//                        invalid-arguments call keeps its lead line and one line per issue.
//   refusal-hint         song.propose without the grant is refused naming --grant-propose and candidate.write.
//   refusal-hint-planted the host without its hint (the general sentence) must be caught by the same oracle.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/song_workspace.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace {
using namespace mg;
namespace mcp = mg::mcp;

struct Host {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<mcp::McpServer> server;
    int id = 1;
    Host(bool grantPropose, bool hint) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grantPropose) (void)o.permissions.grantFromLaunch("candidate.write");
        if (hint) o.permissionHint = mcp::songHostPermissionHint();
        server.emplace(std::move(r), std::move(o));
    }
    std::string callText(const char* tool, Json arguments) {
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
        const Json r = *server->handle(msg);
        if (r.contains("error")) return "ERROR " + r["error"]["message"].asString();
        if (!r["result"]["isError"].asBool(false)) return "OK";
        return r["result"]["content"].asArray()[0]["text"].asString();
    }
};

std::size_t count(const std::string& hay, const std::string& needle) {
    std::size_t n = 0;
    for (auto p = hay.find(needle); p != std::string::npos; p = hay.find(needle, p + needle.size())) ++n;
    return n;
}

int fail(const std::string& why) {
    std::printf("ws_host_messages_check: FAIL %s\n", why.c_str());
    return 1;
}

int errorOnce() {
    Host h(true, true);
    // A tool error from one message: a stale base revision for song.propose.
    Json pa = Json::object();
    pa["base_revision"] = Json(std::string("rev_00000000-0000-0000-0000-000000000000"));
    pa["score"] = Json(std::string("{}"));
    const std::string t = h.callText("song.propose", pa);
    if (t == "OK" || t.rfind("ERROR ", 0) == 0) return fail("song.propose with a stale base did not return a tool error: " + t);
    const std::string first = t.substr(0, t.find('\n'));
    if (first.empty() || count(t, first) != 1)
        return fail("the tool error message appears " + std::to_string(count(t, first)) + " times: " + t.substr(0, 300));
    if (t.find("(root): ") != std::string::npos) return fail("the tool error repeats the message as a (root) line: " + t);
    // The path clause: the field path follows on its own line, without the message; the issue keeps both.
    const mcp::ToolOutcome placed = mcp::errorOutcome("the strategy is unknown", "/strategy");
    if (!placed.isError || placed.text != "the strategy is unknown\n/strategy") return fail("the path is not on its own line: " + placed.text);
    if (mcp::errorOutcome("the strategy is unknown").text != "the strategy is unknown") return fail("a message without a path gained a line");
    // Invalid arguments: lead line plus one line per issue (unchanged).
    Json bad = Json::object();
    bad["base_revision"] = Json(42);
    const std::string v = h.callText("song.propose", bad);
    if (v.find("mcp.tool.invalid_arguments") == std::string::npos || v.find('\n') == std::string::npos)
        return fail("invalid arguments lost the lead line or the issue lines: " + v.substr(0, 300));
    std::printf("ws_host_messages_check: OK error-once (one message, issue lines kept)\n");
    return 0;
}

std::string hintOracle(bool hint) {
    Host h(false, hint);
    const std::string t = h.callText("song.propose", Json::object());
    if (t.find("mcp.permission.denied") == std::string::npos) return "song.propose was not refused: " + t.substr(0, 200);
    if (t.find("candidate.write") == std::string::npos) return "the refusal does not name candidate.write";
    if (t.find("--grant-propose") == std::string::npos) return "the refusal does not name --grant-propose";
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(ws_host_messages_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "error-once") return errorOnce();
    if (mode == "refusal-hint") {
        const std::string broken = hintOracle(true);
        if (!broken.empty()) return fail(broken);
        std::printf("ws_host_messages_check: OK refusal-hint (names --grant-propose and candidate.write)\n");
        return 0;
    }
    if (mode == "refusal-hint-planted") {
        const std::string broken = hintOracle(false);
        if (broken.empty()) return fail("the planted host without its hint passed the oracle");
        std::printf("ws_host_messages_check: OK planted (refusal-hint-planted caught: %s)\n", broken.c_str());
        return 0;
    }
    std::printf("ws_host_messages_check: FAIL unknown mode '%s'\n", mode.c_str());
    return 2;
}
