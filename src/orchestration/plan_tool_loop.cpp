// MG-1953 plan tool loop. See include/midigenesis/orchestration/plan_tool_loop.h.
#include "midigenesis/orchestration/plan_tool_loop.h"

#include <memory>

#include "midigenesis/mgl/editor.h"

namespace mg::orch {

PlanCheckOutcome checkPlanForLoop(const std::string& source) {
    PlanCheckOutcome o;
    // The strict schema cannot carry length bounds (constrained decoding has no minLength/maxLength), so they are here.
    if (source.empty() || source.size() > kPlanCheckMaxBytes) {
        o.messages.push_back(std::string("line 0: ") + (source.empty() ? "mgl.plan_empty: the plan is empty"
                                                                         : "mgl.plan_too_large: the plan is over 262144 bytes"));
        return o;
    }
    const mgl::PlanCheck c = mgl::checkPlan(source);
    o.valid = c.ok();
    for (const auto& d : c.diagnostics)
        o.messages.push_back("line " + std::to_string(d.location.line) + ": " + d.code + ": " + d.message);
    return o;
}

namespace {
std::string resultText(const PlanCheckOutcome& o) {
    std::string t = o.valid ? std::string("valid") : "invalid (" + std::to_string(o.messages.size()) + " messages)";
    for (const auto& m : o.messages) t += "\n" + m;
    return t;
}
}  // namespace

ai::ClientTool planCheckClientTool() {
    ai::ClientTool t;
    t.definition.name = kPlanCheckTool;
    t.definition.description = "Checks an MGL plan with the checks of `midigenesis mgl validate`. Answers 'valid' or 'invalid' "
                               "and one line per finding: 'line <n>: <rule>: <message>'. Reads no files and changes nothing.";
    t.definition.inputSchema = Json::parse(R"js({"type":"object","additionalProperties":false,"required":["source"],
        "properties":{"source":{"type":"string","description":"the whole MGL plan text (1..262144 bytes)"}}})js").value();
    t.definition.strict = true;
    t.handler = [](const Json& input) {
        const PlanCheckOutcome o = checkPlanForLoop(input["source"].asString());
        return ai::ToolOutcome{true, resultText(o)};
    };
    t.identity.source = "harness";
    t.identity.handlerEntry = kPlanCheckTool;
    t.identity.behaviourVersion = 1;
    t.identity.sideEffect = "read";
    t.identity.snapshotRead = "stateless";
    return t;
}

PlanLoopResult runPlanToolLoop(ai::ModelProvider& provider, ai::StructuredRequest req, const PlanLoopOptions& options) {
    PlanLoopResult out;
    auto checks = std::make_shared<std::vector<PlanCheckOutcome>>();
    auto validPlan = std::make_shared<std::string>();
    auto found = std::make_shared<bool>(false);
    ai::ClientTool tool = planCheckClientTool();
    tool.handler = [checks, validPlan, found](const Json& input) {
        const std::string source = input["source"].asString();
        PlanCheckOutcome o = checkPlanForLoop(source);
        if (o.valid && !*found) {
            *found = true;
            *validPlan = source;
        }
        checks->push_back(o);
        return ai::ToolOutcome{true, resultText(o)};
    };
    ai::ToolLoopOptions lo = options.loop;
    const bool stop = options.stopOnValid;
    lo.stopAfterTool = [stop, found](const ai::ToolCall&, const ai::ToolOutcome&) { return stop && *found; };
    out.loop = ai::runToolLoop(provider, std::move(req), {tool}, lo);
    out.checks = *checks;
    out.ok = *found && out.loop.ok;
    if (out.ok) out.plan = *validPlan;
    return out;
}

}  // namespace mg::orch
