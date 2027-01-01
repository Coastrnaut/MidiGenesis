#pragma once
// Contextual AI actions (MG-594). Contract: specs/594-mg-594-contextual-ai-actions/contracts/contextual-actions.md.
// The person regenerates, varies or revises a selection, a section or a track from an editor (layered roll, classic roll,
// arrangement timeline). An editor context resolves to an exact target with the MG-453 region model (bars, tracks,
// chosen notes); locked tracks are excluded and named. `preview` is read-only: offline alternatives are computed in
// memory exactly as the engines compute them (MG-457 native generator = MG-113 selective regeneration; MG-456 native
// corrections), each checked with MG-362; the provider route shows the MG-453 minimized payload. A digest binds the
// preview to the branch head and the request. `create` (person only) refuses a changed digest, then stores the MG-453
// region instruction, one task over the target in the branch's open "Selection edits" session (MG-2582), one context.action record, and produces
// MG-363 candidates (offline: an MG-457 variant job or the MG-456 operation; provider: the host's seam after a
// context.dispatch record and the task's dispatch intent). The first stored candidate is held for approval (MG-454
// inbox); exactly one context.result record closes the action. The branch is never written: the person approves.
// Listing rebuilds actions from records only (interrupted, uncertain, stored, refused, failed) and never resends.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/private_gate.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_material.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/steering.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/inline_correction.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kContextActionEvent = "context.action";
inline constexpr const char* kContextDispatchEvent = "context.dispatch";
inline constexpr const char* kContextResultEvent = "context.result";
inline constexpr const char* kContextActionSchema = "mg.context.action/1";
inline constexpr const char* kContextDispatchSchema = "mg.context.dispatch/1";
inline constexpr const char* kContextResultSchema = "mg.context.result/1";
inline constexpr const char* kContextPayloadSchema = "mg.context.payload/1";
inline constexpr int kMaxContextAlternatives = 8;
inline constexpr std::size_t kMaxContextTextBytes = 2000;
inline constexpr std::uint64_t kMaxContextSeed = (1ull << 53) - 1;

enum class ContextSurface { LayeredRoll, ClassicRoll, Timeline };
enum class ContextTargetKind { Selection, Section, Track };
enum class ContextActionKind { Regenerate, Vary, Revise };
enum class ContextRoute { Offline, Provider };
std::string_view contextSurfaceName(ContextSurface s);        // layered_roll | classic_roll | timeline
std::string_view contextTargetName(ContextTargetKind k);      // selection | section | track
std::string_view contextActionName(ContextActionKind k);      // regenerate | vary | revise
std::string_view contextRouteName(ContextRoute r);            // offline | provider
std::string contextActionLabel(ContextActionKind a, ContextTargetKind t);  // e.g. "Regenerate selection"

struct EditorContext {
    ContextSurface surface = ContextSurface::LayeredRoll;
    std::vector<StableId> notes;   // selected notes
    std::vector<StableId> tracks;  // selected tracks
    StableId activeTrack = 0;      // 0 = none
    int fromBar = 0, toBar = 0;    // 1-based inclusive section / range; 0 = none
    // MG-4079: which part the person chose last, and the range's own tracks. Neither is written to the stored request.
    tl::SelectionPart newest = tl::SelectionPart::None;
    std::vector<StableId> rangeTracks;
    bool widened = false;          // MG-1584: the selected range did not start and end on bar lines (not serialized)
};
// MG-1584: the shared selection as an editor context, the same for every editor surface: notes, tracks, the active track
// and the selected range as whole bars (RangeScope [firstBar, endBar) 0-based -> fromBar..toBar 1-based inclusive).
EditorContext editorContextFromSelection(const tl::SharedSelection& selection, ContextSurface surface);

struct ContextTarget {
    ContextTargetKind kind = ContextTargetKind::Selection;
    int fromBar = 1, toBar = 1;             // 1-based inclusive
    std::vector<std::string> tracks;        // unlocked target tracks, song order
    std::vector<std::string> lockedTracks;  // excluded because locked
    std::vector<StableId> notes;            // chosen notes (selection only)
    std::string label;                      // e.g. "Bass, bars 5-6"
};

