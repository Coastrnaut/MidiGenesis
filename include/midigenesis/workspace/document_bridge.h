#pragma once
// Document bridge (MG-327). Contract: specs/327-mg-327-document-bridge/contracts/document-bridge.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Ownership of musical state": the studio document is a reader of the head version
// and each edit gesture is one commit request). The bridge binds one branch of a WorkspaceService and turns studio
// actions into ChangeRequests on the single compare-and-commit path. It performs no stale, lock or permission check of
// its own: every check is the service's, so manual edits, lock changes, undo/redo and approvals of assistant or
// workbench results share exactly one base-revision check and one lock check. The observed head is an immutable value
// replaced only after a successful commit or refresh; on any refusal it stays unchanged. All commits are made by the
// person (Actor::user()); the bridge never stores paths or credentials. Not thread-safe: use it on the thread that owns
// the store (MG-323). Part of mg_core: no Qt, no network.
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

// MG-342 amendment (owner decision 2026-12-01): one completed gesture of the person, held until it is stored. The song
// is shared and immutable so that a view's reference to it stays valid while later gestures are added.
struct GestureStep {
    std::shared_ptr<const Composition> score;
    std::string label;
};

class DocumentBridge {
public:
    // Reads the head of `branch` (name or id). Errors: snapshot errors (ws.service.branch, ws.blob.*, ws.envelope.*).
    static Result<DocumentBridge> attach(WorkspaceService& service, std::string branch = "main");
    // MG-4049: for a read-only service only (else ws.bridge.read_only_only). Like attach; when the head's content does not
    // read (ws.blob.*, ws.envelope.*), the newest version among the branch's 1000 newest that reads intact is shown instead
    // and its id goes to `shownRevision` (left empty when the head itself is shown). Nothing is written.
    static Result<DocumentBridge> attachNewestIntact(WorkspaceService& service, std::string branch, std::string* shownRevision);

    const Snapshot& head() const { return head_; }
    const Composition& score() const { return head_.envelope.score; }
    std::string token() const { return head_.token.str(); }
    const std::string& branch() const { return branch_; }
    const BranchId& branchId() const { return head_.branch.id; }  // MG-382
    bool readOnly() const { return service_->readOnly(); }
    WorkspaceService& service() { return *service_; }  // MG-329..MG-331 bridges reuse the same service

    // MG-3938: Allowed on the bridge of the studio's song: edit, editSequence, undo, redo and restoreTo may mute, solo or
    // group a locked track. Approvals, compiled plans and merges stay strict on every bridge.
    void setListeningAids(ListeningAids aids) { listeningAids_ = aids; }
    ListeningAids listeningAids() const { return listeningAids_; }

    // A completed gesture of the person, computed from score(). Kind lock_change when the lock summary differs from
    // the head, otherwise manual_edit; an attached plan becomes detached ("manual edit: <label>"), never recompiled.
    // Errors: ws.bridge.noop (nothing changed), ws.service.{stale,locked,read_only,text,not_permitted}, ws.envelope.*,
    // ws.store.*.
    Result<CommitResult> edit(Composition edited, std::string label);
    // MG-342 amendment (owner decision 2026-12-01, "Separate undo steps"): the person's ordered gestures, step 0
    // computed from score() and each later step from the one before it, stored as one version (and one undo step) per
    // gesture in ONE store transaction (WorkspaceService::commitSequence). Kind and plan rules per step as edit(). A
    // step equal to the one before it stores no version. All or nothing: any refusal stores none. Returns the versions
    // written, oldest first. Errors: those of edit(); ws.bridge.noop when no step changes anything.
    Result<std::vector<CommitResult>> editSequence(const std::vector<GestureStep>& steps);
    // The person approves a result (assistant proposal, workbench candidate) that was prepared against `baseToken`.
    // The token is passed to the service unchanged - never replaced by the current head token - so a moved head is
    // refused as stale. Errors: ws.bridge.token (empty or malformed), ws.bridge.noop, ws.service.*, ws.envelope.*.
    // MG-382: `origin` names the branch the result was prepared for; another branch is refused (ws.bridge.branch) before
    // anything is written, even when both heads are the same version. Empty = branch unknown (stale rule only).
    // MG-4147: `draftSource` names the stored draft version the approved music came from (MG-2887).
    Result<CommitResult> approve(Composition proposed, std::string_view baseToken, std::string label,
                                 const std::optional<BranchId>& origin = std::nullopt,
                                 const std::optional<ProviderRef>& provider = std::nullopt,
                                 const std::optional<RevisionId>& draftSource = std::nullopt);
    // Any prepared envelope (MGL compile, workbench) with an explicit kind and base token, as the person.
    // MG-378: `provider` (agent_patch and approval only) is recorded with the version.
    // MG-561: `alsoInTransaction` (optional) is stored in the same transaction as the version (ChangeRequest).
    // MG-4147: `draftSource` (approval only) names the stored draft version the approval accepts (MG-2887).
    Result<CommitResult> commitEnvelope(RevisionEnvelope proposed, ChangeKind kind, std::string_view baseToken, std::string label,
                                        const std::optional<BranchId>& origin = std::nullopt,
                                        const std::optional<ProviderRef>& provider = std::nullopt,
                                        const TransactionHook& alsoInTransaction = {},
                                        const std::optional<RevisionId>& draftSource = std::nullopt);
    // MG-1236: an MGL compile (kind mgl_compile) prepared against `baseToken`, as the person, recording `planOrigin` (the
    // model label and audit id of the exchange that wrote the plan) with the version when set.
    // MG-3053: `recall` (optional) records the exact compiled input and its source identity with the version.
    // MG-4378: `personAccepts` as ChangeRequest::personAccepts; every commit of this bridge names the person, so only this
    // tells the person's own Apply from a command.
    Result<CommitResult> commitCompiled(RevisionEnvelope proposed, std::string_view baseToken, std::string label,
                                        const std::optional<PlanOrigin>& planOrigin,
                                        const std::optional<CompileRecall>& recall = std::nullopt, bool personAccepts = false);

