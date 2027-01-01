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
#include <optional>
#include <string>
#include <utility>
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
// MG-1145: where a tool's handler comes from, for the GEN census (handler digest, side effect, snapshot read). Never
// serialized into a request; empty by default (no route reads it except the census).
struct ToolIdentity {
    std::string source;        // registry | core_song_tool | harness
    std::string handlerEntry;  // MCP name or harness entry name
    int behaviourVersion = 0;  // ToolSpec::version, or the harness constant beside the handler
    std::string sideEffect;    // read | analyze | propose
    std::string snapshotRead;  // draft_branch | base | stateless | workspace_session; MG-1146 GEN: validated_snapshot
    // MG-1146 declarations for the census: the metric families the handler may call (empty for an offerable GEN tool)
    // and the constraints it enforces ({id, text}; each must be in the shared facts byte for byte).
    std::vector<std::string> metricFamilies;
    std::vector<std::pair<std::string, std::string>> constraints;
};
struct ClientTool {
    ToolDefinition definition;  // name, description, input schema, strict (default true)
    ToolHandler handler;
    ToolIdentity identity;  // MG-1145 (not sent)
};

// MG-494: optional durability hooks. A journal can replay a saved answer or tool result instead of sending or running
// (resume), refuse a send (e.g. an unknown earlier send that a person has not resolved) and record every step before
// the loop proceeds. A refusal or recording failure stops the loop with that failure; nothing further is sent or run.
// Without a journal the loop behaves exactly as before.
class ToolLoopJournal {
public:
    virtual ~ToolLoopJournal() = default;
    // The saved answer for this provider call (1-based iteration), or nullopt to send.
    virtual std::optional<StructuredResponse> savedResponse(int iteration) = 0;
    // MG-4765: a stored answer of this call is used even when nothing more may be sent (ToolLoopOptions::outputBudgetTokens).
    virtual bool holdsAnswer(int iteration) const { (void)iteration; return false; }
    // Called immediately before the provider is called; a failure means nothing is sent.
    virtual std::optional<ProviderFailure> beforeSend(int iteration, const StructuredRequest& req) = 0;
    // Called with every provider answer (success or failure) before any tool of that answer runs.
    virtual std::optional<ProviderFailure> afterResponse(int iteration, const StructuredResponse& r) = 0;
    // A saved (or substituted) result for this call, or nullopt to run the handler.
    virtual std::optional<ToolOutcome> savedToolResult(int iteration, const ToolCall& call) = 0;
    virtual std::optional<ProviderFailure> beforeTool(int iteration, const ToolCall& call) = 0;
    virtual std::optional<ProviderFailure> afterTool(int iteration, const ToolCall& call, const ToolOutcome& outcome) = 0;
};

// MG-1371: the counts a budget notice states on a follow-up request of a tool conversation. callsLeft counts the
// request that carries it, within maxIterations (the MG-1101 final turn is not counted); tokensLeft is unset without an
// output budget and -1 when an earlier reply did not report usage.
struct BudgetNoticeCounts {
    int callsLeft = 0;
    int callLimit = 0;
    std::optional<long long> tokensLeft;
};