struct TargetAvailability {
    ContextTargetKind kind = ContextTargetKind::Selection;
    bool available = false;
    std::string code, reason;  // why not (ctx.empty, ctx.locked, ...)
    std::string bars;          // MG-4079: "bar 20", "bars 4-6"; empty when not available
    bool chosen = false;       // MG-4079: the target of the part that the person chose last
};
// Errors: ctx.empty (nothing to act on), ctx.locked (every target track locked), ctx.bars (outside 1..100000).
Result<ContextTarget> resolveContextTarget(const Composition& song, const EditorContext& context, ContextTargetKind kind);
// Selection, section, track; with the bars chosen last (MG-4079) section, selection, track. The section target of bars
// chosen last works on the range's tracks that have a note starting there, or on all of them when none has.
std::vector<TargetAvailability> contextTargets(const Composition& song, const EditorContext& context);
// MG-1584: the target's span [start of fromBar, end of toBar) through the song's meter-aware time map, and the line that
// confirms it as a musical range, e.g. "bars 4-6 (bar 4 in 4/4, bars 5-6 in 3/4), from bar 4 beat 1 to the end of bar 6"
// (plus "; the selection was widened to whole bars" when `widened`).
std::pair<Tick, Tick> contextRangeTicks(const Composition& song, const ContextTarget& target);
std::string contextRangeText(const Composition& song, const ContextTarget& target, bool widened = false);

struct ContextActionRequest {
    ContextActionKind action = ContextActionKind::Regenerate;
    ContextTargetKind target = ContextTargetKind::Selection;
    EditorContext context;
    std::string text;                    // the person's words (required for the provider route)
    std::uint64_t seed = 1;              // 0..2^53-1
    int count = 1;                       // vary 1..8; regenerate and revise 1
    std::optional<NativeCorrection> edit;  // revise offline: the MG-456 operation
    edit::Steering steering;               // MG-2582: regenerate and vary; stored and sent only when a choice is made
    ContextRoute route = ContextRoute::Offline;
    std::string providerProfile = "offline";  // provider: "pp_" + 16 hex
    std::string model;                        // provider: display label (<= 128 bytes)
    bool mock = false;                        // provider: the host's adapter is a scripted mock
    // MG-4378: set by the studio's window when the person presses its button: the answers are then proposals of this action
    // and may change notes that an AI wrote. A program that calls the service leaves it out, and the song refuses such an
    // answer. Not part of the record, the payload or the digest.
    std::optional<ws::Actor> person{};
};
// MG-1581 AC-3: the one request builder of the editor menu and the toolbar (vary: 3 alternatives, otherwise 1; revise
// offline: transpose up 2 semitones), and the toolbar's target: the first available target in the menu's order
// (see contextTargets); nullopt when none is available, or when what the person chose last is refused (locked, MG-4079):
// another target would be one that the person didn't ask for.
ContextActionRequest contextActionRequest(const EditorContext& context, ContextActionKind action, ContextTargetKind target, std::uint64_t seed);
std::optional<ContextTargetKind> toolbarTarget(const std::vector<TargetAvailability>& availability);
// MG-3551 FR-006 (amendment 001): the words a right-click action starts with when the person has written none: the
// action, the bars and the roles of the tracks, never a name from the file. The dialog puts them in the words box; the
// person reads, edits and sends them. Nothing is sent by this, and the provider route still refuses empty words (ctx.text).
// Errors: those of resolveContextTarget.
Result<std::string> suggestedContextWords(const Composition& song, const ContextActionRequest& request);
// Errors: ctx.count, ctx.seed, ctx.text, ctx.edit, ctx.steering, ctx.profile.
Status validateContextRequest(const ContextActionRequest& request);
Json contextRequestToJson(const ContextActionRequest& request);  // canonical

struct ContextAlternative {
    int index = 0;
    std::uint64_t seed = 0;
    std::string outcome;  // change | no_change | refused
    std::string code;     // refused: issue or error code
    std::string reason;   // MG-4131: refused: why, in words
    std::size_t added = 0, removed = 0, modified = 0;
    std::vector<StableId> skipped;  // locked notes left alone (revise)
    std::vector<edit::SteeringResult> steered;  // MG-2582: one per target track of a change, when steering was asked
    NotePatch patch;
};

