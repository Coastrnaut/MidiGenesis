#pragma once
// Full song workflow (MG-375, owner amendment 2026-12-01). Contract: specs/375-mg-375-full-song-workflow/contracts/full-song.md.
// Composes the five-minute, seven-track, 160-bar reference study (MG-060 request; sections 16/32/32/16/48/16) in
// durable stages over draft branches: plan (skeleton draft), foundation (piano, lead), rhythm section (bass, drums),
// orchestration (strings, pad, arpeggio) and a bounded MG-374 critique review. Every role task is one track in an
// 8-bar window inside one section (an MG-358 plan task); each stage runs its windows as MG-373 parallel batches (even
// windows, then odd windows, so adjacent windows of a track never collide) over the previous merged draft, with all
// provider calls drawn from one MG-373 shared budget. Variants: offline (native engine), plan-only (one provider
// request per window) and curated tool-use (the three read-only MG-374 evaluation tools in an MG-174 tool loop);
// rejected answers are repaired by bounded re-asks. The report compares variants on symbolic metrics, repair turns,
// calls, tool calls, tokens and an illustrative cost estimate; mock providers are labelled as mocks, and a real
// provider run stays pending owner approval (MG-375 real gate). Main changes only by the person's approval of the
// final draft. Part of mg_core: no Qt, no network (provider instances come from the caller's factory).
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/engine_swap.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/window_answers.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

// MG-1144: PlanFeedback (P+) sends no tools; after a rejected draft it sends the issue lines back as one plain user turn.
enum class WorkflowVariant { Offline, PlanOnly, ToolUse, PlanFeedback };
std::string_view workflowVariantName(WorkflowVariant v);  // offline | plan_only | tool_use | plan_feedback

inline constexpr int kStudyWindowBars = 8;
inline constexpr int kMaxWorkflowRepairs = 4;
inline constexpr int kMaxWorkflowCritiqueRounds = 3;
inline constexpr const char* kRealRunStatus = "pending owner approval (MG-375 real gate)";
inline constexpr const char* kMockStatement =
    "Scripted mock providers: the numbers describe the scripts and the harness, not the behaviour of any real model.";
// MG-1144 (b19 section 2.2, verbatim): the P+ feedback turn; <issue lines> is the shared issue lines joined with '\n'.
inline constexpr const char* kPlanFeedbackSentence =
    "The draft was checked and has these issues: <issue lines>. Fix them and answer again.";
std::string planFeedbackTurn(const std::vector<std::string>& issueLines);
inline constexpr const char* kCostBasis = "illustrative estimate: 1 micro-unit per reported token (no real price list)";

gen::ComposeRequest referenceStudyRequest();
Result<Composition> offlineReference();
Composition studySkeleton(const Composition& reference);

struct StudyWindow {
    std::string key;    // <track>@<from>-<to>
    std::string track;  // track name in the reference; local use only (plan, records, batching), never sent (MG-4717)
    std::string role;   // role profile of the task kind
    TaskKind kind = TaskKind::Orchestration;
    int section = 0;    // section index
    int index = 0;      // window index within the track (even / odd batches)
    int fromBar = 1, toBar = 1;  // 1-based, inclusive
    StableId trackId = 0;        // MG-4717: the reference track's stable id (0 = unknown)
};
std::vector<StudyWindow> studyWindows(const Composition& reference, int windowBars = kStudyWindowBars);
// MG-3034: the positions of `windows` in the order the workflow starts them (stages, then its batches). `scopes`: the bars each window
// declares, by its key (MG-4768: a window that meets an earlier one of its batch runs after it); one that isn't there has its own bars.
std::vector<std::size_t> windowRunOrder(const std::vector<StudyWindow>& windows, const std::map<std::string, IngestScope>& scopes = {});
Result<TaskGraph> studyPlan(const std::vector<StudyWindow>& windows);
// Notes of the window's track whose onset lies in the window; sustains are clipped at the section end (counted). MG-5403: a note that
// starts a little early for the next section (startsEarlyFor) belongs to the first window of that section, not to the one before.
// Reference notes sharing start and pitch become one note, the longer (MG-2166 refuses a patch that writes two).
NotePatch windowPatch(const Composition& reference, const StudyWindow& w, int* clipped = nullptr);
// From the window start to the last bar the window's (clipped) notes touch, never beyond the section. The first window of a section
// after the first one also takes notes that start a little early (IngestScope::earlyTicks).
IngestScope windowScope(const Composition& reference, const StudyWindow& w);
// MG-4717: the `task` a window request sends: "track<i>@<from>-<to>", i the position of the window's track (by id) in `base`,
// or "track@<from>-<to>" when it is not there. Never built from a name.
std::string windowSentTask(const Composition& base, const StudyWindow& w);
// The one way back: the window whose request sends this task, or null when none or more than one does. Whatever reads a request
// (records, tool log, checkpoint, test mocks) names its window by this window's key.
const StudyWindow* windowOfSentTask(const Composition& base, const std::vector<StudyWindow>& windows, const std::string& task);
// The canonical request text of a window (user turn); `repair` > 0 adds the attempt and the issue codes, and MG-3817 the lines
// with the place of every issue when there are any. MG-4717: `base` is the song the request is built from; the `track` field
// is windowTrackWords(base, window) and the `task` field is built from those words, never from the window's name string.
std::string windowRequestText(const Composition& base, const StudyWindow& w, int repair = 0, const std::vector<std::string>& issues = {},
                              const std::vector<std::string>& issueLines = {});