struct ToolLoopOptions {
    int maxIterations = 8;           // provider calls per loop (1..32)
    // MG-4765: how many requests the whole run may send (0: none any more). A recording runner counts in the records what was sent. Empty: no limit.
    std::optional<int> runCallLimit;
    // MG-4765: how many new requests this loop may still send, because its role sent others before it. Stored answers are used all the same. Empty: no limit.
    std::optional<int> newCallLimit;
    // MG-1313: a recording runner uses what the song holds for this role, whatever it was asked with, and sends nothing.
    bool storedOnly = false;
    int maxToolCallsPerTurn = 8;     // more calls in one assistant turn are refused
    int maxInvalidInputs = 2;        // schema-invalid inputs answered with is_error before the loop gives up
    std::size_t maxResultChars = 16000;
    std::string correlationId;       // empty -> generated ("toolloop-<n>")
    ToolLoopJournal* journal = nullptr;  // MG-494: durability hooks (must outlive the call); null = MG-174 behaviour
    // MG-1101: when the provider-call limit is reached, send ONE final request to the same provider with the whole
    // conversation, no tools and nothing else new (iteration maxIterations + 1, through the journal like every other
    // request). Off unless the caller sets it (the tool-safety probe and the studio role tasks); no paid route sets it.
    bool finalTurnWithoutTools = false;
    // MG-1145 (GEN route only): when > 0, a handler result longer than this many UTF-8 bytes is not clipped but sent as
    // an is_error tool_result "gen.result_too_large: <size> bytes > bound <B>" (event note result_too_large) and the
    // loop goes on. 0 = the maxResultChars clipping above, byte for byte.
    std::size_t resultBoundBytes = 0;
    // MG-1954: an output budget for the whole loop, in reported output tokens (0 = off, the default: byte-identical
    // behaviour). Before each send (the final turn included) left = budget - reported output tokens so far: left <= 0
    // stops with tool.budget_exhausted before the journal or the provider; left < minToolCallTokens, or an earlier
    // reply that did not report usage (from then on), sends the request without tools (one "tools withheld" event,
    // ToolLoopResult::toolsWithheld); every request's maxTokens is capped to left.
    long long outputBudgetTokens = 0;
    long long minToolCallTokens = 0;
    // MG-4554: when false, a reply that did not report usage no longer withholds the tools by itself; only a budget left
    // below minToolCallTokens does (the role path, whose own guard counts such a reply as its whole allowance; MG-4950: so does
    // the budget here). Default true: MG-1954 as built for every other caller. A saved reply that holds tool calls is always
    // used, whatever the budget says now.
    bool withholdOnUnreportedUsage = true;
    // MG-1953: when set, called after each executed call of a turn; true ends the loop after that turn's results,
    // ok and stoppedByTool, without another provider request (text stays empty; the caller owns the answer).
    std::function<bool(const ToolCall& call, const ToolOutcome& outcome)> stopAfterTool;
    // MG-1371: when set, each follow-up request's newest user turn (after its tool results) gets the text this returns
    // for the counts of that request; never the first request, the final turn without tools or the system prompt.
    // Unset (the default, and every product caller today): requests are byte-identical. The wording sent to the model is
    // the caller's; the product has none yet (it waits for the owner).
    std::function<std::string(const BudgetNoticeCounts&)> budgetNotice;
    // MG-1368: with prompt caching on, also mark the song context (the last turn the loop was given), so the provider
    // keeps it for a few minutes. Off by default, and no product caller sets it: the Models panel and the privacy guide
    // say that only the instructions and the tools are kept. Turn it on only together with wording the owner approved.
    bool cacheSongContext = false;
    // MG-4749: asked before each provider call that is not replayed, before the journal records it as sent; it may wait
    // while the run is paused. False ends the loop (budget.cancelled); nothing is sent or recorded for that turn.
    std::function<bool()> mayTakeTurn;
    // MG-4765: called with each answer before its tools run: who gave it, when it is a stored one; nothing for one of this run.
    std::function<void(const std::optional<AnsweredBy>&)> onAnswer;
    // MG-1375: the input-growth multiple the person set (0 = off, the default; 1..64). Before each send after the first (the final
    // turn without tools too): the input of the turns so far (reported input with cache tokens, or the high estimate of that request
    // when nothing was reported; replayed turns count) plus the expected input of the next one above maxInputMultiple x the first
    // turn's input ends the loop with kInputGrowthCode, before the journal or the provider. Expected input: what the last turn
    // reported as input and output plus the high estimate of what was added since, or the high estimate of the whole request.
    int maxInputMultiple = 0;
};
inline constexpr const char* kInputGrowthCode = "tool.input_growth_exceeded";  // MG-1375
// MG-1101: what happened at the provider-call limit.
enum class FinalTurn { None, Answered, Invalid, Refused, NotSent };