struct ContextActionPreview {
    ContextActionRequest request;
    ContextTarget target;
    std::string branch;
    ws::RevisionId base;
    std::string role;
    std::string engine;     // e.g. "MG-113 selective regeneration (MG-457 variant job, offline)"
    std::string routeText;  // "offline engine (no model)" | "provider pp_... model x (mock)"
    std::vector<ContextAlternative> alternatives;  // offline only
    std::string payload, payloadHash, scopeText;   // provider only (MG-453 payload)
    std::string digest;     // SHA-256(base revision + canonical request)
    std::string rangeText;  // MG-1584: contextRangeText of the target, shown as "Range: ..." under the first line
    int changing() const;   // alternatives with a change
    // MG-4148: why an offline preview offers nothing to create ("Refused: REASON.", "No alternative changes the song; N of M
    // were refused: REASON." or "Nothing would change; there is nothing to create."); "" when something changes or for a model.
    std::string nothingText() const;
    std::string text() const;  // every line, no colour needed
};

struct ContextProviderCall {
    std::string action, role, providerProfile, model;
    bool mock = false;
    std::string payload, payloadHash;  // exact bytes and their SHA-256
    ai::SongContent content;           // MG-4338: what the payload holds of the song; goes with each request
    int count = 1;
    std::uint64_t seed = 1;
    // MG-4048: set by the service. A seam that sends several requests hands each good answer (and the model that served
    // it) over here before it sends the next one; the answer is then judged and stored at once. A non-ok Status (the
    // song could not be written) means: send nothing more for this action.
    std::function<Status(const Json& roleResult, const std::string& servedModel)> onAnswer;
    // MG-4443: set by the action's window. A seam calls it right before each request: which one (from 1), of how many, and how
    // to end that request while it runs. False: the person has cancelled; nothing more is sent (kContextCancelled).
    std::function<bool(int number, int of, std::function<void()> stop)> onRequest;
    // MG-4740: set by the service. A seam asks it right before each request: a refusal (ctx.locked) names the lock that is now in
    // the way of every answer; nothing more is sent.
    std::function<Status()> stillAllowed;
    // MG-4822: set by the action's window. A seam calls it before onRequest with the question how many milliseconds that request is
    // still held back here after a rate limit (0 = not held, or it has left).
    std::function<void(std::function<std::int64_t()> waitMs)> waitSource;
    // MG-4036: set by the service from the base version: the song's origin and identity. The seam puts it on every
    // request it sends, so the provider chain refuses an imported song the person has not confirmed. Never sent.
    ai::sendrights::Material material;
    // MG-611: set by the service from the base version. The seam puts them on every request it sends, so that the privacy
    // layer can withhold the track names and give an answer its real names back. Never sent.
    std::vector<ai::TrackAlias> songTracks;
};
inline constexpr const char* kContextCancelled = "ctx.cancelled";  // MG-4443: not asked for, because the person had cancelled
// MG-4844: the action was made for another model than the one that is connected now; nothing was sent.
inline constexpr const char* kContextModelChanged = "ctx.model_changed";
inline constexpr const char* kContextNoProvider = "ctx.provider_unavailable";
inline constexpr const char* kContextSwitchedOff = "ctx.switched_off";  // MG-4844: AI was switched off while the alternatives were asked for
// MG-4131: the failures of an answer that was received, and so paid for, but cannot be read.
inline constexpr const char* kContextReplyCutOff = "ctx.reply_cut_off";
inline constexpr const char* kContextReplyMalformed = "ctx.reply_malformed";
struct ContextProviderFailure {  // MG-4048: the request that ended the action early
    std::string code, message;
    std::string servedModel;  // MG-4131: the model that served a received reply ("" = none or unknown)
    std::string replyText;    // MG-4448: the reply's own words, only to show them to the person; never stored, sent or logged
    // MG-4969: the answer arrived and was refused for its model: it is kept with its notes, whatever the code says.
    bool otherModel = false;
    std::optional<Json> answer;  // nullopt: it could not be read as one object
};
// MG-4131 FR-007: a failure that is a paid reply the chain or the action refused after it was received (cut off, not one
// result object, or any response.* refusal of the provider chain, and provider.malformed), so it is kept under "Refused
// AI answers" with its own code. Failures before or without a reply (network, limits, refusals on this computer) are not.
bool contextFailureIsRefusedReply(const std::string& code);
struct ContextProviderReply {
    std::vector<Json> roleResults;  // answers not handed to onAnswer: one mg.role.result/1 per alternative, on the base version
    std::int64_t requests = 1;      // requests really sent, a failed one included
    std::optional<std::int64_t> tokens;  // nullopt = unknown
    std::vector<std::string> servedModels;  // MG-3798: the model name of each answer, as roleResults; may be shorter
    std::size_t delivered = 0;      // MG-4048: answers already handed to onAnswer
    int planned = 0;                // MG-4378: requests that the seam meant to send; 0 = one for each alternative
    std::optional<ContextProviderFailure> failure;  // MG-4048: set when a request failed, was cut off or was malformed
};
// The host's provider path (provider factory chain and the MG-590 fallback). Empty = no provider available.
using ContextProviderSeam = std::function<Result<ContextProviderReply>(const ContextProviderCall&)>;

