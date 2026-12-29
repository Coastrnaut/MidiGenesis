// MG-1367 AC-2, the tools a role offers to a model: for each of the role profiles, in the workspace binding and with either
// content scope, no description or input schema holds the whole words "elapsed", "remaining" or "allowance". The one tool
// whose description does say "calls remaining" (workspace.quota, for an outside MCP client) is offered to no role.
// Qt-free; an in-memory song, no provider and nothing sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/timing_terms.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;

MG_TEST_MAIN(mg1367_role_tools_timing_check) {
    ws::MemoryWorkspaceStore store;
    auto song = ws::WorkspaceService::create(store, "Role tools");
    if (!song.ok()) return std::printf("no song\n"), 1;
    const auto registry = mcp::inAppRegistry();
    std::size_t offered = 0, found = 0;
    bool sawQuota = false;
    for (const auto& role : orch::builtinRoleProfiles())
        for (const auto scope : {orch::ContentScope::LiteralNotes, orch::ContentScope::StatisticsOnly}) {
            mcp::RoleToolRun run;
            auto tools = mcp::buildRoleClientTools(registry, role.id, song.value(), run, scope);
            if (!tools.ok()) return std::printf("%s: %s\n", role.id.c_str(), tools.error().message.c_str()), 1;
            ai::StructuredRequest request;
            request.turns = {{"user", "Look at the song.", {}, {}}};
            request = ai::toolLoopRequest(std::move(request), tools.value());
            offered += request.tools.size();
            for (const auto& t : request.tools) sawQuota = sawQuota || t.name == "workspace_quota";
            for (const auto& m : ai::findTimingTerms(request)) {
                std::printf("%s: %s at %s\n", role.id.c_str(), m.word.c_str(), m.place.c_str());
                ++found;
            }
        }
    if (offered == 0 || found > 0 || sawQuota) return std::printf("offered %zu, found %zu, quota tool offered: %d\n", offered, found, sawQuota), 1;
    std::printf("mg1367_role_tools_timing_check: OK (%zu offered tools, 0 timing words)\n", offered);
    return 0;
}