struct ToolLoopEvent {
    int iteration = 0;
    std::string correlationId;  // the loop's id
    std::string toolUseId;      // the provider's tool_use id
    std::string tool;
    bool executed = false;
    bool isError = false;
    std::string note;  // e.g. "ok", "invalid input: /x: ...", "unknown tool"
    std::size_t shortenedFrom = 0;  // MG-4314: the answer's full bytes when it was cut to maxResultChars; 0: sent whole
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
    // MG-494: provider.send calls made by this run; answers and tool results taken from the journal instead.
    int providerCalls = 0;
    int replayedTurns = 0;
    int replayedToolResults = 0;
    // MG-1101: the limit was reached; the final turn's outcome (None before the limit, NotSent with the option off) and
    // its reason ("" | tool_call | truncated | malformed | refusal | the provider's failure code).
    bool limitReached = false;
    FinalTurn finalTurn = FinalTurn::None;
    std::string finalTurnReason;
    bool toolsWithheld = false;  // MG-1954: at least one request went without tools because of the output budget
    bool stoppedByTool = false;  // MG-1953: ended by ToolLoopOptions::stopAfterTool
    std::optional<AnsweredBy> answeredBy;  // MG-4765: who gave the last answer, when it is a stored one
    int earlierCalls = 0;  // MG-4765: requests of earlier parts of the run for this loop that are not among replayedTurns
    // MG-4708: the paid answer of the last turn when the journal could not record it (failure toolloop.record). It is kept
    // for this run only, its usage is in `usage`, and it is never sent for again. MG-5292: also a refused or cut-off answer that has
    // words (ok is false; its usage isn't added).
    std::optional<StructuredResponse> unrecordedAnswer;
    // MG-5293: the last reply when the loop ended with it, used or not. Empty when it ended for another reason: the limit of calls or
    // tokens, a stop or refusal before the next send, a record that failed after a tool, stopAfterTool.
    UnusedAnswer lastAnswer;
    std::int64_t inputSentTokens = 0;  // MG-1375: the input the growth check counted (0 when it is off)
};

// Codes: tool.unsupported, tool.definition, tool.schema_unsupported, tool.unknown, tool.bad_id, tool.too_many_calls,
// tool.invalid_input, tool.protocol, tool.truncated, tool.loop_limit, tool.final_turn_invalid (MG-1101),
// tool.arguments_truncated (MG-1954: a reply stopped at the output limit or the context window carries tool calls; no
// handler of that turn runs), tool.budget_exhausted (MG-1954: the output budget is used up; nothing sent), plus provider
// failure codes. MG-1145: gen.result_too_large is a tool_result the model receives (not a loop failure); the GEN request
// gate's refusals (gen.cap_exceeded, gen.turn_bound, gen.request_bytes) arrive as provider failure codes.
// MG-1954: the one rule for a tool argument that does not parse. A stop at the output limit or the context window gives
// tool.arguments_truncated (LimitExceeded; the message names the limit and the tool when known); any other stop gives
// the caller's own malformed code and message unchanged. Used by the compatible route and the streamed route.
ProviderFailure toolArgumentsFailure(StopReason stop, const std::string& stopRaw, const std::string& malformedCode, const std::string& malformedMessage,
                                     const std::string& tool = "", int httpStatus = 0);

// MG-1319: the request a tool loop sends first: `req` with the definitions of `tools` offered, in order. runToolLoop builds
// its request with it, so a price computed from it is the price of what is sent.
StructuredRequest toolLoopRequest(StructuredRequest req, const std::vector<ClientTool>& tools);
ToolLoopResult runToolLoop(ModelProvider& provider, StructuredRequest req, const std::vector<ClientTool>& tools, const ToolLoopOptions& opts = {});

}  // namespace mg::ai
