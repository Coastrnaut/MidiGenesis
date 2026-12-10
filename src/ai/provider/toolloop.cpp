// MG-174 strict client tool use: bounded tool loop with correlation ids, schema-validated inputs and refusal of
// unknown tools. No Qt, no network.
#include "midigenesis/ai/toolloop.h"

#include <algorithm>
#include <atomic>
#include <map>
#include <set>

#include "midigenesis/ai/structured.h"

namespace mg::ai {

namespace {
std::string clipUtf8(const std::string& s, std::size_t n) {
    if (s.size() <= n) return s;
    std::size_t cut = n;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) --cut;
    return s.substr(0, cut) + "...";
}
std::string nextCorrelationId() {
    static std::atomic<unsigned long long> counter{0};
    return "toolloop-" + std::to_string(++counter);
}
}  // namespace

ToolLoopResult runToolLoop(ModelProvider& provider, StructuredRequest req, const std::vector<ClientTool>& tools, const ToolLoopOptions& opts) {
    ToolLoopResult out;
    out.correlationId = opts.correlationId.empty() ? nextCorrelationId() : opts.correlationId;
    auto fail = [&](FailureKind k, const std::string& code, const std::string& msg) {
        out.ok = false;
        out.failure = makeFailure(k, code, msg);
        return out;
    };
    const auto caps = provider.capabilities();
    if (!caps.toolUse) return fail(FailureKind::Unsupported, "tool.unsupported", "this provider does not declare tool use support");
    // Definitions: unique valid names, object schemas, strict tools within the documented subset and limits.
    std::map<std::string, const ClientTool*> byName;
    int strictCount = 0, optional = 0, unions = 0;
    req.tools.clear();
    for (const auto& t : tools) {
        if (!t.handler) return fail(FailureKind::InvalidRequest, "tool.definition", "tool '" + t.definition.name + "' has no handler");
        if (!byName.emplace(t.definition.name, &t).second) return fail(FailureKind::InvalidRequest, "tool.definition", "duplicate tool name '" + t.definition.name + "'");
        if (t.definition.strict) {
            ++strictCount;
            const auto rep = checkProviderSchema(t.definition.inputSchema);
            if (!rep.ok) return fail(FailureKind::InvalidRequest, "tool.schema_unsupported", t.definition.name + ": " + rep.problems.front());
            optional += rep.optionalParameters;
            unions += rep.unionParameters;
        }
        req.tools.push_back(t.definition);
    }
    if (req.outputSchema) {
        const auto rep = checkProviderSchema(*req.outputSchema);
        optional += rep.optionalParameters;
        unions += rep.unionParameters;
    }
    if (strictCount > kMaxStrictTools) return fail(FailureKind::InvalidRequest, "tool.schema_unsupported", "more than 20 strict tools");
    if (optional > kMaxOptionalParameters) return fail(FailureKind::InvalidRequest, "tool.schema_unsupported", "more than 24 optional parameters across strict schemas");
    if (unions > kMaxUnionParameters) return fail(FailureKind::InvalidRequest, "tool.schema_unsupported", "more than 16 union-typed parameters across strict schemas");
    if (auto f = validateRequest(req, caps)) {
        out.failure = *f;
        return out;
    }

    const int maxIterations = std::clamp(opts.maxIterations, 1, 32);
    std::set<std::string> seenIds;  // tool_use ids are unique across the whole conversation
    int invalidInputs = 0;
    bool usageComplete = true;
    out.transcript = req.turns;
    for (int iteration = 1; iteration <= maxIterations; ++iteration) {
        out.iterations = iteration;
        // MG-494: a saved answer replaces the call; otherwise the journal records the dispatch before sending and the
        // answer before any tool runs.
        std::optional<StructuredResponse> saved = opts.journal ? opts.journal->savedResponse(iteration) : std::nullopt;
        StructuredResponse r;
        if (saved) {
            r = std::move(*saved);
            ++out.replayedTurns;
        } else {
            if (opts.journal) {
                if (auto f = opts.journal->beforeSend(iteration, req)) {
                    out.failure = *f;
                    return out;
                }
            }
            r = provider.send(req);
            ++out.providerCalls;
            if (opts.journal) {
                if (auto f = opts.journal->afterResponse(iteration, r)) {
                    out.failure = *f;
                    return out;
                }
            }
        }
        if (!r.ok) {
            out.failure = r.failure;
            return out;
        }
        out.stopReason = r.stopReason;
        out.stopReasonRaw = r.stopReasonRaw;
        if (r.usage.reported) {
            out.usage.inputTokens += r.usage.inputTokens;
            out.usage.outputTokens += r.usage.outputTokens;
            out.usage.cacheCreationInputTokens += r.usage.cacheCreationInputTokens;
            out.usage.cacheReadInputTokens += r.usage.cacheReadInputTokens;
        } else usageComplete = false;
        out.usage.reported = usageComplete;
        ChatTurn assistant{"assistant", r.text, r.toolCalls, {}};
        switch (r.stopReason) {
            case StopReason::EndTurn:
            case StopReason::StopSequence:
                if (!r.toolCalls.empty()) return fail(FailureKind::MalformedResponse, "tool.protocol", "tool calls without the tool_use stop reason");
                out.transcript.push_back(assistant);
                out.text = r.text;
                out.ok = true;
                return out;
            case StopReason::ToolUse: break;
            case StopReason::PauseTurn:
                if (!r.toolCalls.empty()) return fail(FailureKind::MalformedResponse, "tool.protocol", "pause_turn with client tool calls");
                // Documented handling: send the assistant content back unchanged, with no new user message.
                req.turns.push_back(assistant);
                out.transcript.push_back(assistant);
                continue;
            case StopReason::MaxTokens:
            case StopReason::ContextWindowExceeded:
                return fail(FailureKind::MalformedResponse, "tool.truncated", "the reply was cut off (" + r.stopReasonRaw + "); tool calls are not run");
            case StopReason::Refusal: return fail(FailureKind::Refusal, "tool.refusal", "the model declined the request");
            default: return fail(FailureKind::MalformedResponse, "tool.protocol", "unexpected stop reason '" + r.stopReasonRaw + "'");
        }
        if (r.toolCalls.empty()) return fail(FailureKind::MalformedResponse, "tool.protocol", "tool_use stop reason without tool calls");
        if (static_cast<int>(r.toolCalls.size()) > opts.maxToolCallsPerTurn)
            return fail(FailureKind::LimitExceeded, "tool.too_many_calls", std::to_string(r.toolCalls.size()) + " tool calls in one turn exceed the limit");
        // Whole-turn checks before any handler runs: correlation ids and known tools (unknown tool = refusal).
        for (const auto& c : r.toolCalls) {
            if (c.id.empty() || !seenIds.insert(c.id).second)
                return fail(FailureKind::MalformedResponse, "tool.bad_id", "missing or reused tool_use id");
            if (!byName.count(c.name)) {
                out.log.push_back({iteration, out.correlationId, c.id, clipUtf8(c.name, 64), false, true, "unknown tool refused"});
                return fail(FailureKind::Unsupported, "tool.unknown", "the model called a tool that was not offered ('" + clipUtf8(c.name, 64) + "'); nothing was run");
            }
        }
        ChatTurn results{"user", "", {}, {}};
        for (const auto& c : r.toolCalls) {
            const ClientTool& tool = *byName.at(c.name);
            ToolLoopEvent ev{iteration, out.correlationId, c.id, c.name, false, false, ""};
            if (auto v = validateJsonSchema(c.input, tool.definition.inputSchema)) {
                ++invalidInputs;
                ev.isError = true;
                ev.note = "invalid input: " + (v->path.empty() ? std::string("/") : v->path) + ": " + v->message;
                out.log.push_back(ev);
                if (invalidInputs > opts.maxInvalidInputs)
                    return fail(FailureKind::MalformedResponse, "tool.invalid_input", "too many invalid tool inputs; last: " + ev.note);
                results.toolResults.push_back({c.id, "Error: " + ev.note + ". Call the tool again with input that matches its schema.", true});
                continue;
            }
            // MG-494: a saved (or substituted) result is reused; otherwise the start and the result are recorded.
            std::optional<ToolOutcome> savedResult = opts.journal ? opts.journal->savedToolResult(iteration, c) : std::nullopt;
            ToolOutcome res;
            if (savedResult) {
                res = std::move(*savedResult);
                ++out.replayedToolResults;
            } else {
                if (opts.journal) {
                    if (auto f = opts.journal->beforeTool(iteration, c)) {
                        out.failure = *f;
                        return out;
                    }
                }
                res = tool.handler(c.input);
                if (opts.journal) {
                    if (auto f = opts.journal->afterTool(iteration, c, res)) {
                        out.failure = *f;
                        return out;
                    }
                }
            }
            ev.executed = true;
            ev.isError = !res.ok;
            ev.note = savedResult ? (res.ok ? "ok (saved)" : "error (saved)") : res.ok ? "ok" : "tool reported an error";
            out.log.push_back(ev);
            if (!savedResult) ++out.toolCallsExecuted;  // handlers run by this call
            results.toolResults.push_back({c.id, clipUtf8(res.content, opts.maxResultChars), !res.ok});
        }
        req.turns.push_back(assistant);
        req.turns.push_back(results);
        out.transcript.push_back(assistant);
        out.transcript.push_back(results);
    }
    return fail(FailureKind::LimitExceeded, "tool.loop_limit", "the tool loop reached " + std::to_string(maxIterations) + " provider calls");
}

}  // namespace mg::ai
