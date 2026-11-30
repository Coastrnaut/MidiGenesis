#pragma once
// Strict client tool use (MG-174). Pure C++20, no Qt, no network. Runs the documented client-tool loop over any
// ModelProvider: send; on stop reason tool_use validate every call (correlation id, known tool, input against the
// tool's schema), run the handlers, append the assistant turn unchanged and a user turn with one tool_result per
// tool_use (same order, results first); repeat until end_turn, a failure or the iteration bound. A call to a tool
// that was not offered is refused: no handler of that turn runs and the loop stops. Tool definitions are sent with
// strict: true and checked locally against the provider's documented schema subset and limits (at most 20 strict
// tools). Facts verified against the official documentation on 2026-11-30 (specs/174-mg-174-strict-tool-use).
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"

namespace mg::ai {

inline constexpr int kMaxStrictTools = 20;

struct ToolOutcome {
    bool ok = true;       // false -> tool_result with is_error: true
    std::string content;  // text sent back to the model (clipped to ToolLoopOptions::maxResultChars)
};
using ToolHandler = std::function<ToolOutcome(const Json& input)>;
struct ClientTool {
    ToolDefinition definition;  // name, description, input schema, strict (default true)
    ToolHandler handler;
};

struct ToolLoopOptions {
    int maxIterations = 8;           // provider calls per loop (1..32)
    int maxToolCallsPerTurn = 8;     // more calls in one assistant turn are refused
    int maxInvalidInputs = 2;        // schema-invalid inputs answered with is_error before the loop gives up
    std::size_t maxResultChars = 16000;
    std::string correlationId;       // empty -> generated ("toolloop-<n>")
};

struct ToolLoopEvent {
    int iteration = 0;
    std::string correlationId;  // the loop's id
    std::string toolUseId;      // the provider's tool_use id
    std::string tool;
    bool executed = false;
    bool isError = false;
    std::string note;  // e.g. "ok", "invalid input: /x: ...", "unknown tool"
};

struct ToolLoopResult {
    bool ok = false;
    std::string text;  // final assistant text (end_turn)
    StopReason stopReason = StopReason::None;
    std::string stopReasonRaw;
    int iterations = 0;
    int toolCallsExecuted = 0;
    std::string correlationId;
    std::vector<ToolLoopEvent> log;
    std::vector<ChatTurn> transcript;  // every turn sent and received, in order
    TokenUsage usage;                  // summed over all iterations (reported only if every response reported it)
    ProviderFailure failure;
};

// Codes: tool.unsupported, tool.definition, tool.schema_unsupported, tool.unknown, tool.bad_id, tool.too_many_calls,
// tool.invalid_input, tool.protocol, tool.truncated, tool.loop_limit, plus provider failure codes.
ToolLoopResult runToolLoop(ModelProvider& provider, StructuredRequest req, const std::vector<ClientTool>& tools, const ToolLoopOptions& opts = {});

}  // namespace mg::ai