enum class ContextActionState { Interrupted, Uncertain, Stored, Refused, Failed };
std::string_view contextActionStateName(ContextActionState s);  // interrupted | uncertain | stored | refused | failed

struct ContextActionView {
    std::string id;  // context.action event id
    ContextActionKind action = ContextActionKind::Regenerate;
    ContextTargetKind target = ContextTargetKind::Selection;
    ContextSurface surface = ContextSurface::LayeredRoll;
    ContextRoute route = ContextRoute::Offline;
    std::string label, branch, base, role, engine, providerProfile, model, digest, instruction;
    bool mock = false;
    int count = 1;
    ws::SessionId session;
    ws::TaskId task;
    bool dispatched = false;
    ContextActionState state = ContextActionState::Interrupted;
    std::vector<std::string> candidates;  // stored candidate record hashes
    std::string code;
    std::string failure;  // MG-4048: the code that ended a stored action early ("" = none, and in older records)
    // MG-4400: why an answer could not be stored, in words, and how many arrived without being stored ("" and 0 = none).
    std::string failureReason;
    int unstored = 0;
    std::string unstoredText() const;  // "1 more answer arrived but could not be stored: ..."; "" when none was
    // MG-4131: why the first refused answer or alternative was refused, in words, and how many received answers were refused
    // and kept (refused_answer.h), with or without readable notes; empty and 0 in older records.
    std::string reason;
    int refused = 0, refusedWithNotes = 0;
    int notRequested = 0;  // MG-4378: alternatives that were not requested, because the song refused an answer; 0 in older records
    std::string refusedText() const;  // the reason, where the answers are kept, and notRequested; "" when none was kept
    std::int64_t requests = 0;
    std::optional<std::int64_t> tokens;
    ws::UtcTime at;
    std::string stateText() const;
};

// MG-2582: contextual actions of one branch are tasks of one guided session with this brief; a new one starts when none is
// active or the newest has kMaxSelectionEdits tasks.
inline constexpr const char* kSelectionEditsBrief = "Selection edits";
inline constexpr std::size_t kMaxSelectionEdits = 100;
// The sessions named by context.action records (older ones held one action each).
Result<std::set<ws::SessionId>> contextActionSessions(ws::WorkspaceStore& store);

// MG-4448: an answer that arrived, was judged, and could not be stored in the song. In memory only.
struct UnstoredAnswer {
    std::string text;                      // the reply's own words, for the person to read and copy; "" = it had none
    CandidateProvenance provenance;
    IngestResult accepted;                 // a usable answer: becomes a candidate
    std::optional<RefusedAnswer> refused;  // set: goes under "Refused AI answers" instead
};

