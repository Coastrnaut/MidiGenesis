// MG-1349: the critic and critique schemas a send path can hand to a provider. See
// include/midigenesis/orchestration/critic_schemas.h.
#include "midigenesis/orchestration/critic_schemas.h"

#include "midigenesis/core/score.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/orchestration/durable_critique.h"
#include "midigenesis/orchestration/prompt_kit.h"

namespace mg::orch {

std::vector<CriticSchemaEntry> criticProviderSchemas() {
    std::vector<CriticSchemaEntry> out;
    // The reply schema of the critic diff request (independent_critic.cpp sends it). The schema does not depend on the
    // placeholder plan, revision and model given here; the request is built, never sent.
    const ai::StructuredRequest diff = criticDiffRequest("TRACK A", "rev-0", {}, {}, "m", 1);
    out.push_back(CriticSchemaEntry{"critic.mgl_diff", "reply", true, diff.outputSchema.value_or(Json())});
    // The input schemas of the critique tools as the full-song workflow offers them. The handlers are never called.
    static const Composition kEmpty;
    for (const auto& t : critiqueClientTools(CritiqueToolContext{&kEmpty, nullptr}))
        out.push_back(CriticSchemaEntry{"critique.tool." + t.definition.name, "tool_input", true, t.definition.inputSchema});
    // The published critique report schema checks stored reports only; it is never handed to a provider.
    out.push_back(CriticSchemaEntry{"critique.report.v1", "reply", false, evo::critiqueJsonSchema()});
    return out;
}

std::vector<std::string> criticSchemaFindings(const std::vector<CriticSchemaEntry>& entries,
                                              const std::function<ai::ProviderSchemaReport(const Json&)>& step) {
    std::vector<std::string> out;
    for (const auto& e : entries) {
        if (!e.sent) continue;
        for (const auto& problem : step(e.schema).problems) out.push_back(e.name + ":" + problem);
    }
    return out;
}

}  // namespace mg::orch
