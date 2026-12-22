// MG-2366 (extends MG-196): the MCP server sends a resource only when it lists it, and resources need only a read-only grant.
//   resource_grant_check   backlog.r8_093.ac01. In-process servers (Qt-free, no network, no provider):
//     - catalog.read withdrawn: resources/list is empty; every fixed resource read is refused (mcp.permission.denied);
//       granted (default): the 4 fixed resources are listed and each listed one reads with content;
//     - score.read withdrawn: the project-summary template is not listed and an opened project's summary is refused;
//     - a session restricted to workspace.session only: its project summary is refused (the MG-196 restriction holds);
//     - for every policy tried, the listed fixed URIs equal the readable fixed URIs; an unknown URI is plain not-found;
//     - the default-policy lists equal the no-argument lists (the MG-197 bytes);
//     - every entry declares exactly one capability, catalog.read or score.read, never a writing capability.
//   The same list assertions are then fed the MG-196 reply (the unfiltered list, a planted revert): they must fail.
//   Prints "resource_grant_check: OK" only when the real lists pass and the planted list is caught.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "mcp_workspace_fixture.h"
#include "midigenesis/mcp/permissions.h"
#include "midigenesis/mcp/protocol.h"
#include "midigenesis/mcp/resources.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"

using mg::Json;
namespace mcp = mg::mcp;

namespace {

int failures = 0;
bool expectingFailure = false;  // planted run: failures are counted, printed as "planted" (expected)
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("resource_grant_check: %s %s\n", expectingFailure ? "planted (expected)" : "FAIL", what.c_str());
}

Json request(const char* method, Json params, int id) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    params["_meta"] = std::move(meta);
    return mgtest::args({{"jsonrpc", Json("2.0")}, {"id", Json(id)}, {"method", Json(method)}, {"params", std::move(params)}});
}

struct Client {
    mcp::McpServer server;
    int next = 1;
    Client(mgtest::McpWorkspaceFixture& f, mcp::PermissionPolicy policy)
        : server(mcp::builtinRegistry(), [&] {
              mcp::ServerOptions o;
              o.workspace = f.ws();
              o.permissions = std::move(policy);
              return o;
          }()) {}
    Json call(const char* method, Json params = Json::object()) { return *server.handle(request(method, std::move(params), next++)); }
    Json read(const std::string& uri) { return call("resources/read", mgtest::args({{"uri", Json(uri)}})); }
};

std::set<std::string> uris(const Json& list, const char* key) {
    std::set<std::string> out;
    if (!list.isArray()) return out;
    for (const auto& e : list.asArray()) out.insert(e[key].asString());
    return out;
}

bool hasContent(const Json& r) { return r.contains("result") && r["result"]["contents"].isArray() && !r["result"]["contents"].asArray().empty(); }
bool denied(const Json& r) { return r.contains("error") && r["error"]["data"]["reason"].asString() == "mcp.permission.denied" && !r.contains("result"); }
bool plainNotFound(const Json& r) { return r.contains("error") && !r["error"]["data"].contains("reason"); }

// The list assertions. `listed` is what the server offered; `client` reads every fixed resource to compare.
void listAssertions(const std::string& label, const Json& listed, bool catalogGranted, Client& client) {
    std::set<std::string> fixed;
    for (const auto& r : mcp::staticResources()) fixed.insert(r.uri);
    const auto offered = uris(listed, "uri");
    std::set<std::string> readable;
    for (const auto& u : fixed) {
        const Json r = client.read(u);
        if (hasContent(r)) readable.insert(u);
        else check(denied(r), label + ": refused read of " + u + " carries mcp.permission.denied");
    }
    check(offered == readable, label + ": listed fixed resources equal readable ones (" + std::to_string(offered.size()) + " listed, " +
                                   std::to_string(readable.size()) + " readable)");
    check(offered.size() == (catalogGranted ? fixed.size() : 0u), label + ": list size follows catalog.read");
}

