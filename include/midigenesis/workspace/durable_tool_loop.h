#pragma once
// Durable tool loop (MG-494). Contract: specs/494-mg-494-resume-retry-routing/contracts/resume-routing.md; records:
// specs/494-mg-494-resume-retry-routing/data-model.md.
// Runs the MG-174 strict client tool loop with every step recorded in the workspace before the loop proceeds, so an
// interrupted loop resumes from its last durable record without repeating paid calls:
// - before every provider send a `toolloop.turn_dispatched` record is committed (write-ahead); every answer is stored
//   (content blob of kind response, `toolloop.turn_answered` / `toolloop.turn_failed`) before any tool of that answer
//   runs; every handler is bracketed by `toolloop.tool_started` / `toolloop.tool_result`;
// - on resume saved answers and tool results are replayed (no call, no handler); a started tool without a saved result
//   is run again only when the caller declares it safe to repeat (read/analyze), otherwise the model receives an
//   is_error result saying the result was lost (one tool_result per tool_use, as the provider protocol requires);
// - a turn whose dispatch was recorded without an answer has an unknown outcome: nothing is sent until a person
//   resolves it (resolveUnknownTurn: retry with the duplicate-charge acknowledgement for billable providers, or
//   abandon). A re-sent turn is a NEW answer that may differ from the lost one (model nondeterminism): the run reports
//   resentAfterUnknown and the record carries "send" > 1. A failure that provably sent nothing (consent, budget,
//   policy refusals) leaves the turn sendable without a decision.
// - MG-611 follow-up (2026-12-02): a caller whose tools keep their effects in the resuming run's memory (the composer's
//   propose tool stages into a fresh role session) names them in `recompute`: on replay their handlers run again for
//   that effect while the loop continues with the saved result the model already saw (a differing recomputed result is
//   counted, never sent). `maxSends` caps the loop's delivered sends (refusals that sent nothing excluded) across
//   every run: a resumed loop whose earlier sends already spent its budget refuses the next turn before sending
//   (budget.calls, unsent, so it stays sendable).
// Records hold ids, codes, digests and blob hashes only; turn and tool-result content lives in local blobs and is
// never logged. Nothing here retries or sends on its own. Part of mg_core: no Qt, no network.
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxLoopIdBytes = 48;
inline constexpr const char* kLoopAnswerSchema = "mg.toolloop.answer/1";
inline constexpr const char* kLoopResultSchema = "mg.toolloop.result/1";

enum class LoopStatus { NotStarted, InProgress, DecisionNeeded, FinishedOk, FinishedFailed };
std::string_view loopStatusName(LoopStatus s);  // not_started | in_progress | decision_needed | finished_ok | finished_failed

struct LoopInfo {
    TaskId task;
    std::string loop;
    LoopStatus status = LoopStatus::NotStarted;
    int turnsAnswered = 0;
    int toolResults = 0;
    int sends = 0;                    // recorded dispatches (every send of every turn)
    int deliveredSends = 0;           // MG-611 follow-up: dispatches minus refusals that provably sent nothing
    int countedSends = 0;             // MG-4765: deliveredSends minus requests that the provider refused: they count towards a call limit
    int unansweredSends = 0;          // MG-4765: counted sends without an answer that no "Retry" of the person covers
    int maxIterations = 0;            // the call limit that the loop was started with
    std::optional<int> unknownTurn;   // the turn waiting for a person's decision (DecisionNeeded)
    // MG-4765: a turn whose request ended without an answer (no answer in time, a server fault, stopped by the person) and may have been
    // charged. The status stays as it is; a resumed run asks the person, and resolveUnknownTurn takes the answer.
    std::optional<int> failedTurn;
    bool retryAgreed = false;  // MG-4765: the person chose "Retry" for a lost request, and it was not sent again yet
    bool withTools = false;           // the request offered tools
    int maxTokens = 0;                // its output limit; 0 = not recorded (an earlier version)
    std::string requestDigest;
    std::string finishCode;           // finished loops: "" (ok) or the failure code
    int started = 0;                  // MG-4765: the place of its first record among the task's records
    int lastSend = 0;                 // MG-4765: the place of its newest request among the task's records (0: none), to compare loops of one task
};

