// MG-1349: the list of critic and critique schemas that a send path can hand to a provider (Qt-free, offline).
// Read-only: the entries are built by the real builders (the critic diff request, the critique tools and the published
// critique report schema); nothing is sent and no tool handler is called. The test
// backlog.cap_0063.ac01_keep_critic_schema_within_provider_l runs every sent entry through the provider-limit check
// (ai::checkProviderSchema); see specs/1349-mg-1349-privacy-provider-critique-report-system-persist.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/json.h"

namespace mg::orch {

struct CriticSchemaEntry {
    std::string name;  // critic.mgl_diff | critique.tool.<tool name> | critique.report.v1 (unique)
    std::string role;  // reply | tool_input
    bool sent = true;  // false: validation-only (never handed to a provider)
    Json schema;
};

// Order: critic.mgl_diff, the critique tools in the order critiqueClientTools returns them, critique.report.v1.
std::vector<CriticSchemaEntry> criticProviderSchemas();

// One "<name>:<path>: <reason>" per problem that `step` reports for every sent entry; validation-only entries are
// skipped. With step = ai::checkProviderSchema the list of the product must give none.
std::vector<std::string> criticSchemaFindings(const std::vector<CriticSchemaEntry>& entries,
                                              const std::function<ai::ProviderSchemaReport(const Json&)>& step);

}  // namespace mg::orch