    // MG-384: the person's merge commit of a prepared envelope (kind merge; `parents` are the additional parents, the
    // merged-in versions), prepared against `baseToken`, with a merge decision. `origin` is the branch the merge was
    // staged for (MG-382 guard). Errors: ws.bridge.branch, ws.bridge.token, ws.bridge.noop, ws.service.*.
    // MG-745: `scope` is the revision record scope (default "merge"; bounded to kMaxScopeBytes).
    Result<CommitResult> merge(RevisionEnvelope merged, std::string_view baseToken, std::vector<RevisionId> parents, std::string label,
                               const std::optional<BranchId>& origin = std::nullopt, std::string scope = "merge",
                               const std::optional<std::string>& promoteRationale = std::nullopt,  // MG-4704: promote decision
                               const TransactionHook& alsoInTransaction = {});
    // MG-388: the person's acceptance of a staged candidate promotion: like merge (kind merge, the candidate version as
    // the additional parent) but recorded with a `promote` decision whose rationale names the candidate's content hash.
    // MG-2547: `provider` is the candidate version's provider label; the promoted version keeps it (model credit).
    Result<CommitResult> promote(RevisionEnvelope merged, std::string_view baseToken, const RevisionId& candidate,
                                 const std::string& candidateHash, std::string label, const std::optional<BranchId>& origin = std::nullopt,
                                 const std::optional<ProviderRef>& provider = std::nullopt);

    // MG-508: the person's acceptance of PART of a candidate (a previewed selection): kind approval, ONE parent (the candidate
    // is not a merge parent, so its other changes stay mergeable), an approve decision whose rationale names the candidate
    // version, its content hash and `selection` (bars, tracks, preview hash), the candidate's provider label; prepared
    // against `baseToken`; `origin` is the branch the preview was made for (MG-382); MG-4147: the approval names the
    // candidate as its draft (MG-2887), so it reads "edited" when the part differs from the whole. Errors: ws.bridge.branch,
    // ws.bridge.token, ws.bridge.noop, ws.service.*.
    // MG-4263: a merge limited to tracks or bars that leaves part of `incoming` behind: one parent (kind approval, as
    // acceptPartial), so `incoming` is not recorded as merged; scope "partial-merge <incoming> <what>" and a merge decision.
    // Errors: as merge. `what` is kept whole in the scope and in the decision when it has at most partialMergeRoom bytes; a
    // longer one is cut (MG-1621: the merge writes its list of approved findings to fit).
    static std::size_t partialMergeRoom(const RevisionId& incoming, const std::string& label);
    // MG-4704: `promoteRationale` set: a promote decision with it, and the rejected-candidate check on `incoming`.
    Result<CommitResult> partialMerge(RevisionEnvelope merged, std::string_view baseToken, const RevisionId& incoming, const std::string& what,
                                      std::string label, const std::optional<BranchId>& origin = std::nullopt,
                                      const std::optional<std::string>& promoteRationale = std::nullopt,
                                      const TransactionHook& alsoInTransaction = {});
    Result<CommitResult> acceptPartial(RevisionEnvelope proposed, std::string_view baseToken, const RevisionId& candidate,
                                       const std::string& candidateHash, const std::string& selection, std::string label,
                                       const std::optional<BranchId>& origin = std::nullopt,
                                       const std::optional<ProviderRef>& provider = std::nullopt);
    // MG-3359: one part of a combined acceptance (a candidate version, its content hash, the selection text).
    struct PartRecord {
        RevisionId candidate;
        std::string candidateHash;
        std::string selection;
    };
    // MG-3359: the person's acceptance of parts of several candidates together (orch::acceptCombined): like acceptPartial,
    // kind approval with ONE parent (no candidate is a merge parent), prepared against `baseToken` on the `origin` branch,
    // with ONE approve decision whose rationale names every part ("combined partial: <candidate> <hash> (<selection>); ...:
    // <label>"). A rationale over 2000 bytes is refused with cand.combined.too_long before anything is written (never
    // shortened). `provider`: the label all parts share, if any. Errors: cand.combined.too_long, ws.bridge.branch,
    // ws.bridge.token, ws.bridge.noop, ws.service.*.
    Result<CommitResult> acceptCombined(RevisionEnvelope proposed, std::string_view baseToken, const std::vector<PartRecord>& parts,
                                        std::string label, const std::optional<BranchId>& origin = std::nullopt,
                                        const std::optional<ProviderRef>& provider = std::nullopt);

