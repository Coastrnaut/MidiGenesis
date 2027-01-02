#pragma once
// Approval inbox (MG-454). Contract: specs/454-mg-454-approval-inbox/contracts/approval-inbox.md.
// One list of everything waiting for the person across the durable song sessions (MG-359): plans not yet approved
// (guided and collaborative sessions), stored candidates (MG-363) of tasks waiting approval that the person has not
// decided yet, and collaborative milestones in review. Items are sorted by session stage (plan, foundation, sections,
// arrangement, review, approval), then musical scope (whole song first, then by first bar), then task queue order,
// then creation time. Every item carries its real records: session, task, role, region bars, tracks touched, provider
// profile, model label and mock flag, base revision and whether the base is stale. Approve and reject go through the
// existing mode decisions (MG-367..369: plan decision, the person's compare-and-commit of a candidate on the session's
// branch, milestone decision), so they are durable decision records and only the person can make them; compare reads
// two stored candidates (or one against its base) and stores nothing. Nothing here sends or retries provider work.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/conflict_resolution.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

enum class InboxItemKind { Plan, Patch, Milestone };
std::string_view inboxItemKindName(InboxItemKind k);  // plan | patch | milestone

// The session stage a task kind belongs to: form/harmony/motif -> foundation, bass/rhythm -> sections,
// orchestration/expression -> arrangement, review -> review.
DurableSessionStage stageForTaskKind(TaskKind k);
int stageOrder(DurableSessionStage s);  // plan 0 .. done 6

struct InboxItem {
    InboxItemKind kind = InboxItemKind::Patch;
    ws::SessionId session;
    ws::SessionMode mode = ws::SessionMode::Guided;
    std::string branch;  // the session's branch name
    DurableSessionStage stage = DurableSessionStage::Plan;
    bool wholeSong = true;
    int fromBar = 0, toBar = 0;  // region of the task (sections) or 0
    std::vector<std::string> tracks;  // tracks the candidate touches (from its patch), sorted
    std::string role;
    std::string taskKey;
    std::optional<ws::TaskId> task;
    int queue = 0;
    std::string candidate;  // MG-363 record hash (patch only)
    std::string providerProfile, model;
    bool mock = false;
    std::size_t added = 0, removed = 0, modified = 0;
    std::string milestone;  // milestone only
    std::string planDigest;  // plan only
    std::optional<DecisionChoice> lastPlanChoice;  // plan only: newest decision on the current plan (reject / revise)
    bool stale = false;      // the candidate's base is no longer the head of the session's branch
    // MG-2010 (in memory only, never stored): stale, and the head's whole stored content (envelope hash) is the
    // candidate's base content again (after an undo, a redo or a restore): repreviewEquivalent() carries it onto the head.
    bool equivalentHead = false;
    std::string harmony;     // stale only: MG-1623 warning naming the bars whose chords or key changed ("" when none)
    // MG-1454: the replacement preview this candidate led to (record hash), or the candidate it replaces ("" = none).
    std::string replacedBy, replaces;
    // MG-1456: a stored, undecided candidate of an Interrupted or Uncertain task (listed in ApprovalInbox::recovered).
    bool recovered = false;
    // MG-2468 (guided patch items only, in memory, never stored): the offline analysis shown on every refresh without a
    // click: "Analysis: N added, N removed, N changed; tracks ...; locks ok | locks refused: ...; measures ..." or why it
    // could not be made (analysisFailed: the candidate can still be rejected, never approved by default).
    std::string analysis;
    bool analysisFailed = false;
    // MG-2468: the person's edit names the role's original candidate (record hash); an earlier edit of the same original
    // is superseded while a newer one waits. A discarded edit (MG-509 rejection) is not listed.
    std::string editedFrom;
    bool superseded = false;
    ws::UtcTime createdAt;
    std::string title() const;  // short label, e.g. "Patch - bass_specialist - verse bars 5-12"
    std::string text() const;   // full readable line with every field, no colour or symbol needed
};

struct ApprovalInbox {
    std::vector<InboxItem> items;
    // MG-1456 (CAP-0135): candidates left by an interruption (task Interrupted or Uncertain, no decision); never in
    // `items`, never approved by themselves; the person promotes one to a branch of its own to review it.
    std::vector<InboxItem> recovered;
    std::vector<std::string> notes;  // sessions that could not be read, with the reason
    std::string text() const;
};
// Reads every active, paused or interrupted session. Errors: ws.store.* (a damaged session is reported in notes).
Result<ApprovalInbox> buildApprovalInbox(ws::WorkspaceService& song, SessionService& sessions);

// MG-1454 (CAP-0133 part 4). Contract: specs/1454-mg-1454-candidate-chooser-musician-create-cap-0133-part-4/contracts/
// replacement-preview.md. The outcome of the person's request to carry a stale candidate onto the newest version.
enum class ReplacementKind { Offered, Refused };
struct ReplacementPreview {
    ReplacementKind kind = ReplacementKind::Refused;
    std::string original;     // record hash of the stale candidate
    std::string replacement;  // Offered: record hash of the new candidate on the newest version
    ws::RevisionId checkedRevision;
    std::uint64_t checkedSequence = 0;
    std::vector<ConflictReason> reasons;  // Refused
    bool recorded = false;                // a durable outcome record exists (new or found)
    std::string reasonText() const;       // "write Bass@1; recheck ingest.lock /add/0"
    std::string text() const;             // one readable line
};