// The version of that text: the SHA-256 of the requests of a small fixed song. A run resumes only a checkpoint of the same version.
std::string windowRequestTextSha256();

using ProviderFactory = std::function<std::unique_ptr<ai::ModelProvider>()>;

// MG-1144 (FS-D): the one validation call made on every draft of a provider window, in every arm.
struct DraftCheck {
    bool parsed = false;    // the draft is one JSON value
    bool accepted = false;  // the role-result checks passed
    IngestOutcome outcome = IngestOutcome::Quarantined;
    std::vector<std::string> lines;  // shared issue text (formatIssueLinesWithPositions / formatUnparsableDraftLine)
    std::size_t issuesTotal = 0;     // the full issue count before the cut
    std::vector<std::string> codes;  // issue codes in validator order (the repair turn's text)
    std::vector<IngestIssue> issues;  // the issues in validator order, not cut; empty for a draft that is not JSON
    Json value;                      // the parsed draft (parsed only)
    NotePatch patch;                 // accepted only
};
// The shared check: parse, then ingestRoleResultJson on the window's base snapshot and scope.
DraftCheck checkWindowDraft(const Composition& base, const IngestScope& scope, const std::string& text);
// MG-1144: one validation call as the run record keeps it: accepted, summarized or quarantined, and the shared issue lines.
struct DraftRecord {
    std::string outcome;
    std::vector<std::string> lines;
};
// MG-1144: per window, drafts received and validation calls made (always equal); native windows have 0/0.
struct FsdWindowCounts {
    std::string key;
    bool native = true;
    int drafts = 0, validationCalls = 0;
    std::size_t issuesTotal = 0;  // summed full issue counts of the window's drafts
    std::vector<DraftRecord> checks;  // one per draft, in order
    std::vector<std::string> baseRevisions;  // MG-3818: per check, the hash of the song version the draft was checked against
    std::vector<RepairComparison> repairs;   // MG-3818: each readable answer after a rejected one, compared with that one
    NoteOrigins origins;                     // MG-3819: of the notes the accepted answer adds
};

// MG-3019: where one stage is. Parts are windows; the review stage counts rounds. `deferred` parts were not written because
// a limit was reached (they are the time stop's remaining parts); `notAccepted` parts were tried and refused.
struct StageProgress {
    std::string name;          // plan | foundation | rhythm | orchestration | review
    int index = 1, count = 1;  // place from 1, stages of this compose (no review stage: one fewer)
    std::string state;         // running | done | partly deferred | deferred | failed (MG-1457)
    std::size_t planned = 0, written = 0, deferred = 0, notAccepted = 0;
    double seconds = 0;  // since the stage started
};