    // MG-386: appends a version equal to `target` (a verified snapshot of any retained version) as the person, kind
    // restore with the target recorded and a restore decision, prepared against this bridge's observed head.
    Result<CommitResult> restoreTo(const Snapshot& target, std::string label);

    // MG-379: the undo/redo state is the branch's durable state (WorkspaceService::undoState), read on attach, after
    // every commit of this bridge and on refresh, so it is identical after a restart and shared by every front end.
    bool canUndo() const { return undoState_.canUndo(); }
    bool canRedo() const { return undoState_.canRedo(); }
    const UndoState& undoState() const { return undoState_; }
    // Appends a version whose content equals the branch's current undo (redo) target. Errors: ws.bridge.empty,
    // ws.service.* (stale, undo, read_only, locked, ...).
    Result<CommitResult> undo();
    Result<CommitResult> redo();
    // Re-reads the branch head and its undo/redo state; true when the token changed (another writer committed). The
    // other writer's change becomes the next undo step (undo never jumps over it).
    Result<bool> refresh();
    // MG-547 (drag-release fix): installs a head that another bridge of the same branch committed on the workspace writer
    // thread (EditAutosave asynchronous store), together with its undo state, without re-reading it. Errors:
    // ws.bridge.branch (another branch), ws.bridge.adopt (not newer than the observed head); the head is unchanged then.
    Status adoptHead(Snapshot head, UndoState undo);

    // Code and message of the last refusal; cleared by the next success.
    const std::optional<Error>& lastError() const { return lastError_; }

private:
    DocumentBridge(WorkspaceService& service, std::string branch, Snapshot head, UndoState undo)
        : service_(&service), branch_(std::move(branch)), head_(std::move(head)), undoState_(std::move(undo)) {}
    Result<CommitResult> submit(RevisionEnvelope proposed, ChangeKind kind, std::string baseToken, std::string label,
                                const std::optional<ProviderRef>& provider = std::nullopt, const TransactionHook& alsoInTransaction = {},
                                const std::optional<RevisionId>& draftSource = std::nullopt);
    Result<CommitResult> submitRequest(ChangeRequest req);  // as the person on this branch; maps noop to ws.bridge.noop
    Result<CommitResult> finish(Result<CommitResult> r);
    Status reload();  // re-reads the head and undo state after a commit of this bridge
    template <class T>
    Result<T> refuse(Error e) {
        lastError_ = e;
        return Result<T>(std::move(e));
    }

    WorkspaceService* service_;
    std::string branch_;
    Snapshot head_;
    UndoState undoState_;
    ListeningAids listeningAids_ = ListeningAids::Strict;
    std::optional<Error> lastError_;
};

// Kind a studio gesture commits as: lock_change when the lock summaries differ, manual_edit otherwise.
ChangeKind gestureKind(const RevisionEnvelope& base, const Composition& edited);
// The envelope of `base` with `score` replacing the music: locks recomputed, constraints kept. MG-328 plan rules: an
// attached plan is detached with `reason` (and the score's "mgl.plan" mirror removed) only when the music changed, so a
// lock-only change keeps it attached; a detached plan never keeps a mirror; a plan mirror carried by imported material
// in state none becomes a detached reference on the first music change. Never compiles. No lock check (the service
// does). Errors: ws.envelope.*.
Result<RevisionEnvelope> envelopeWithScore(const RevisionEnvelope& base, Composition score, std::string reason);

}  // namespace mg::ws