// MG-1456: the person's promotion of a recovered candidate: a new draft branch whose head is the candidate's version.
inline constexpr const char* kRecoveredBranchStem = "recovered/";
struct RecoveredPromotion {
    std::string branch;  // "recovered/<task key>" (or -2, -3, ...)
    ws::BranchId branchId;
    ws::RevisionId revision;  // the candidate's version
    std::string candidate;    // record hash
    std::string text() const;
};

// MG-466 follow-up: how a stored result entered the inbox through MG-458 RunPolicyService::stage.
struct InboxStaging {
    StagingResult staging;
    std::uint32_t policyVersion = 0;  // the run-policy version the task keeps (0 = derived from the session mode)
    std::string mode;                 // that version's mode: guided | collaborative | autonomous
    bool waiting = false;             // the candidate now waits in the inbox for the person
    std::string text() const;         // e.g. "held for review under run policy version 0 (guided): waits in the inbox"
};

class ApprovalInboxActions {
public:
    using Clock = std::function<ws::UtcTime()>;
    ApprovalInboxActions(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids = ws::processIdGenerator(), Clock clock = {});
    // The person's decision on one item (approve or reject; revise only for plans and patches). The item is re-read
    // from durable records first: an item that is no longer waiting is refused (orch.inbox.gone). Errors: the mode
    // decision errors (orch.<mode>.not_permitted for agents and the system, ws.service.stale for a moved base, ...).
    Result<ModeDecision> decide(const InboxItem& item, DecisionChoice choice, const TaskActor& actor, std::string rationale);
    // MG-466 follow-up: the inbox intake of a stored candidate of a running task. Staging goes through MG-458
    // RunPolicyService::stage, so the policy version the task keeps decides (the future-only rule): held results wait
    // in the inbox (the task moves to waiting approval); staged results are committed on the session's draft and do not
    // wait. Not a person's decision: no decision record is written. Errors: RunPolicyService::stage errors (cand.*,
    // orch.session.*, orch.policy.record, ws.store.*).
    Result<InboxStaging> stageResult(const ws::SessionId& session, std::string_view candidateRecordHash);
    // MG-1454: the person's request to replay a waiting, stale candidate on the head of its session's branch (MG-365
    // rebaseCandidate, reads limited to the candidate's own cells, the task's region and the candidate's tracks as the
    // scope). Offered: a replacement candidate of the same task now waits; refused: the reasons (overlap with what changed,
    // missing notes, locks, failed checks). Both outcomes are recorded once per candidate and version; the original
    // keeps its record and stays stale. Errors: orch.inbox.not_permitted (not the person), orch.inbox.not_stale (not a
    // candidate, or its base is the newest version), orch.inbox.gone, cand.*, ws.*.
    Result<ReplacementPreview> previewReplacement(const InboxItem& item, const TaskActor& actor);
    // MG-2010 (CAP-0435): the system's re-preview of waiting work after the head returned to a candidate's base content
    // (undo, redo or restore). Rebuilds the inbox; for every waiting, undecided, stale candidate with an equivalent
    // head and no replacement yet, re-checks it on the head as previewReplacement does and stores the result as a new
    // candidate of the same task (the original keeps its record and gets replacedBy). Decides nothing, approves
    // nothing, calls no provider, never resends a request; only the person approves. A second run for the same
    // candidate and head stores nothing new. Errors: as previewReplacement (cand.*, ws.*).
    Result<std::vector<ReplacementPreview>> repreviewEquivalent();
    // MG-1456: the person's explicit promotion of a recovered candidate (item from ApprovalInbox::recovered) to a new
    // draft branch "recovered/<task key>" whose head is the candidate's version. The session, its branch, the task and
    // the candidate (still undecided) are unchanged. Errors: orch.inbox.not_permitted (not the person),
    // orch.inbox.not_recovered, orch.inbox.gone (no longer recovered), cand.*, ws.*.
    Result<RecoveredPromotion> promoteRecovered(const InboxItem& item, const TaskActor& actor);

private:
    // The re-check of one waiting, stale patch item on the head of its session's branch (MG-1454, MG-2010).
    Result<ReplacementPreview> replay(const InboxItem& waiting);
    ws::UtcTime now() const;
    ws::WorkspaceService* song_;
    SessionService* sessions_;
    ws::IdGenerator* ids_;
    Clock clock_;
};

struct ComparedSide {
    std::string candidate;  // record hash ("" = the base version)
    std::string role, providerProfile, model;
    bool mock = false;
    std::size_t added = 0, removed = 0, modified = 0;
    std::vector<std::string> footprint;
};
struct MetricDelta {
    std::string id;
    std::optional<double> base, a, b;  // nullopt = unknown (never shown as zero)
};
struct CandidateComparison {
    ComparedSide a, b;
    std::size_t onlyA = 0, onlyB = 0, common = 0;  // patch operations (by exact content)
    std::vector<std::string> differences;  // readable, e.g. "only A: add Bass E2 at bar 5 beat 3"
    std::vector<MetricDelta> metrics;      // symbolic measures, not quality
    std::string text() const;
};
// `b` empty = compare `a` with its base version. Reads only. Errors: cand.*, ws.blob.*, orch.inbox.compare (the two
// candidates have different base versions).
Result<CandidateComparison> compareCandidates(ws::WorkspaceService& song, std::string_view a, std::string_view b);

}  // namespace mg::orch
