#pragma once
// Revision request (MG-505). Contract: specs/505-mg-505-revision-request/contracts/revision-request.md.
// The person asks for a revision of one stored candidate (MG-363) in words ("make the fill in bar 4 sparser") over a
// region of that candidate (bars, tracks, optional chosen notes), either as a typed offline edit applied now (MG-456
// native transpose / velocity / remove / length, or an exact note change) or as a natural-language request for a
// provider profile. Saving comes first: the request text is stored as an MG-456 correction request (region instruction
// + candidate.correction) and one revision.request record names the route, the provider profile and model label, the
// exact payload hash and what the person chose to include, before anything else happens. The result is always a NEW
// child candidate of the same task and base (MG-456 storeCorrectionCandidate: inside the region on the parent's music,
// inside the task scope and every lock on the base, different from the parent); the parent and the base are never
// written. Provider route: beginRevisionDispatch refuses without the person's consent confirmation for that profile
// (the host's consent gate), in a paused, cancelled or completed session, and when an earlier dispatch of the request
// has no recorded outcome (its outcome is unknown and it may have been charged) unless the person acknowledges that;
// it records revision.dispatch with the payload hash BEFORE returning the work, so a crash leaves a visible uncertain
// request that is never resent automatically. The host sends the exact payload through its provider factory (guarded
// transport, budget, audit); finishRevisionDispatch validates the reply (MG-362 ingestion on the parent's music, then
// the child checks) and records exactly one revision.result (stored, refused or failed). The payload is minimized: the
// MG-453 region payload of the parent's music (in-scope notes only), the request text, and only the annotation note
// and preference reasons the person explicitly included. Listing rebuilds every request from records and sends
// nothing. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/inline_correction.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRevisionRequestEvent = "revision.request";
inline constexpr const char* kRevisionDispatchEvent = "revision.dispatch";
inline constexpr const char* kRevisionResultEvent = "revision.result";
inline constexpr const char* kRevisionRequestSchema = "mg.revision.request/1";
inline constexpr const char* kRevisionDispatchSchema = "mg.revision.dispatch/1";
inline constexpr const char* kRevisionResultSchema = "mg.revision.result/1";
inline constexpr const char* kRevisionPayloadSchema = "mg.revision.payload/1";
inline constexpr std::size_t kMaxRevisionTextBytes = 2000;
// MG-1299: a failed provider request may be retried by the person at most 3 times; a stored failure reason is at most
// 500 bytes (redacted, cut between letters).
inline constexpr int kMaxRevisionRetries = 3;
inline constexpr std::size_t kMaxRevisionReasonBytes = 500;

enum class RevisionRoute { Offline, Provider };
std::string_view revisionRouteName(RevisionRoute r);  // offline | provider

struct RevisionRequestSpec {
    std::string parent;  // candidate record hash
    std::string text;    // what to change, 1..2000 bytes
    int fromBar = 1, toBar = 1;          // region on the candidate, 1-based inclusive
    std::vector<std::string> tracks;     // empty = every track
    std::vector<StableId> notes;         // optional chosen notes
    RevisionRoute route = RevisionRoute::Offline;
    std::optional<NativeCorrection> typedEdit;  // offline: a native edit, or
    std::optional<NotePatch> exactEdit;         // offline: an exact note change relative to the parent's music
    std::string providerProfile = "offline";    // provider route: an MG-483 profile id
    std::string model;                          // provider route: display label
    bool mock = false;                          // provider route: the host's adapter is a scripted mock
    bool includeAnnotation = false;             // include the candidate's latest annotation note (MG-503)
    bool includePreferenceReasons = false;      // include the reasons of active choices naming the candidate (MG-504)
    std::string revises;  // MG-1297: the failed or refused request this one revises (record key written only when set)
};

struct RevisionPayload {
    Json payload;  // mg.revision.payload/1
    std::string bytes;  // exact canonical text a provider would receive
    std::string hash;   // SHA-256 hex of bytes
    std::size_t size = 0;
    std::string scopeText;
    std::vector<std::string> included;  // "annotation" and/or "preference_reasons"
};
// The exact minimized payload (read-only). Errors: orch.revision.text, orch.revision.region, orch.annotation.record,
// orch.preference.record, cand.*.
Result<RevisionPayload> previewRevisionPayload(ws::WorkspaceService& song, const RevisionRequestSpec& spec);

enum class RevisionState { Saved, Uncertain, Stored, Refused, Failed };
std::string_view revisionStateName(RevisionState s);  // saved | uncertain | stored | refused | failed

struct RevisionRequestView {
    std::string id;          // revision.request event id
    std::string correction;  // MG-456 correction request id
    ws::TaskId task;
    std::string parent;
    RevisionRoute route = RevisionRoute::Offline;
    std::string text;
    std::string providerProfile, model;
    bool mock = false;
    std::string payloadHash;
    std::vector<std::string> included;
    RevisionState state = RevisionState::Saved;
    int dispatches = 0;
    std::string child;  // stored child candidate record hash
    std::string code;   // refused / failed code
    std::string reason;  // MG-4131: refused: why, in words ("" in older records)
    bool kept = false, keptNotes = false;  // MG-4131: the received answer is kept (refused_answer.h), with readable notes
    std::string revises;  // MG-1297: the request this one revises; empty for every other request
    // MG-1299, failed provider requests recorded by finishRevisionDispatchFailed (empty in older records): `reason` above
    // holds the failure's words; the stop facts of the reply; the person's retries made so far.
    std::string stopReason;
    std::optional<std::int64_t> outputTokens, reasoningTokens;
    int retries = 0;
    ws::UtcTime at;
    std::string stateText() const;
    // MG-1299: failed, provider route and fewer than kMaxRevisionRetries retries. Read from records only.
    bool retryAvailable() const;
};

