// MG-1951 (specs/1951-mg-1951-mcp-and-role-tools-system-create): on revision 2026-07-28 the server/discover and
// tools/list results carry ttlMs and cacheScope (3600000, public; the song workspace host's list is private), and on
// 2025-11-25 they carry neither. Drives the real McpServer in process. Mode "hints-planted" runs the same oracle on the
// replies with the two fields removed and must be caught.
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

Json modernRequest(int id, const char* method) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(id);
    msg["method"] = Json(method);
    msg["params"] = std::move(params);
    return msg;
}

Json legacyToolsList(mcp::McpServer& s) {
    Json init = Json::object();
    init["jsonrpc"] = Json("2.0");
    init["id"] = Json(1);
    init["method"] = Json("initialize");
    Json p = Json::object();
    p["protocolVersion"] = Json(mcp::kLegacyRevision);
    p["capabilities"] = Json::object();
    Json ci = Json::object();
    ci["name"] = Json("check");
    ci["version"] = Json("1");
    p["clientInfo"] = ci;
    init["params"] = p;
    (void)s.handle(init);
    Json note = Json::object();
    note["jsonrpc"] = Json("2.0");
    note["method"] = Json("notifications/initialized");
    (void)s.handle(note);
    Json list = Json::object();
    list["jsonrpc"] = Json("2.0");
    list["id"] = Json(2);
    list["method"] = Json("tools/list");
    return *s.handle(list);
}

struct Replies {
    Json discover, tools, legacyTools, hostTools;
};

Replies collect() {
    Replies r;
    mcp::McpServer general(mcp::builtinRegistry());
    r.discover = *general.handle(modernRequest(1, "server/discover"));
    r.tools = *general.handle(modernRequest(2, "tools/list"));
    mcp::McpServer legacy(mcp::builtinRegistry());
    r.legacyTools = legacyToolsList(legacy);
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    mcp::ToolRegistry reg;
    mcp::registerSongWorkspaceTools(reg);
    mcp::ServerOptions o;
    o.songWorkspace = &svc;
    mcp::McpServer host(std::move(reg), std::move(o));
    r.hostTools = *host.handle(modernRequest(3, "tools/list"));
    return r;
}

std::string hints(const Json& reply, const char* what, std::int64_t ttl, const char* scope) {
    const Json& res = reply["result"];
    if (!res.isObject()) return std::string(what) + " has no result";
    if (!res.contains("ttlMs") || !res.contains("cacheScope")) return std::string(what) + " has no cache hints";
    if (res["ttlMs"].asInt() != ttl) return std::string(what) + " ttlMs " + std::to_string(res["ttlMs"].asInt());
    if (res["cacheScope"].asString() != scope) return std::string(what) + " cacheScope " + res["cacheScope"].asString();
    return {};
}

std::string oracle(const Replies& r) {
    // tools/list first: the acceptance's own failure ("tools/list has no cache hints").
    for (const std::string& e : {hints(r.tools, "tools/list", 3600000, "public"),
                                 hints(r.discover, "server/discover", 3600000, "public"),
                                 hints(r.hostTools, "song host tools/list", 3600000, "private")})
        if (!e.empty()) return e;
    const Json& lr = r.legacyTools["result"];
    if (!lr.isObject() || !lr.contains("tools")) return "legacy tools/list has no tools";
    if (lr.contains("ttlMs") || lr.contains("cacheScope")) return "legacy tools/list carries cache hints";
    return {};
}

void strip(Json& reply) {
    Json res = reply["result"];
    Json kept = Json::object();
    for (const auto& [k, v] : res.asObject())
        if (k != "ttlMs" && k != "cacheScope") kept[k] = v;
    reply["result"] = kept;
}
}  // namespace

MG_TEST_MAIN_ARGS(discovery_cache_hints_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    Replies r = collect();
    if (mode == "hints") {
        const std::string broken = oracle(r);
        if (!broken.empty()) {
            std::printf("discovery_cache_hints_check: FAIL %s\n", broken.c_str());
            return 1;
        }
        std::printf("discovery_cache_hints_check: OK hints (discover and tools/list carry ttlMs and cacheScope; legacy none)\n");
        return 0;
    }
    if (mode == "hints-planted") {
        strip(r.discover);
        strip(r.tools);
        strip(r.hostTools);
        const std::string broken = oracle(r);
        if (broken.empty()) {
            std::printf("discovery_cache_hints_check: FAIL the planted replies without hints passed the oracle\n");
            return 1;
        }
        std::printf("discovery_cache_hints_check: OK planted (hints-planted caught: %s)\n", broken.c_str());
        return 0;
    }
    std::printf("discovery_cache_hints_check: FAIL unknown mode '%s'\n", mode.c_str());
    return 2;
}