struct DurableLoopOptions {
    ai::ToolLoopOptions loop;  // loop.journal is set by the runner; the first run's maxIterations is kept on resume
    // Provider tool names that may run again after an interruption (read/analyze tools); empty = none.
    std::function<bool(std::string_view providerToolName)> rerunSafe;
    // The MG-485 ledger attempt of the last send (e.g. the chain's persistent budget layer), recorded with the answer.
    std::function<std::optional<ProviderAttemptId>()> ledgerAttempt;
    // Test seam: the run writes at most this many records; every later record fails (code toolloop.interrupted), which
    // stops the loop exactly as a crash at that point would.
    std::optional<int> recordLimit;
    // MG-611 follow-up: provider tool names whose handlers run again when their saved result is replayed (effects kept
    // only in the resuming run's memory); the saved result is still what the loop continues with. Empty = none.
    std::function<bool(std::string_view providerToolName)> recompute;
    // MG-611 follow-up: the loop's delivered sends (all runs; refusals that provably sent nothing excluded) may not
    // exceed this; the next turn is refused unsent (budget.calls) once they do. Empty = no cap beyond the iteration bound.
    std::optional<int> maxSends;
    // MG-4765: asked once, before the first request of this run leaves; a failure means that nothing is sent or recorded. Stored answers
    // are used without it.
    std::function<std::optional<ai::ProviderFailure>()> beforeNewSend;
    // MG-4765: the model that is asked now; it is recorded with each answer. `unnamedAnswersBy`: who gave the answers whose record
    // names nobody (written by an earlier version).
    std::optional<ai::AnsweredBy> asked, unnamedAnswersBy;
    // MG-4765: a resumed run. A model that gives no answer (ai::noAnswerFromModel) doesn't end the loop: a request that the
    // provider refused may be sent again later, and one whose fate is unknown waits for the person's decision.
    bool openWithoutAnswer = false;
    // MG-1313: the stored answers are used although the request would be another one now. The loop isn't recorded as ended.
    bool anyRequest = false;
};

struct DurableLoopRun {
    ai::ToolLoopResult result;
    LoopStatus status = LoopStatus::InProgress;
    int providerCalls = 0;        // provider.send calls made by this run
    int replayedTurns = 0;        // answers taken from the workspace
    int replayedToolResults = 0;  // tool results taken from the workspace (lost substitutes included)
    int lostToolResults = 0;      // started tools answered with the "result lost" error instead of running again
    bool resentAfterUnknown = false;  // this run re-sent a turn whose earlier answer was lost (may differ)
    int recomputedToolResults = 0;    // MG-611 follow-up: replayed results whose handler ran again (`recompute`)
    int recomputeMismatches = 0;      // ... and whose recomputed result differed from the saved one (saved one kept)
    bool replyNotRecorded = false;    // MG-4749: toolloop.record came after a send, so its reply is not in the workspace
    int priorSends = 0;               // sends recorded by earlier runs of this loop before this run started
};

// Digest of what a loop is started with: model, system, turns, output schema, limits and the tool definitions.
std::string loopRequestDigest(const ai::StructuredRequest& request, const std::vector<ai::ClientTool>& tools);

// Starts or resumes loop `loopId` of `task`. Errors (nothing recorded or sent): ws.toolloop.id, ws.toolloop.not_found
// (no such task), ws.toolloop.changed (a resume with another request or tool set), ws.toolloop.integrity (unreadable or
// inconsistent records or blobs), ws.service.read_only, ws.store.*. Loop failures are reported in result.failure:
// toolloop.decision_needed, toolloop.abandoned, toolloop.record (a record could not be written: nothing further was
// sent or run), toolloop.interrupted (test seam), and the MG-174 and provider codes.
Result<DurableLoopRun> runDurableToolLoop(WorkspaceStore& store, const TaskId& task, const std::string& loopId, ai::ModelProvider& provider,
                                          const ai::StructuredRequest& request, const std::vector<ai::ClientTool>& tools,
                                          DurableLoopOptions options = {}, IdGenerator& ids = processIdGenerator());

// Read-only. Errors: ws.toolloop.id, ws.toolloop.integrity, ws.store.*.
Result<LoopInfo> loopStatus(WorkspaceStore& store, const TaskId& task, std::string_view loopId);
// Every loop of every task of every session that is not finished, in task then start order. Read-only.
Result<std::vector<LoopInfo>> openLoops(WorkspaceStore& store);
// MG-4783: every recorded loop whose id starts with `prefix`, finished ones too. Read-only. A tool-loop record that cannot be
// read is an error (ws.toolloop.integrity), never a loop left out.
Result<std::vector<LoopInfo>> recordedLoops(WorkspaceStore& store, std::string_view prefix);

// The person's decision on the unknown turn of a loop. Errors: ws.toolloop.not_permitted (not a user),
// ws.toolloop.state (no unknown turn), ws.toolloop.choice (send is not offered), ws.toolloop.confirmation (billable
// retry without acknowledgement), ws.toolloop.id, ws.toolloop.integrity, ws.service.read_only, ws.store.*.
Status resolveUnknownTurn(WorkspaceStore& store, const TaskId& task, std::string_view loopId, Resolution choice, const Actor& actor,
                          bool acknowledgePossibleDuplicateCharge, bool billable = true, IdGenerator& ids = processIdGenerator());
// MG-4765: several decisions, stored together or not at all.
struct LoopDecision {
    TaskId task;
    std::string loop;
    Resolution choice = Resolution::Abandon;
    bool acknowledgePossibleDuplicateCharge = false;
};
Status resolveUnknownTurns(WorkspaceStore& store, const std::vector<LoopDecision>& decisions, const Actor& actor, bool billable = true,
                           IdGenerator& ids = processIdGenerator());

}  // namespace mg::ws