struct FullSongOptions {
    WorkflowVariant variant = WorkflowVariant::Offline;
    // Research mismatch item 12 (product route): the song the workflow composes. Unset = the MG-060 reference study
    // (referenceStudyRequest(), unchanged behaviour). Used by `midigenesis_ws compose` and the MCP tool song.compose_draft.
    std::optional<gen::ComposeRequest> request;
    ProviderFactory providers;      // PlanOnly / ToolUse: one provider per job
    bool providersAreMocks = true;  // carried into the report; real providers need an approved budget (MG-375 real gate)
    SharedBudgetLimits budget;      // shared by every worker and stage
    int workers = kDefaultParallelWorkers;
    int maxRepairs = 2;      // 0..kMaxWorkflowRepairs
    // MG-3817: the repair turn between two attempts also names the place of every issue, in every arm. Off = codes only.
    bool repairTurnLocation = false;
    int critiqueRounds = 1;  // 0..kMaxWorkflowCritiqueRounds (0 = no review stage)
    std::int64_t inputTokenEstimate = 2000;
    int maxOutputTokens = 4096;
    // MG-1457: when a stage after the plan fails, keep the drafts already written and report the failure (stage_failure)
    // instead of returning the error; the review stage does not run. Off = the error is returned (unchanged behaviour).
    // Plan-stage errors are errors in both modes.
    bool salvageOnStageFailure = false;
    // Reduced provider runs (a budget-limited real run): when set, only the windows it selects go to the provider;
    // every other window is composed by the native engine exactly as in the offline variant. Empty = every window.
    std::function<bool(const StudyWindow&)> providerWindows;
    // ToolUse only: extra read/analyze client tools for one window job, built from the job's base snapshot, window and
    // ingestion scope and offered after the three MG-374 evaluation tools (at most ai::kMaxStrictTools in all; the tool
    // loop refuses more). The tools must stay valid for the job (capture what they need by value). Empty = only the
    // MG-374 tools (unchanged behaviour). Used by the owner-approved effort-medium real run (2026-12-02).
    std::function<std::vector<ai::ClientTool>(const ws::Snapshot& base, const StudyWindow& w, const IngestScope& scope)> extraWindowTools;
    // ToolUse only (MG-1145): the options of each window's tool loop. Default-constructed = the loop's defaults
    // (unchanged behaviour); the GEN route of real_validation sets the turn bound and the result-byte bound.
    ai::ToolLoopOptions toolLoop;
    // ToolUse only (MG-1342, accept on check): asked after every tool call that ran; a returned text ends the attempt after
    // that turn (no further request) and is the window's answer byte for byte. The first text of the attempt is taken; the
    // workflow's own check then runs on it once, as on any answer. Empty = the model's final text (unchanged behaviour).
    std::function<std::optional<std::string>(const ai::ToolCall& call, const ai::ToolOutcome& outcome)> acceptedDraftOf;
    // ToolUse only (MG-1146): when set, the whole tool set of one window job (it replaces the MG-374 evaluation tools and
    // extraWindowTools). Empty = unchanged behaviour. The GEN route of real_validation sets it to its guarded read-only set.
    std::function<std::vector<ai::ClientTool>(const ws::Snapshot& base, const StudyWindow& w, const IngestScope& scope)> windowToolSet;
    // ToolUse only (MG-1215): runs each window's tool loop instead of ai::runToolLoop (same provider, request, tools and
    // toolLoop options). Empty = ai::runToolLoop (unchanged behaviour). real_validation's CLI backend runs the loop as one
    // Claude Code process through it.
    std::function<ai::ToolLoopResult(ai::ModelProvider& provider, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                                     const ai::ToolLoopOptions& opts)>
        toolLoopRunner;
    // MG-1631 test seam: the clock of the shared budget (milliseconds). Empty = the steady clock. budget.maxWallMs is
    // counted from the start of runFullSongWorkflow and checked before every window starts.
    std::function<std::int64_t()> clock;
    // MG-1144 test seams (never set by any CLI option): the per-draft check (empty = checkWindowDraft, the same for every
    // arm) and an observer called after every check.
    std::function<DraftCheck(const Composition& base, const IngestScope& scope, const std::string& text)> draftValidator;
    std::function<void(const StudyWindow& w, const DraftCheck& check)> onDraftChecked;
    // MG-4768 test seam (never set by any CLI option): the windows of the song. Empty = studyWindows(reference).
    std::function<std::vector<StudyWindow>(const Composition& reference)> planWindows;
    // MG-3019: called when a stage starts, after each batch of parts and when it ends. Empty = no call and no clock reading.
    std::function<void(const StageProgress& progress)> onStage;
    // MG-3028: the caller's cancel check, asked before every part starts (before the time check), once before the
    // review, before each of its rounds and once after it. Once it answers true no further part starts; the parts not started are cancelled and the report carries
    // cancelStop. A part that was already sent finishes, with its repairs. The check is asked from the threads that
    // write the parts, by one at a time. Empty = never cancelled.
    std::function<bool()> cancelRequested;
};