// The person saves the request first. Errors: orch.revision.not_permitted, ws.service.read_only, orch.revision.text,
// orch.revision.region, orch.revision.edit (offline route without exactly one edit; provider route with an edit),
// orch.revision.profile (provider route with "offline" or an invalid id), cand.*, ws.store.*.
Result<RevisionRequestView> saveRevisionRequest(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionRequestSpec& spec,
                                                const TaskActor& actor, ws::UtcTime at);
// Offline route: builds the typed edit on the parent's music and stores the child. Refusals are recorded as a refused
// result. Errors: orch.revision.unknown, orch.revision.route, orch.revision.done, ws.service.read_only, ws.store.*.
Result<RevisionRequestView> applyOfflineRevision(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                 const TaskActor& actor, ws::UtcTime at);

struct RevisionDispatch {
    std::string request;
    std::string dispatch;  // revision.dispatch event id
    RevisionPayload payload;
    std::string role, providerProfile, model;
    bool mock = false;
    bool rerun = false;  // an earlier dispatch had no recorded outcome
};
// Errors: orch.revision.not_permitted, orch.revision.unknown, orch.revision.route, orch.revision.done,
// orch.revision.consent, orch.revision.session (paused, cancelled or completed session), orch.revision.uncertain,
// orch.revision.payload (the payload no longer matches the saved request: the candidate's annotation or choices changed),
// ws.service.read_only, ws.store.*.
Result<RevisionDispatch> beginRevisionDispatch(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId, bool consentConfirmed,
                                               bool acknowledgeCharged, const TaskActor& actor, ws::UtcTime at);

struct RevisionReply {
    Json roleResult;  // mg.role.result/1 on the parent's music
    std::int64_t requests = 1;
    std::optional<std::int64_t> tokens;  // nullopt = unknown
    std::string servedModel;             // MG-3798: the model name of the answer; empty = not reported
};
// Validates and stores the outcome of one dispatch (exactly one result record). Errors: orch.revision.unknown,
// orch.revision.dispatch (not the open dispatch), ws.service.read_only, ws.store.*.
Result<RevisionRequestView> finishRevisionDispatch(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionDispatch& dispatch,
                                                   const Result<RevisionReply>& reply, ws::UtcTime at);

// MG-1299: records the failed outcome of the open dispatch from a normalized provider response (resp.ok == false, for
// example a length stop with no answer): code = resp.failure.code, reason = the redacted failure message (<= 500 bytes),
// the stop facts from resp.stopReason and resp.usage (reasoning tokens only when usage.reasoningReported). Nothing is
// resent. Errors: orch.revision.unknown, orch.revision.dispatch, orch.revision.reply (resp.ok is true),
// ws.service.read_only, ws.store.*.
Result<RevisionRequestView> finishRevisionDispatchFailed(ws::WorkspaceService& song, ws::IdGenerator& ids, const RevisionDispatch& dispatch,
                                                         const ai::StructuredResponse& normalized, ws::UtcTime at);

// MG-1299: the person's Retry of a failed provider request. Records revision.dispatch {retryOf: <failed result id>}
// BEFORE returning the work; the host sends it through its usual consent, budget, audit and guarded transport and
// stores the outcome with finishRevisionDispatch or finishRevisionDispatchFailed. Nothing ever calls this by itself.
// Errors: orch.revision.not_permitted (agent), ws.service.read_only, orch.revision.unknown, orch.revision.route
// (offline), orch.revision.not_failed (any state but failed), orch.revision.retry_limit (3 retries made),
// orch.revision.consent, orch.revision.session, orch.revision.payload, ws.store.*.
Result<RevisionDispatch> beginRevisionRetry(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId, bool consentConfirmed,
                                            const TaskActor& actor, ws::UtcTime at);

// MG-1297: the person revises a request whose outcome was failed or refused (opened from the history). A NEW request is
// saved through saveRevisionRequest with every saved field of the original (candidate, region, tracks, chosen notes,
// route, provider profile, model label, inclusions, offline edit) and the new text, linked by `revises`. Nothing is
// dispatched, applied or sent, no budget is reserved and the original's records, the candidate and every branch head stay
// as they were; sending the new request later goes through beginRevisionDispatch (consent). Saved, uncertain (may have
// been charged; MG-505 no-resend) and stored requests are refused. Errors: orch.revision.not_permitted,
// ws.service.read_only, orch.revision.unknown, orch.revision.not_failed, plus those of saveRevisionRequest.
Result<RevisionRequestView> reviseFailedRevision(ws::WorkspaceService& song, ws::IdGenerator& ids, std::string_view requestId,
                                                 std::string text, const TaskActor& actor, ws::UtcTime at);

// From records only; never sends anything. Oldest first.
Result<std::vector<RevisionRequestView>> revisionRequests(ws::WorkspaceService& song, const ws::TaskId& task);
Result<RevisionRequestView> loadRevisionRequest(ws::WorkspaceService& song, std::string_view requestId);

}  // namespace mg::orch
