// MG-174 strict client tool use: bounded tool loop with correlation ids, schema-validated inputs and refusal of
// unknown tools. No Qt, no network.
#include "midigenesis/ai/toolloop.h"

#include <algorithm>
#include <atomic>
#include <map>
#include <set>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/response_isolation.h"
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
// MG-5240: what an answer that goes back with its thinking counts in the next input estimate.
std::int64_t answerTokensOf(const StructuredResponse& r, int outputLimit) {
    if (r.contentBlocks.empty()) return 0;
    return r.usage.reported ? r.usage.outputTokens : std::max<std::int64_t>(outputLimit, r.usage.outputTokens);
}
bool isLimitStop(StopReason s) { return s == StopReason::MaxTokens || s == StopReason::ContextWindowExceeded; }
}  // namespace

ProviderFailure toolArgumentsFailure(StopReason stop, const std::string& stopRaw, const std::string& malformedCode, const std::string& malformedMessage,
                                     const std::string& tool, int httpStatus) {
    if (!isLimitStop(stop)) return makeFailure(FailureKind::MalformedResponse, malformedCode, malformedMessage, httpStatus);
    std::string msg = "a tool argument was cut off by the output limit (" + (stopRaw.empty() ? std::string("max tokens") : clipUtf8(stopRaw, 64)) + ")";
    if (!tool.empty()) msg += " in a call to '" + clipUtf8(tool, 64) + "'";
    msg += "; raise the output limit or shorten the task";
    return makeFailure(FailureKind::LimitExceeded, "tool.arguments_truncated", msg, httpStatus);
}

