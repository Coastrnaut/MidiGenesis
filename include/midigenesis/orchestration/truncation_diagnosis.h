#pragma once
// MG-2871 (capability MG-1141): truncation diagnosis and delivery outcomes per role, Qt-free and sending nothing. Contract:
// specs/2871-mg-2871-cap-mg-1141-pcps/contracts/truncation-diagnosis.md. Inputs are facts only (codes, counts, booleans):
// no reply text, key or account detail is read or written. Wiring into the run records is a separate id.
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::orch {

enum class InterruptedMaterial { None, Plan, RoleToolCall, RoleAnswer, Unknown };
std::string interruptedMaterialName(InterruptedMaterial m);  // none | plan | role_tool_call | role_answer | unknown

enum class DeliveryStatus { Delivered, DeliveredPartial, NoAnswer, NoViableCandidate };
std::string deliveryStatusName(DeliveryStatus s);  // delivered | delivered_partial | no_answer | no_viable_candidate

enum class ClipCause { None, OutputLimit, ReasoningExhausted, InvalidMusic, ContextExhausted, Refusal, ProviderError };
// none | output_limit | reasoning_exhausted | invalid_music | context_exhausted | refusal | provider_error
std::string clipCauseName(ClipCause c);

struct ReplyFacts {
    std::string role;
    InterruptedMaterial material = InterruptedMaterial::None;  // what the reply carried; None = not given (named only when cut off)
    int httpStatus = 200;
    std::string stopReason = "end_turn";  // max_tokens, model_context_window_exceeded: cut off; refusal: no answer
    bool toolCall = false;                // the reply holds a tool call
    bool usageReported = false;           // false: the token counts below are not read
    std::int64_t outputTokens = 0, reasoningTokens = 0;
    std::int64_t visibleChars = 0;  // length of the visible answer (0 = empty)
    int candidateCount = -1;        // -1: not a candidate reply
    int parseableNotes = 0;         // notes that still parse
    bool musicValid = true;         // for a complete reply: the music passed validation
    std::string lineageId;          // the request lineage (a resumed project repeats it)
};

struct RoleDiagnosis {
    std::string role;
    DeliveryStatus status = DeliveryStatus::Delivered;
    InterruptedMaterial material = InterruptedMaterial::None;
    ClipCause cause = ClipCause::None;
    bool recoverable = false;
    int recoveredNotes = 0;
    bool usageReported = false;  // false: the use is "not reported", never 0
    std::int64_t outputTokens = 0, reasoningTokens = 0;
};
// A reply that is not HTTP 200 delivered nothing: no_answer, no notes, no material, cause provider_error, whatever its other facts.
// Empty visible answer and no tool call: no_answer with 0 notes, whatever the stop reason. A refusal is no_answer too.
// Reasoning exhaustion: cut off at the output limit, usage reported, empty visible answer, no tool call and reasoning tokens >= 90% of output tokens (output > 0).
RoleDiagnosis diagnoseReply(const ReplyFacts& r);
Json roleDiagnosisToJson(const RoleDiagnosis& d);  // role, status, material, cause, recoverable_notes ("yes"|"no"), recovered_notes,
                                                   // output_tokens, reasoning_tokens (numbers, or "not reported")

struct BriefOutcome {
    std::string briefId;
    bool routeOkPlan = false;         // a plan passed routing for this brief
    std::vector<ReplyFacts> reached;  // the roles whose turn came
};
// {briefs: [{brief, status, roles: [{role, status, cause}]}], totals: {delivered, delivered_partial, no_answer,
// no_viable_candidate, no_candidate}}. A brief without a route-ok plan is no_candidate with no role entries.
Json batchReport(const std::vector<BriefOutcome>& briefs);
// Distinct lineage ids. A reply without an id is not counted: it can be neither matched to a lineage nor called a new one.
int countLineages(const std::vector<ReplyFacts>& replies);

enum class FallbackSupply { None, Notes, CommentaryOnly };
std::string fallbackSupplyName(FallbackSupply s);  // none | notes | commentary_only
struct FallbackRecord {
    std::string role;
    FallbackSupply supply = FallbackSupply::None;
    bool fromPinnedLocalBuild = true;  // the offline fallback runs in the pinned local build
    std::string remoteModel;           // the remote model named by the provider; empty = unknown
    std::int64_t remoteOutputLimit = 0;  // 0 = not reported
    std::int64_t remoteContextLimit = 0;  // 0 = not reported
};
// role, supply, source (pinned_local_build | remote), model ("unknown" when empty), output_limit, context_limit
// ("not reported" when 0).
Json fallbackRecordToJson(const FallbackRecord& f);

enum class RunStage { NoAnswerTruncation, Repair, ModelAcceptedPlan, OfflineFallback, StoredResult };
std::string runStageName(RunStage s);  // no_answer_truncation | repair | model_accepted_plan | offline_fallback | stored_result
struct StageFacts {
    RunStage stage = RunStage::StoredResult;
    bool happened = false;
    std::string model;        // empty = unknown
    std::int64_t tokens = -1;  // -1 = not reported
};
// "<stage>: model <id|unknown>, <n> tokens" (or "tokens not reported"), in the fixed stage order, only stages that happened.
std::vector<std::string> stageLines(const std::vector<StageFacts>& stages);
// "reasoning <r> of <o> output tokens (<floor %>%), limit <L|not reported>"; "reasoning share: not reported" when o <= 0.
std::string reasoningShareLine(std::int64_t reasoning, std::int64_t output, std::int64_t limit);

}  // namespace mg::orch