// MG-4400: an action whose answers are stored in the song, but whose end could not be written (the song file was locked, for
// example): Approvals does not list them yet. In memory only; reopening the song lists them as recovered.
struct UnfinishedAction {
    std::string id;                       // context.action event id
    ws::SessionId session;
    std::vector<std::string> candidates;  // stored candidate record hashes
    bool listed = false;                  // the first of the two writes succeeded
    std::string result;                   // the result record still to be written (JSON)
    int asked = 0;                        // how many answers the person asked for
    std::string unstoredText;             // as ContextActionView::unstoredText()
    std::string reason;                   // why the last try failed, in words
    bool recorded = false;                // the second write succeeded for all that is stored now
    // MG-4448: what storeUnstored() needs. The answers belong to `base`, the song's version when the request was made.
    std::vector<UnstoredAnswer> unstored;
    std::string unstoredReason;           // why storing them failed last, in words
    ws::TaskId task;
    std::string stage;                    // the candidate that puts the task into Approvals
    PlannedTask plan;                     // for a task of its own, once the first one is decided
    std::string branch;
    std::uint64_t seed = 0;
    std::string title;                    // MG-4378: what was asked for, as a refused answer names it
    std::optional<ws::Snapshot> base;
    std::optional<ws::PersonsStep> step;  // MG-4378: whose proposals the late answers are, as for those stored at once
    std::string refusedText() const;      // where its refused answers are kept, for the window that still holds another answer; "" for none
};

class ContextActionService {
public:
    using Clock = std::function<ws::UtcTime()>;
    // The services must share one store and outlive this object.
    ContextActionService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});

    // Read-only. Errors: validateContextRequest errors, target errors, ctx.provider_unavailable, ws.service.*.
    Result<ContextActionPreview> preview(std::string_view branch, const ContextActionRequest& request, bool providerAvailable);
    // The person's create. Refused before anything is stored: ctx.not_permitted, ws.service.read_only, ctx.stale,
    // ctx.no_change, ctx.provider_unavailable and preview errors. Afterwards the outcome is recorded in the view.
    // MG-4400: a store error ends the action; the answers stored before it are listed. ctx.kept_unlisted: they are stored, but
    // listing them failed; `unfinished` (when given) is then set and finish() tries it again.
    // MG-4448: `unfinished` also holds each answer that could not be stored. ctx.answer_unstored: no answer became a candidate;
    // the action stays open until storeUnstored() or discardUnstored().
    Result<ContextActionView> create(std::string_view branch, const ContextActionRequest& request, std::string_view digest,
                                     const TaskActor& actor, const ContextProviderSeam& seam = {},
                                     std::optional<UnfinishedAction>* unfinished = nullptr);
    // Lists the stored answers in Approvals and records the action's end. Can be called again until it succeeds; sends nothing.
    Status finish(UnfinishedAction& action);
    // MG-4448: stores the answers that wait in `action.unstored`, as they would have been on arrival, lists them and counts them
    // in the action's record. Each one leaves the list once it is stored, so another try never stores it twice. Sends nothing.
    Status storeUnstored(UnfinishedAction& action);
    // The person gives them up. Records the action's end; an error means only that the end could not be written.
    Status discardUnstored(UnfinishedAction& action);
    // From records only; never runs or sends anything. Oldest first. Errors: ctx.record, ws.store.*.
    Result<std::vector<ContextActionView>> list();
    Result<ContextActionView> load(std::string_view actionId);  // ctx.unknown

private:
    ws::UtcTime now() const;
    Status append(const char* kind, const Json& payload);
    // Moves the task on when it is in state `from`; otherwise it does nothing.
    Status moveTask(const ws::SessionId& session, const ws::TaskId& task, TaskState from, TaskState to, const std::string& why);
    Status startTask(const ws::SessionId& session, const ws::TaskId& task, const TaskActor& actor);  // approves the plan, up to Running
    Status openTaskFor(UnfinishedAction& action);  // a task that takes a late candidate
    Status storeLate(UnfinishedAction& action, const UnstoredAnswer& answer, Json& record);
    // Adds `task` to the branch's selection-edits session, or starts one with it.
    Result<std::pair<ws::SessionId, ws::TaskId>> addEdit(std::string_view branch, PlannedTask task, std::uint64_t seed, const TaskActor& actor);
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

}  // namespace mg::orch