struct StageReport {
    std::string name;
    std::size_t jobs = 0, merged = 0, conflicts = 0, quarantined = 0, failed = 0, budgetExhausted = 0, cancelled = 0, analysis = 0;
    std::string draftBranch, draftHash;
};

// MG-1134: what one window answered, for the run records (never part of FullSongReport::toJson).
struct WindowAttempt {
    std::string text;                 // the answer as received; empty when none arrived
    bool passed = false;              // it passed the role-result checks
    std::vector<std::string> issues;  // check codes of an answer that did not pass
    std::string failureCode;          // the provider's or the tool loop's failure
    ai::FailureKind failureKind = ai::FailureKind::None;
    bool beforeSending = false;  // the failure happened before anything was sent
    int toolCalls = 0;
    // MG-3518: its tool loop ended at the provider-call limit (the loop's limit flag, or the CLI backend's cli.max_turns)
    bool stoppedAtToolLimit = false;
    // MG-1342: the answer is the draft of the attempt's n-th tool call that ran (n >= 1); -1 = the model's final text.
    // checkedReply is the text the model sent beside that call, by which its request is found.
    int fromCheck = -1;
    std::string checkedReply;
    // MG-3020: the requests of this attempt that left this program. Empty: not known (a loop runner that sends by itself).
    std::optional<int> requestsSent;
};
struct WindowReport {
    StudyWindow window;
    bool provider = false;  // false: composed by the native engine
    std::vector<WindowAttempt> attempts;
    NotePatch patch;  // of the answer (or engine result) that passed the checks
    int drafts = 0, validationCalls = 0;  // MG-1144: each job writes only its own record
    std::size_t issuesTotal = 0;
    std::vector<DraftRecord> checks;
    std::vector<std::string> baseRevisions;  // MG-3818, MG-3819: as in FsdWindowCounts
    std::vector<RepairComparison> repairs;
    NoteOrigins origins;
    JobOutcome outcome = JobOutcome::Failed;
    std::string errorCode;
    int declaredToBar = 0;  // MG-4768: the last bar the job declared (a note can ring past the window); 0: the window's own last bar
};

// MG-1631: a window not written because the time limit was reached.
struct RemainingWindow {
    int section = 0;
    std::string track;
    int fromBar = 1, toBar = 1;  // 1-based, inclusive
    std::string stage;           // foundation | rhythm | orchestration
    std::string key;
};
// MG-1631: what a time stop kept and what it left. The message names the limit only; the remaining windows are a list
// of their own. A complete section is one whose every window was merged (or had no notes to write).
inline constexpr const char* kTimeStopCritique = "skipped_time_stop";
struct TimeStop {
    std::string message;
    std::vector<int> completeSections;  // section indices, ascending
    std::optional<int> lastCompleteSection;
    std::vector<RemainingWindow> remaining;  // plan order
};
// MG-3028: what a cancel kept and what it left, in the time stop's shape: the complete sections, the last playable one and
// the parts not written because of the cancel (cancelled, plan order). Parts refused for other reasons keep their own
// outcome and are not listed.
inline constexpr const char* kCancelStopCritique = "skipped_cancel";
using CancelStop = TimeStop;
// MG-3028: critiqueStop after a cancel that came when the review had begun. The song is whole and stays; no cancelStop then.
inline constexpr const char* kCancelDuringCritique = "cancelled";