void tableWalk() {
    const std::set<std::string> readSet{"catalog.read", "score.read"};
    const std::set<std::string> writing{"candidate.write", "export.render", "project.mutate"};
    int entries = 0;
    for (const auto& r : mcp::staticResources()) {
        ++entries;
        check(readSet.count(r.capability) == 1, "resource " + r.uri + " declares one read capability (got '" + r.capability + "')");
        check(writing.count(r.capability) == 0, "resource " + r.uri + " declares no writing capability");
    }
    ++entries;
    check(readSet.count(mcp::kSummaryTemplateCapability) == 1, "the project-summary template declares one read capability");
    for (const auto& c : readSet) {
        bool isDefault = false;
        for (const auto& d : mcp::defaultGrants()) isDefault = isDefault || d == c;
        check(isDefault, c + " is a default (read-only) grant");
    }
    check(entries == 5, "5 resource entries walked");
}

}  // namespace

MG_TEST_MAIN(resource_grant_check) {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto opened = f.open("a.mgl");
    const std::string summary = "midigenesis://session/" + opened.session + "/project/" + opened.project + "/summary";

    tableWalk();

    // Default policy: everything offered, the MG-197 bytes.
    {
        Client c(f, mcp::PermissionPolicy{});
        const Json list = c.call("resources/list")["result"]["resources"];
        check(list.dump() == mcp::resourceListJson().dump(), "default resources/list equals the MG-197 list");
        const Json templates = c.call("resources/templates/list")["result"]["resourceTemplates"];
        check(templates.dump() == mcp::resourceTemplateListJson().dump() && templates.asArray().size() == 1, "default template list unchanged");
        listAssertions("default", list, true, c);
        check(hasContent(c.read(summary)), "default: the opened project's summary reads");
        check(plainNotFound(c.read("midigenesis://guide/unknown/v1")), "unknown URI is plain not-found");
        check(plainNotFound(c.read("midigenesis://" + std::string(600, 'a'))), "over-long URI is plain not-found");
    }
    // catalog.read withdrawn by the embedding application.
    mcp::PermissionPolicy noCatalog;
    noCatalog.revoke("catalog.read");
    {
        Client c(f, noCatalog);
        const Json list = c.call("resources/list")["result"]["resources"];
        listAssertions("catalog.read withdrawn", list, false, c);
        check(c.call("resources/templates/list")["result"]["resourceTemplates"].asArray().size() == 1, "catalog.read withdrawn: template still listed");
        // Planted fault: the MG-196 reply (the unfiltered list) fed to the same assertions must fail.
        const int before = failures;
        expectingFailure = true;
        listAssertions("planted MG-196 list", mcp::resourceListJson(), false, c);
        const bool caught = failures > before;
        failures = before;
        expectingFailure = false;
        check(caught, "the planted MG-196 (unfiltered) list is caught");
        std::printf("resource_grant_check: planted MG-196 list %s\n", caught ? "caught" : "NOT caught");
    }
    // score.read withdrawn.
    mcp::PermissionPolicy noScore;
    noScore.revoke("score.read");
    {
        Client c(f, noScore);
        check(c.call("resources/templates/list")["result"]["resourceTemplates"].asArray().empty(), "score.read withdrawn: template not listed");
        check(denied(c.read(summary)), "score.read withdrawn: summary refused with mcp.permission.denied");
        listAssertions("score.read withdrawn", c.call("resources/list")["result"]["resources"], true, c);
    }
    // Session restricted without score.read (server grants it).
    {
        f.ws()->session(opened.session)->restriction = std::set<std::string, std::less<>>{"workspace.session"};
        Client c(f, mcp::PermissionPolicy{});
        check(denied(c.read(summary)), "restricted session without score.read: summary refused");
        f.ws()->session(opened.session)->restriction.reset();
        check(hasContent(c.read(summary)), "restriction lifted: summary reads again");
    }

    if (failures) {
        std::printf("resource_grant_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("resource_grant_check: OK (4 fixed resources and 1 template gated by read-only grants; planted list caught)\n");
    return 0;
}
