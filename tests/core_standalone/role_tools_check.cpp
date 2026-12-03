// MG-361 Qt-free check: per-role MCP tool sets validate against the in-app registry (built-in + song-workspace tools),
// stay within the strict-mode limits and offer no inadmissible tool; a role context builds from the base revision of a
// session task. Links mg_mcp/mg_core only and runs in every preset, including the core-only one. No provider is called.
#include "mg_test_main.h"
#include <cstdio>

#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role_context.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
}  // namespace

MG_TEST_MAIN(role_tools_check) {
    using namespace mg;
    using namespace mg::orch;

    const auto registry = mcp::inAppRegistry();
    const auto issues = mcp::validateRoleToolSets(registry);
    for (const auto& i : issues) std::printf("issue %s %s %s: %s\n", i.role.c_str(), i.tool.c_str(), i.code.c_str(), i.message.c_str());
    check(issues.empty(), "all 20 role tool sets validate");
    check(roleToolSets().size() == 20, "20 role sets");
    std::size_t total = 0;
    for (const auto& s : roleToolSets()) {
        check(s.tools.size() <= kMaxRoleTools, "at most 16 tools per role");
        total += s.tools.size();
    }
    check(total > 0, "some roles have tools");
    check(roleToolSet("coordinator")->tools.empty(), "offline-only role has no tools");

    ws::MemoryWorkspaceStore store;
    auto workspace = ws::WorkspaceService::create(store, "role tools check");
    check(workspace.ok(), "workspace");
    if (workspace.ok()) {
        SessionService sessions(store);
        DurableSessionConfig cfg;
        cfg.branch = "main";
        auto session = sessions.create(cfg, planSongDag({{"a", 1, 4}}).value(), TaskActor::user());
        check(session.ok(), "session");
        if (session.ok()) {
            auto ctx = buildTaskContextFor(workspace.value(), *session.value().task("harmony@song"));
            check(ctx.ok() && ctx.value().hash.size() == 64 && ctx.value().tools == roleToolNames("harmony_specialist"), "context builds");
            mcp::RoleToolRun run;
            auto tools = mcp::buildRoleClientTools(registry, "harmony_specialist", workspace.value(), run);
            check(tools.ok() && tools.value().size() == roleToolEntries("harmony_specialist", ToolBinding::Workspace).size(), "client tools built");  // MG-611: workspace binding
        }
    }

    if (failures) return 1;
    std::printf("role_tools_check: OK\n");
    return 0;
}