// MG-4432: a planned bar range of one track that the song does not have. Reasons: the constants in `missing`.
struct MissingPart {
    std::string key;      // window key
    std::string track;
    std::string section;  // section label
    int fromBar = 1, toBar = 1;  // 1-based, inclusive
    std::string reason;
    std::string code;     // the job's error or clash code, "" when there is none
    // MG-4933, context_stale only: the other part's track ("" when it is not a planned range) and the 1-based bars both share.
    std::string clashWith{};
    std::vector<int> clashBars{};
};
inline constexpr const char* kDraftMovedCode = "orch.parallel.base_moved";  // MG-5362: the code of missing::kDraftMoved
namespace missing {
inline constexpr const char* kInvalid = "invalid";      // no valid answer after the allowed tries
inline constexpr const char* kClash = "clash";          // held back: it clashes with another part
inline constexpr const char* kFailed = "failed";        // the request failed
inline constexpr const char* kBudget = "budget";        // the budget is used up
inline constexpr const char* kCancelled = "cancelled";
inline constexpr const char* kNoNotes = "no_notes";     // valid answers, but the whole track is empty
inline constexpr const char* kRefused = "refused";      // MG-1370: the AI service declined the request
inline constexpr const char* kNotAsked = "not_asked";   // MG-1370: the song stopped before this range was finished
inline constexpr const char* kDraftMoved = "draft_moved";  // MG-5362: finished, but the draft changed meanwhile; kept as a candidate
}  // namespace missing

// MG-1370: the bar range whose request the AI service declined. It ends the song: no retry, no further request.
struct StopRecord {
    std::string key, track;
    int fromBar = 1, toBar = 1;
    std::string code;  // refusal (the answer's stop reason) or the provider's failure code
};

// MG-1592: the state of one section. planned = written + paused + failed + empty, in bar ranges.
struct SectionState {
    std::string label;
    int fromBar = 1, toBar = 1;  // 1-based, inclusive
    std::size_t planned = 0, written = 0, paused = 0, failed = 0, empty = 0;
    std::string draftBranch;  // the draft that holds the written ranges, "" when there are none
};

// MG-1457: a draft kept after a stage failed: the plan draft, then each completed stage's draft, in order, and last the
// draft of the failed stage when parts of it were written (unfinished).
struct KeptDraft {
    std::string stage, branch, revision;
    bool unfinished = false;
};
// MG-1457: the stage that failed (salvageOnStageFailure), its error and the drafts kept before it.
struct StageFailure {
    std::string stage, code, message;
    std::vector<KeptDraft> kept;
    // Plain text for the person: where the compose stopped and why, then one line for each kept draft.
    std::string text() const;
};

struct FullSongReport {
    WorkflowVariant variant = WorkflowVariant::Offline;
    bool mock = false;
    std::string realRun = kRealRunStatus;
    std::vector<StageReport> stages;
    std::string title;  // the composed song's title
    std::string finalBranch, finalRevision, finalHash;
    std::string critiqueStop;  // "" when no review stage
    // MG-834 (R6-258, RP-178 F5-09): the stop's detail with the findings left ("" when no review stage) and the number of
    // critique rounds evaluated (kept or rolled back). JSON critique_detail, rounds_run.
    std::string critiqueDetail;
    std::size_t roundsRun = 0;
    std::size_t tracks = 0;
    int bars = 0;
    double seconds = 0;
    std::vector<int> sectionBars;
    std::size_t notes = 0, notesOutsideSection = 0, clippedNotes = 0;
    std::int64_t calls = 0, toolCalls = 0, repairTurns = 0, tokens = 0, costEstimateMicros = 0;
    std::map<std::string, double> metrics;  // known symbolic metrics of the final draft
    std::vector<WindowReport> windows;      // MG-1134: plan order; not in toJson
    std::vector<FsdWindowCounts> fsdWindows;  // MG-1144: window order; not in toJson
    // MG-1631: set when the time limit stopped the stages (JSON time_stop only then); the review stage did not run.
    std::optional<TimeStop> timeStop;
    // MG-3028: set when the caller's cancel check stopped parts (JSON cancel_stop only then); the review stage did not run.
    std::optional<CancelStop> cancelStop;
    // MG-4274: parts of the proposed draft (the newest version the review kept, else the final draft) that another engine wrote
    // or that are silent; only bars an engine was asked for, never those of a provider or of a part not written. Not in toJson.
    std::vector<gen::EngineSwap> engineSwaps;
    // MG-4432, both in plan order: what the song lacks, and single ranges a valid answer left empty in a track that has
    // notes elsewhere (information only).
    std::vector<MissingPart> missing, leftEmpty;
    std::optional<StopRecord> stop;  // MG-1370
    // MG-5362: the draft changed while a group was written. That group is kept as candidates (its ranges are in `missing`), nothing
    // more is asked, no review runs, and the final draft is the changed one. Not in toJson; `missing` says it.
    bool draftMoved = false;
    // MG-1457: set only when a stage failed with salvageOnStageFailure on (JSON stage_failure only then).
    std::optional<StageFailure> stageFailure;
    std::vector<SectionState> sections;  // MG-1592, song order
    Json toJson() const;
};

