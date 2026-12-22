// MG-1711 (specs/1711-mg-1711-mcp-and-role-tools-operator-interact): the song workspace host lists only the tools the
// launch grants let the assistant use. Drives the real McpServer with the song tools registered and the host's listing
// rule (songHostUnlistedTools): without the propose grant tools/list holds song.info, song.read and song.history but not
// song.propose or song.compose_draft; with the grant both are listed; an ungranted song.propose call is still refused
// naming candidate.write. Mode "hide-planted" skips the listing rule and must be caught by the same oracle.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <set>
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
    Host(bool grantPropose, bool applyRule) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mcp::ToolRegistry r;
        mcp::registerSongWorkspaceTools(r);
        mcp::ServerOptions o;
        o.songWorkspace = &*svc;
        if (grantPropose) (void)o.permissions.grantFromLaunch("candidate.write");
        if (applyRule) o.unlistedTools = mcp::songHostUnlistedTools(grantPropose);
        server.emplace(std::move(r), std::move(o));
    }
    Json request(const char* method, Json params) {
        Json meta = Json::object();
        meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
        meta[mcp::kMetaClientCapabilities] = Json::object();
        params["_meta"] = meta;
        Json msg = Json::object();
        msg["jsonrpc"] = Json("2.0");
        msg["id"] = Json(id++);
        msg["method"] = Json(method);
        msg["params"] = std::move(params);
        return *server->handle(msg);
    }
    std::set<std::string> listed() {
        std::set<std::string> names;
        const Json r = request("tools/list", Json::object());
        for (const auto& t : r["result"]["tools"].asArray()) names.insert(t["name"].asString());
        return names;
    }
};

// Returns an empty string when the host behaves as the contract says, else the first broken expectation.
std::string oracle(bool applyRule) {
    Host bare(false, applyRule);
    const auto names = bare.listed();
    for (const char* n : {"song.info", "song.read", "song.history"})
        if (!names.count(n)) return std::string(n) + " not listed without the grant";
    for (const char* n : {"song.propose", "song.compose_draft"})
        if (names.count(n)) return std::string(n) + " listed without the propose grant";
    Json args = Json::object();
    args["name"] = Json("song.propose");
    args["arguments"] = Json::object();
    const Json call = bare.request("tools/call", args);
    const std::string text = call.contains("error") ? call["error"]["message"].asString()
                                                    : call["result"]["content"].asArray()[0]["text"].asString();
    if (text.find("mcp.permission.denied") == std::string::npos || text.find("candidate.write") == std::string::npos)
        return "ungranted song.propose call not refused naming candidate.write: " + text.substr(0, 200);
    Host granted(true, applyRule);
    const auto g = granted.listed();
    for (const char* n : {"song.propose", "song.compose_draft"})
        if (!g.count(n)) return std::string(n) + " not listed with the propose grant";
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(ws_host_listing_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "hide") {
        const std::string broken = oracle(true);
        if (!broken.empty()) {
            std::printf("ws_host_listing_check: FAIL %s\n", broken.c_str());
            return 1;
        }
        std::printf("ws_host_listing_check: OK hide (propose tools unlisted without the grant, listed with it)\n");
        return 0;
    }
    if (mode == "hide-planted") {
        const std::string broken = oracle(false);
        if (broken.empty()) {
            std::printf("ws_host_listing_check: FAIL the planted listing (hide step skipped) passed the oracle\n");
            return 1;
        }
        std::printf("ws_host_listing_check: OK planted (hide-planted caught: %s)\n", broken.c_str());
        return 0;
    }
    std::printf("ws_host_listing_check: FAIL unknown mode '%s' (hide or hide-planted)\n", mode.c_str());
    return 2;
}