StructuredRequest toolLoopRequest(StructuredRequest req, const std::vector<ClientTool>& tools) {
    req.tools.clear();
    for (const auto& t : tools) req.tools.push_back(t.definition);
    return req;
}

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
    }
    req = toolLoopRequest(std::move(req), tools);
    // MG-1368: the turns given are the song context; everything the conversation adds comes after it. A caller's own
    // declaration is kept. Off unless the caller asks (see ToolLoopOptions::cacheSongContext).
    if (opts.cacheSongContext && !req.stableContextTurn && !req.turns.empty()) req.stableContextTurn = req.turns.size() - 1;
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
    long long uncountedTokens = 0;  // MG-4950: the limits of the requests whose replies gave no usage, where those count whole
    out.transcript = req.turns;
    // One provider call: MG-494 a saved answer replaces the call; otherwise the journal records the dispatch before
    // sending and the answer before any tool runs. Refused = the journal stopped it before the send (out.failure set);
    // Failed = the answer could not be recorded (out.failure set).
    enum class Call { Done, Refused, Failed };
    // MG-1375: the input-growth limit (off when maxInputMultiple is 0).
    std::optional<std::int64_t> firstInput, lastTotal;  // lastTotal: input and output of the last turn, when it reported them
    std::size_t lastTurns = 0;                          // the turns of the last request
    auto countInput = [&](const StructuredRequest& request, const StructuredResponse& r) {
        if (opts.maxInputMultiple <= 0) return;
        const auto& u = r.usage;
        const std::int64_t n = u.reported ? u.inputTokens + u.cacheCreationInputTokens + u.cacheReadInputTokens : estimateInputTokensUpperBound(request);
        if (!firstInput) firstInput = n;
        out.inputSentTokens += n;
        lastTotal = u.reported ? std::optional<std::int64_t>(n + u.outputTokens) : std::nullopt;
        lastTurns = request.turns.size();
    };
    auto growthRefusal = [&](const StructuredRequest& request) -> std::optional<ProviderFailure> {
        if (opts.maxInputMultiple <= 0 || !firstInput) return std::nullopt;
        std::int64_t next = estimateInputTokensUpperBound(request);
        if (lastTotal) {
            StructuredRequest added;  // the assistant's turns are the output that was reported
            for (std::size_t i = lastTurns; i < request.turns.size(); ++i)
                if (request.turns[i].role != "assistant") added.turns.push_back(request.turns[i]);
            next = *lastTotal + (added.turns.empty() ? 0 : estimateInputTokensUpperBound(added));
        }
        const std::int64_t limit = *firstInput * opts.maxInputMultiple;
        if (out.inputSentTokens + next <= limit) return std::nullopt;
        return makeFailure(FailureKind::LimitExceeded, kInputGrowthCode,
                           "it could go past the input limit of " + std::to_string(limit) + " tokens, " + std::to_string(opts.maxInputMultiple) +
                               " times the first request (used " + std::to_string(out.inputSentTokens) + ", the next request about " + std::to_string(next) +
                               "); nothing more was sent");
    };
    auto oneCall = [&](int iteration, const StructuredRequest& request, StructuredResponse& r) {
        std::optional<StructuredResponse> saved = opts.journal ? opts.journal->savedResponse(iteration) : std::nullopt;
        if (saved) {
            r = std::move(*saved);
            out.lastAnswer = unusedAnswerOf(r);
            out.lastAnswer.held = r.ok;
            ++out.replayedTurns;
            countInput(request, r);
            out.answeredBy = r.answeredBy;
            if (opts.onAnswer) opts.onAnswer(r.answeredBy);
            return Call::Done;
        }
        if (opts.mayTakeTurn && !opts.mayTakeTurn()) {  // MG-4749
            out.failure = makeFailure(FailureKind::Cancelled, "budget.cancelled", "the run was stopped before this turn; nothing was sent");
            return Call::Refused;
        }
        if (auto f = growthRefusal(request)) {  // MG-1375
            out.failure = *f;
            return Call::Refused;
        }
        if (opts.journal) {
            if (auto f = opts.journal->beforeSend(iteration, request)) {
                out.failure = *f;
                return Call::Refused;
            }
        }
        r = provider.send(request);
        out.lastAnswer = unusedAnswerOf(r);
        ++out.providerCalls;
        countInput(request, r);
        out.answeredBy.reset();
        if (opts.onAnswer) opts.onAnswer(std::nullopt);
        if (opts.journal) {
            if (auto f = opts.journal->afterResponse(iteration, r)) {
                out.failure = *f;
                // MG-4708: the paid answer is kept in memory, never sent again. MG-5292: the words of a refused or cut-off one too.
                if (r.ok || !answerForThePerson(r).empty()) out.unrecordedAnswer = r;
                return Call::Failed;
            }
            out.lastAnswer.held = r.ok;
        }
        return Call::Done;
    };
    auto addUsage = [&](const StructuredResponse& r, int limit) {
        if (r.usage.reported) {
            out.usage.inputTokens += r.usage.inputTokens;
            out.usage.outputTokens += r.usage.outputTokens;
            out.usage.cacheCreationInputTokens += r.usage.cacheCreationInputTokens;
            out.usage.cacheReadInputTokens += r.usage.cacheReadInputTokens;
        } else {
            usageComplete = false;
            if (!opts.withholdOnUnreportedUsage) uncountedTokens += limit;  // MG-4950
        }
        out.usage.reported = usageComplete;
    };
    // MG-1954: the output budget (off when 0). Returns false when the budget is used up (nothing is sent); otherwise
    // fills `send` (a copy only when the budget is on) and says whether tools were offered.
    auto budgeted = [&](int iteration, const StructuredRequest& base, StructuredRequest& send, bool& offered) {
        offered = !base.tools.empty();
        if (opts.outputBudgetTokens <= 0) return true;
        const long long left = opts.outputBudgetTokens - out.usage.outputTokens - uncountedTokens;
        if (left <= 0) return false;
        send = base;
        if (send.maxTokens > left) send.maxTokens = static_cast<int>(left);
        const bool unreported = opts.withholdOnUnreportedUsage && !usageComplete;  // MG-4554: off on the role path
        if (!send.tools.empty() && (unreported || left < opts.minToolCallTokens)) {
            send.tools.clear();
            offered = false;
            out.toolsWithheld = true;
            out.log.push_back({iteration, out.correlationId, "", "", false, false,
                               !unreported ? "tools withheld: budget left " + std::to_string(left) + " < minimum call " + std::to_string(opts.minToolCallTokens)
                                             : "tools withheld: usage not reported (budget left " + std::to_string(left) + ")"});
        }
        return true;
    };
    auto exhausted = [&]() {
        return fail(FailureKind::LimitExceeded, "tool.budget_exhausted",
                    "the output budget of " + std::to_string(opts.outputBudgetTokens) + " tokens is used up; nothing more is sent");
    };
    for (int iteration = 1; iteration <= maxIterations; ++iteration) {
        out.iterations = iteration;
        out.lastAnswer = {};
        StructuredResponse r;
        StructuredRequest budgetReq;
        bool toolsOffered = true;
        const bool held = opts.journal && opts.journal->holdsAnswer(iteration);  // MG-4765: paid already
        const bool withheldBefore = out.toolsWithheld;
        const bool enough = budgeted(iteration, req, budgetReq, toolsOffered);
        if (!enough && !held) return exhausted();
        const StructuredRequest& sent = enough && opts.outputBudgetTokens > 0 ? budgetReq : req;
        if (oneCall(iteration, sent, r) != Call::Done) {
            if (out.unrecordedAnswer && out.unrecordedAnswer->ok) addUsage(*out.unrecordedAnswer, sent.maxTokens);  // MG-4708: its tokens are counted
            return out;
        }
        if (!r.ok) {
            out.failure = r.failure;
            return out;
        }
        if (held && !r.toolCalls.empty()) {  // it was asked with the tools, whatever the budget is now
            if (!toolsOffered && !req.tools.empty()) out.log.pop_back();  // MG-4950: the note "tools withheld" of just now
            toolsOffered = !req.tools.empty();
            out.toolsWithheld = withheldBefore;
        }
        out.stopReason = r.stopReason;
        out.stopReasonRaw = r.stopReasonRaw;
        addUsage(r, sent.maxTokens);
        ChatTurn assistant{"assistant", r.text, r.toolCalls, {}};
        assistant.contentBlocks = r.contentBlocks;  // MG-1214: thinking goes back unchanged on the next request
        assistant.answerTokens = answerTokensOf(r, req.maxTokens);
        switch (r.stopReason) {
            case StopReason::EndTurn:
            case StopReason::None:  // MG-4619 FR-011: Claude Code reported no stop reason; read as an ended turn, never guessed as end_turn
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
                if (!r.toolCalls.empty())  // MG-1954: a call made at the limit may be incomplete even when it parses
                    return fail(FailureKind::LimitExceeded, "tool.arguments_truncated",
                                "the reply was cut off by the output limit (" + r.stopReasonRaw + ") in a tool call; tool calls are not run");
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
            if (!toolsOffered || !byName.count(c.name)) {  // MG-1954: nothing is offered while tools are withheld
                out.log.push_back({iteration, out.correlationId, c.id, clipUtf8(c.name, 64), false, true, "unknown tool refused"});
                return fail(FailureKind::Unsupported, "tool.unknown", "the model called a tool that was not offered ('" + clipUtf8(c.name, 64) + "'); nothing was run");
            }
        }
        ChatTurn results{"user", "", {}, {}};
        bool stopNow = false;  // MG-1953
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
                        out.lastAnswer = {};
                        out.failure = *f;
                        return out;
                    }
                }
                res = tool.handler(c.input);
                if (opts.journal) {
                    if (auto f = opts.journal->afterTool(iteration, c, res)) {
                        out.lastAnswer = {};
                        out.failure = *f;
                        return out;
                    }
                }
            }
            ev.executed = true;
            ev.isError = !res.ok;
            ev.note = savedResult ? (res.ok ? "ok (saved)" : "error (saved)") : res.ok ? "ok" : "tool reported an error";
            if (!savedResult) ++out.toolCallsExecuted;  // handlers run by this call
            if (opts.resultBoundBytes > 0 && res.content.size() > opts.resultBoundBytes) {  // MG-1145: refused, never clipped
                ev.isError = true;
                ev.note = "result_too_large";
                out.log.push_back(ev);
                results.toolResults.push_back({c.id,
                                               "gen.result_too_large: " + std::to_string(res.content.size()) + " bytes > bound " +
                                                   std::to_string(opts.resultBoundBytes),
                                               true});
                continue;
            }
            if (res.content.size() > opts.maxResultChars) ev.shortenedFrom = res.content.size();  // MG-4314: the record says so
            out.log.push_back(ev);
            if (opts.stopAfterTool && opts.stopAfterTool(c, res)) stopNow = true;
            results.toolResults.push_back({c.id, clipUtf8(res.content, opts.maxResultChars), !res.ok});
        }
        // MG-1371: the counts of the next request, on its newest user turn (only when the caller asked and a call is left).
        if (opts.budgetNotice && !stopNow && maxIterations - iteration >= 1) {
            BudgetNoticeCounts n;
            n.callsLeft = maxIterations - iteration;
            n.callLimit = maxIterations;
            if (opts.outputBudgetTokens > 0) n.tokensLeft = usageComplete ? opts.outputBudgetTokens - out.usage.outputTokens : -1LL;
            results.text = opts.budgetNotice(n);
        }
        req.turns.push_back(assistant);
        req.turns.push_back(results);
        out.transcript.push_back(assistant);
        out.transcript.push_back(results);
        if (stopNow) {  // MG-1953: the turn's results are recorded; nothing more is sent
            out.lastAnswer = {};
            out.stoppedByTool = true;
            out.ok = true;
            return out;
        }
    }
    out.limitReached = true;
    out.lastAnswer = {};
    if (!opts.finalTurnWithoutTools) {
        out.finalTurn = FinalTurn::NotSent;
        return fail(FailureKind::LimitExceeded, "tool.loop_limit", "the tool loop reached " + std::to_string(maxIterations) + " provider calls");
    }
    // MG-1101: one final request without tools (same provider, model, system, schema and max tokens; nothing added).
    const int finalIteration = maxIterations + 1;
    out.iterations = finalIteration;
    StructuredRequest finalReq = req;
    finalReq.tools.clear();
    StructuredRequest finalBudgeted;
    bool finalOffered = false;
    if (!budgeted(finalIteration, finalReq, finalBudgeted, finalOffered)) {
        out.finalTurn = FinalTurn::NotSent;
        out.finalTurnReason = "tool.budget_exhausted";
        return exhausted();
    }
    if (opts.outputBudgetTokens > 0) finalReq = std::move(finalBudgeted);
    StructuredResponse r;
    const Call c = oneCall(finalIteration, finalReq, r);
    if (c != Call::Done) {
        out.finalTurn = c == Call::Refused ? FinalTurn::Refused : FinalTurn::Invalid;
        out.finalTurnReason = out.failure.code;
        out.ok = false;
        return out;
    }
    out.finalTurn = FinalTurn::Invalid;
    if (!r.ok) {  // the provider's own failure code; nothing is sent after it
        out.finalTurnReason = r.failure.code;
        out.failure = r.failure;
        return out;
    }
    out.stopReason = r.stopReason;
    out.stopReasonRaw = r.stopReasonRaw;
    addUsage(r, finalReq.maxTokens);
    auto invalid = [&](const std::string& reason, FailureKind k) {
        out.finalTurnReason = reason;
        return fail(k, "tool.final_turn_invalid", "the final turn without tools was not a usable answer (" + reason + "); nothing more is sent");
    };
    if (!r.toolCalls.empty() || r.stopReason == StopReason::ToolUse) return invalid("tool_call", FailureKind::MalformedResponse);
    if (r.stopReason == StopReason::MaxTokens || r.stopReason == StopReason::ContextWindowExceeded) return invalid("truncated", FailureKind::MalformedResponse);
    if (r.stopReason == StopReason::Refusal) return invalid("refusal", FailureKind::Refusal);
    if (r.stopReason != StopReason::EndTurn && r.stopReason != StopReason::StopSequence && r.stopReason != StopReason::None) return invalid("malformed", FailureKind::MalformedResponse);
    if (req.outputSchema) {
        auto parsed = Json::parse(r.text);
        if (!parsed.ok() || validateJsonSchema(parsed.value(), *req.outputSchema)) return invalid("malformed", FailureKind::MalformedResponse);
    }
    ChatTurn last{"assistant", r.text, {}, {}};
    last.contentBlocks = r.contentBlocks;  // MG-1214
    last.answerTokens = answerTokensOf(r, req.maxTokens);
    out.transcript.push_back(std::move(last));
    out.text = r.text;
    out.finalTurn = FinalTurn::Answered;
    out.ok = true;
    return out;
}

}  // namespace mg::ai