// MG-4432: a song with a
// missing part is never complete. The sentence and the lines are the text the person reads; the lines join neighbouring
// bar ranges of one track and reason.
// MG-1592: paused = every missing part was stopped by a limit or by the person, and nothing failed.
enum class SongOutcome { Complete, Incomplete, Stopped, Paused };
SongOutcome songOutcome(const FullSongReport& report);
std::string_view songOutcomeName(SongOutcome outcome);  // complete | incomplete | stopped | paused
std::string songOutcomeSentence(const FullSongReport& report);
std::vector<std::string> missingPartLines(const FullSongReport& report);
std::vector<std::string> leftEmptyLines(const FullSongReport& report);
// MG-3020: first the counts (accepted, attempted, never attempted), then one line for each part that is not accepted, with its
// reason. The states are those of windowOutcomesJson. `listedAbove`: parts named already (a stop's remaining list), only counted.
std::vector<std::string> windowStateLines(const FullSongReport& report, const std::vector<RemainingWindow>& listedAbove = {});
// What the compose command and the song tool show below their first sentence: the window states, then those details that the
// states do not say (a track whose valid answers had no notes, ranges left empty, the sections).
std::vector<std::string> composeDetailLines(const FullSongReport& report, const std::vector<RemainingWindow>& listedAbove = {});
// The fields both answers have besides addSongOutcome: `windows` (windowOutcomesJson), `cancelled` and `time_stop` (only when true).
void addComposeStop(Json& out, const FullSongReport& report);
// The caller's cancel stopped parts or the review.
bool composeCancelled(const FullSongReport& report);
// The missing parts in two lists without a common range: stopped by a limit or the person, and everything else.
bool isPausedReason(const std::string& reason);  // budget | cancelled
std::vector<MissingPart> pausedParts(const FullSongReport& report);
std::vector<MissingPart> failedParts(const FullSongReport& report);
// "Verse (bars 17-48): 20 of 28 ranges written, 8 paused; draft parallel/batch-5", one line per section.
std::vector<std::string> sectionLines(const FullSongReport& report);
// Everything below the sentence: "missing: ..", "paused: ..", "empty: .." and, when the song is not complete, "section: ..".
// `statesShown`: the parts that windowStateLines has a line for are left out.
std::vector<std::string> songOutcomeDetails(const FullSongReport& report, bool statesShown = false);
std::string missingReasonFor(JobOutcome outcome, const std::string& code);
// MG-4933: the missing part of a range from how its job ended; `windows` gives the track of the part it clashes with.
MissingPart missingPartOf(const StudyWindow& window, const std::string& section, const JobReport& job, const std::vector<StudyWindow>& windows);
// Adds outcome, complete, missing_parts (each with paused true or false), left_empty, stopped_at (null unless a request
// was declined) and sections to a JSON object.
void addSongOutcome(Json& out, const FullSongReport& report);

// Errors: orch.fullsong.options, orch.fullsong.provider, orch.fullsong.reference, MG-373 / MG-374 / ws errors.
Result<FullSongReport> runFullSongWorkflow(ws::WorkspaceService& service, const FullSongOptions& options);
// Metric deltas (b - a) and resource differences; carries the mock statement when either report is mocked.
Json compareReports(const FullSongReport& a, const FullSongReport& b);

}  // namespace mg::orch
