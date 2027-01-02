#pragma once
// Workspace service (MG-322). Contract: specs/322-mg-322-workspace-service-api/contracts/service-api.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Commit path"). The single authority over a song's versions: create/open, read
// snapshots, stage (validate without storing), commit, restore, branches, history and checkpoints. Every mutation -
// manual edit, lock change, MGL compile, undo/redo/restore, agent patch, merge, approval - goes through one
// compare-and-commit path: the request names the revision token it was prepared against, and inside the single write
// transaction the branch head is re-read and a different token is refused as stale (nothing stored). Locks are
// checked with orch::lockViolations before every mutation; only a person may change locks; an agent may never commit
// to the main branch or approve. The caller (Actor) is bound by the host, never read from a request payload. The
// service is not internally synchronized beyond the store (MG-324 adds the writer queue). Part of mg_core: no Qt,
// no network, no filesystem.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/compile_recall.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/lock_rule.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/scope_check.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {

inline constexpr std::size_t kMaxReasonBytes = 2000;
inline constexpr std::size_t kMaxScopeBytes = 2000;
inline constexpr std::size_t kMaxBranchNameBytes = 128;
inline constexpr std::size_t kMaxHistoryLimit = 1000;
inline constexpr std::size_t kMaxMergeParents = 7;  // plus the first parent = 8 (MG-319 ordinal 0..7)

enum class ActorKind { User, Agent, System };
// RP-179 C07-R3: author recorded for a version in which a person acting through a non-interactive command line cleared
// a lock with the explicit override flag (--allow-lock-override). Read back as a person (RevisionMetadata::authorType User).
// MG-1226 (owner PG-02 "Record the real actor"): the override author names who really drove the command line.
inline constexpr const char* kLockOverrideAuthor = "user:lock-override";               // a person at a terminal
inline constexpr const char* kLockOverrideScriptAuthor = "script:lock-override";       // no terminal, no agent marker
inline constexpr const char* kLockOverrideAgentSessionAuthor = "agent-session:lock-override";  // an agent's shell

// MG-1392: author of a version read from a file that was changed in another program (midi_reimport.h). Read back as a
// person (RevisionMetadata::authorType User).
inline constexpr const char* kImportAuthor = "import";

// MG-1226: who drives a command-line caller (cli_driver.h classifies it; never read from a request payload).
enum class CliDriver { Person, Script, AgentSession };
std::string_view cliDriverName(CliDriver d);  // person | script | agent_session
// The override author written for a version that cleared a lock with --allow-lock-override.
const char* lockOverrideAuthor(CliDriver d);
// True for each of the three override authors (old records hold kLockOverrideAuthor).
bool isLockOverrideAuthor(std::string_view author);

struct Actor {
    ActorKind kind = ActorKind::User;
    std::string role;  // agents only: [a-z0-9_-]{1,24}
    // RP-179 C07-R3: a person acting through a non-interactive command line (midigenesis_ws, the studio command family).
    // Such a caller may not clear a lock (track, chord, note, section or region) unless lockOverride is set (the command
    // was given --allow-lock-override); without it the change is refused with ws.service.lock_override_required and
    // nothing is stored. A version that clears a lock with the override is recorded with lockOverrideAuthor(driver).
    bool nonInteractive = false;
    bool lockOverride = false;
    // MG-1226: the real driver of a command-line caller; the library default is Script (never the person).
    CliDriver driver = CliDriver::Script;
    // MG-1392: the person brings in a file that was changed in another program. Every rule for a person applies; only
    // the recorded author differs ("import"), so the history tells an imported version from an edit made here.
    bool fileImport = false;
    std::string label() const;  // "user" | "import" | "agent:<role>" | "system"
    static Actor user() { return {ActorKind::User, {}}; }
    static Actor agent(std::string role) { return {ActorKind::Agent, std::move(role)}; }
    static Actor system() { return {ActorKind::System, {}}; }
    static Actor cli(bool allowLockOverride = false, CliDriver driver = CliDriver::Script) {
        return {ActorKind::User, {}, true, allowLockOverride, driver};
    }
};

enum class ChangeKind { ManualEdit, LockChange, MglCompile, Undo, Redo, Restore, AgentPatch, Merge, Approval, Constraints };
// manual_edit | lock_change | mgl_compile | undo | redo | restore | agent_patch | merge | approval | constraints
std::string_view changeKindName(ChangeKind k);
std::optional<ChangeKind> changeKindFromName(std::string_view name);

// MG-378: the software agent (provider profile and model) an agent role acted through. Labels only: never credentials,
// prompts or transcripts. profile: 1..64 of [A-Za-z0-9._:-]; model: 1..128 printable ASCII without space, '@' or
// backslash; neither may start with "sk-" (any case). Errors: ws.service.provider.
inline constexpr std::size_t kMaxProviderProfileBytes = 64;
inline constexpr std::size_t kMaxProviderModelBytes = 128;
struct ProviderRef {
    std::string profile;  // opaque MG-483 profile id
    std::string model;    // display label
    bool operator==(const ProviderRef&) const = default;
};
Status validateProviderRef(const ProviderRef& p);

// MG-1236: the model label and provider audit id (MG-490 row seq) of the exchange that wrote a compiled MGL plan.
// Recorded only with kind mgl_compile; the model label follows the ProviderRef model rules; auditId >= 1. Labels and
// ids only: never prompts, answers, request ids or credentials. Errors: ws.service.plan_origin.
struct PlanOrigin {
    std::string model;
    std::int64_t auditId = 0;
    bool operator==(const PlanOrigin&) const = default;
};
Status validatePlanOrigin(const PlanOrigin& o);

// MG-338: a decision recorded in the same transaction as the version it produced. Only `approve` may name a proposal
// (which must be pending and becomes approved); `reject` is not a commit decision (it creates no version).
struct DecisionInput {
    DecisionKind kind = DecisionKind::Approve;
    std::optional<ProposalId> proposal;
    std::string rationale;  // <= 2000 bytes
};

// MG-561: further writes that must be stored together with the version (e.g. the session's task move and decision
// record of the person's approval). Called inside the commit's write transaction after every check and every version
// write succeeded, immediately before the commit, with the new revision id. Its error aborts the whole change: nothing
// is stored.
using TransactionHook = std::function<Status(StoreTransaction& tx, const RevisionId& revision)>;

struct ChangeRequest {
    std::string branch;      // branch name or "brn_" id
    std::string baseToken;   // RevisionToken::str() of the version the change was prepared against
    RevisionEnvelope proposed;
    ChangeKind kind = ChangeKind::ManualEdit;
    std::string reason;      // <= 2000 bytes
    std::string scope;       // <= 2000 bytes
    std::vector<RevisionId> mergeParents;  // Merge only: additional parents, distinct, existing, <= 7
    std::optional<DecisionInput> decision;  // MG-338
    std::optional<ProviderRef> provider;      // MG-378: agent_patch and approval only (ws.service.provider); MG-2547: also a merge with a promote decision
    std::optional<RevisionId> restoreTarget;  // MG-378: restore kinds only; content must equal it (ws.service.restore)
    // MG-4704: a partial (one-parent) promotion of a draft: the draft head, checked for a rejected candidate (MG-2011) in the
    // same save. Only with a promote decision (else ws.service.merge).
    std::optional<RevisionId> promotedFrom;
    TransactionHook alsoInTransaction;        // MG-561: optional same-transaction writes (empty: unchanged behaviour)
    // MG-655 (R6-029): the notes the change says it touches (scope_check.h). Set: refused with ws.service.scope when
    // malformed and ws.service.out_of_scope when a note outside it changes. Absent: whole song (unchanged behaviour).
    // Never stored; `scope` stays the recorded text.
    std::optional<DeclaredScope> declaredScope;
    // MG-1236: kind mgl_compile only: which model's plan was compiled (ws.service.plan_origin otherwise).
    std::optional<PlanOrigin> planOrigin;
    // MG-2887: kind approval only: the draft version the approved content came from (ws.service.draft_source
    // otherwise, or when that version does not exist). Recorded with its content hash; absent: unchanged behaviour.
    std::optional<RevisionId> draftSource;
    // MG-3938: Allowed says that this is the person's own step in the studio, which may mute, solo or group a locked track.
    // It counts only for the person in an interactive program and for the kinds manual_edit, lock_change, undo, redo and
    // restore; everywhere else the lock check stays strict. Never stored.
    ListeningAids listeningAids = ListeningAids::Strict;
    // MG-3053: kind mgl_compile only: the exact compiled input and its source identity, recorded with the event digest
    // of the proposed score (ws.service.recall otherwise or when invalid). Absent: unchanged behaviour.
    std::optional<CompileRecall> recall;
    // MG-4447: kind agent_patch only: the run of the brief part whose writer stores this change (ws.service.own_run
    // otherwise). It counts only on that run's own draft line (createRunBranch) while the line holds only the copy it was
    // made from; then the owner's rule on AI-written notes gives way for this change. Never stored.
    std::optional<std::string> ownRun;
    // MG-4378: the person pressed Apply on this plan in the studio: their acceptance of the change to notes that an AI wrote.
    // It counts only for kind mgl_compile and a person in an interactive program. A command leaves it false. Never stored.
    bool personAccepts = false;
};

// MG-4378: the AI step of the person that an answer belongs to: a composer session, a contextual action or a job of Vary.
// Only the studio's windows give one; a command, the MCP server, a script or an agent never does. Never stored as such:
// the id becomes the mark of the proposal's own draft line (MG-4447).
struct PersonsStep {
    Actor person;    // the person in an interactive program
    std::string id;  // 1..64 bytes without control characters
};

struct StagedChange {
    BranchRecord branch;
    RevisionId baseRevision;
    RevisionToken baseToken;
    std::string projectedHash;  // envelope content hash of the proposed version
    bool noop = false;          // proposed content equals the head content
    ChangeKind kind = ChangeKind::ManualEdit;
};

struct CommitResult {
    RevisionId revision;
    std::uint64_t sequence = 0;
    RevisionToken token;
    EventId event;
    std::optional<DecisionId> decision;  // MG-338: set when the request carried a decision
    std::optional<BranchId> branch = {};  // MG-1835: where the version was stored, and its time
    UtcTime storedAt = {};
};

struct Snapshot {
    WorkspaceId workspace;
    BranchRecord branch;
    RevisionRecord revision;
    RevisionToken token;
    RevisionEnvelope envelope;
};

struct RevisionSummary {
    RevisionRecord record;
    RevisionToken token;
};

// MG-378: attribution of one version, recorded in the same transaction as the version (the revision.committed event) and
// cross-checked against the version record when read. Never contains transcripts, prompts or credentials.
// MG-2887: the draft version an approval came from, with that version's content hash at approval.
struct DraftSource {
    RevisionId revision;
    std::string hash;
};

struct RevisionMetadata {
    RevisionId revision;
    std::uint64_t sequence = 0;
    BranchId branch;
    ActorKind authorType = ActorKind::User;
    std::string role;    // agents only
    std::string author;  // Actor label as stored with the version
    std::string operation;  // "create" or changeKindName
    std::optional<RevisionId> baseRevision;
    std::optional<std::string> baseHash;
    std::string resultHash;
    std::vector<RevisionId> mergeParents;
    std::optional<RevisionId> target;  // restore, undo, redo
    std::string scope, rationale;
    std::optional<ProviderRef> provider;
    std::optional<PlanOrigin> planOrigin;  // MG-1236: compiled versions whose plan a provider wrote
    std::optional<DraftSource> draftSource;  // MG-2887: approvals that name their draft
    bool editedBeforeApproval = false;       // MG-2887, MG-4319: the approved music differs from the named draft's; locks don't count
    bool editedKnown = true;                 // MG-4319: false: they differ in something and one of the two can't be read
    std::optional<RecallRecord> recall;      // MG-3053: compiles that named their source
    Toolchain build;  // MG-2609: of the build that saved the version; "unknown" where not recorded
    UtcTime createdAt;
    bool recorded = false;  // false: derived from the version record (initial version, or saved before MG-378)
};

// MG-379 durable undo/redo state of a branch head: the version the next undo (redo) restores and the stack depths. The
// stacks are recorded with every version (persistent linked lists), so the state survives restarts exactly.
struct UndoState {
    std::optional<RevisionId> undoTarget, redoTarget;
    std::size_t undoDepth = 0, redoDepth = 0;
    bool canUndo() const { return undoTarget.has_value(); }
    bool canRedo() const { return redoTarget.has_value(); }
};

// MG-380 named versions: a person's bookmark on one immutable version. Recorded as append-only events (version.named,
// version.unnamed) keyed by the workspace id; the active set is their fold. A name never moves silently: reusing an
// active name (ignoring ASCII case and surrounding spaces) is refused; moving it is remove-then-name.
inline constexpr std::size_t kMaxVersionNameBytes = 128;
struct NamedVersion {
    std::string name;          // as given, trimmed
    RevisionId revision;
    std::string envelopeHash;  // content identity recorded when named
    std::string author;        // Actor label
    UtcTime createdAt;
    EventId event;
};
// Trims ASCII spaces; 1..128 bytes of valid UTF-8 without control characters. Errors: ws.version.name.
Result<std::string> normalizeVersionName(std::string_view name);
// MG-4114: the active version names of one reader snapshot, in naming order (the fold namedVersions() uses), for readers
// that cannot open a service on a damaged song.
Result<std::vector<NamedVersion>> versionNamesOf(StoreReader& rd, const WorkspaceId& workspace);

// MG-388 candidate promotion to a named alternative: the person keeps an assistant's saved candidate version (author
// agent:<role>) as a new alternative branch whose head and fork point are that very version, optionally naming it, with
// a `promote` decision (base = the candidate's first parent, result = the candidate) and a `candidate.promoted` record,
// all in one transaction. The candidate's content must equal `candidateHash` and verify; a given MG-363 record (blob of
// kind candidate) must name the same version and content. Nothing else changes.
inline constexpr const char* kCandidatePromotedEvent = "candidate.promoted";
inline constexpr const char* kPromotionSchema = "mg.promotion/1";
struct PromotionRequest {
    std::string candidate;        // "rev_..."
    std::string candidateHash;    // expected envelope content hash
    std::string alternativeName;  // new branch: 1..128 bytes, unique ignoring ASCII case
    std::string versionName;      // optional MG-380 name for the candidate version ("" = none)
    std::string rationale;        // <= 2000 bytes
    std::optional<std::string> recordHash;  // MG-363 candidate record
};
struct PromotionResult {
    BranchRecord branch;
    DecisionId decision;
    EventId event;
    std::optional<NamedVersion> name;
    RevisionId candidate;
    std::string candidateHash;
};

struct CleanupPlan;  // MG-389, storage_budget.h

// MG-4303: one step of a person on the private marks of the song: set one mark, remove marks, or settle marks that can't be
// read or lost their place (they become one mark on the whole song), or open a restored copy to AI. Exactly one of the four.
struct PrivateMarksChange {
    std::string branch;               // `add`: the branch whose newest version the mark's place belongs to
    std::optional<PrivateMark> add;   // number, author and time are set by the service
    std::vector<std::string> remove;  // numbers
    bool settle = false;
    bool openCopy = false;  // the person opens a restored copy that is closed to AI; marks of its own stay. No new version
};
struct PrivateMarksChanged {
    std::string mark;                     // the number of the new mark (add, settle)
    std::optional<CommitResult> version;  // the new version of `branch`, when it got one
    PrivateMarks present;                 // the marks that hold now
};
struct PresentPrivateMarks;  // private_present.h

struct CheckpointInfo {
    CheckpointRecord record;
    std::optional<std::string> draft;
};

class WorkspaceService {
public:
    using Clock = std::function<UtcTime()>;

    // Initializes an empty store: workspace record, "main" branch and an initial empty version (sequence 1).
    // Errors: ws.service.exists (store already holds a workspace), ws.service.read_only, ws.identity.title, ws.store.*.
    static Result<WorkspaceService> create(WorkspaceStore& store, std::string title, IdGenerator& ids = processIdGenerator(),
                                           Clock clock = {});
    // Errors: ws.service.no_workspace, ws.schema.newer (schema version above this build), ws.store.*.
    static Result<WorkspaceService> open(WorkspaceStore& store, IdGenerator& ids = processIdGenerator(), Clock clock = {});

    const WorkspaceRecord& info() const { return info_; }
    bool readOnly() const { return store_->readOnly(); }

    Result<std::vector<BranchRecord>> branches();
    // Head of a branch (name or id) with verified content. Errors: ws.service.branch, ws.blob.*, ws.envelope.*.
    Result<Snapshot> snapshot(std::string_view branch);
    // Verified content of any revision (id text).
    Result<Snapshot> snapshotAt(std::string_view revision);

    // Every validation a commit runs, on a read snapshot; stores nothing.
    Result<StagedChange> stage(const ChangeRequest& request, const Actor& caller);
    // Compare-and-commit. Errors: ws.service.read_only, ws.service.text, ws.service.branch, ws.service.stale,
    // ws.service.locked, ws.service.not_permitted, ws.service.noop, ws.service.merge, ws.service.decision,
    // ws.service.proposal, ws.service.lock_override_required, ws.service.lock_change_content, ws.envelope.*,
    // ws.store.*. RP-179 C07 #6: a lock_change may change lock metadata only; material that was locked before it
    // (including the material it unlocks) must otherwise be unchanged (ws.service.lock_change_content). MG-338: blobs, revision, parents, head move, decision, proposal
    // approval and event are written in ONE store transaction; any error leaves nothing visible.
    Result<CommitResult> commit(const ChangeRequest& request, const Actor& caller);
    // MG-342 amendment (owner decision 2026-12-01, "Separate undo steps"): the person's ordered changes of one branch,
    // each its own version (and durable undo step), all written in ONE store transaction. requests[0].baseToken is
    // checked like commit(); every later request is prepared against the version written just before it (its own
    // baseToken is ignored). A manual edit or lock change equal to the version before it stores no version. Every
    // check of commit() runs per request; any error leaves nothing visible. Returns the versions written, oldest first.
    // Errors: those of commit(); ws.service.sequence (no request, or requests naming different branches);
    // ws.service.noop when no request changes anything.
    Result<std::vector<CommitResult>> commitSequence(std::vector<ChangeRequest> requests, const Actor& caller);
    // Appends the content of `target` as a new version of `branch` (kind Restore, Undo or Redo). `aids`: ChangeRequest.
    Result<CommitResult> restore(std::string_view branch, std::string_view baseToken, std::string_view target, ChangeKind kind,
                                 std::string reason, const Actor& caller, ListeningAids aids = ListeningAids::Strict);

    // New branch whose head is `from` (revision id or branch name/id). Kind Draft or Alternative.
    // Errors: ws.service.name (empty, too long, control characters, duplicate), ws.service.revision, ws.service.branch.
    // MG-4303: when the song has private marks that `from` lacks, the branch gets one version of its own that adds them; `head` is that version then.
    Result<BranchRecord> createBranch(std::string name, BranchKind kind, std::string_view from, const Actor& caller);
    // MG-4109: createBranch and commit of `request` on that new branch (`request.branch` is set to it) in one transaction:
    // either the branch, its branch.created event and the version are stored, or nothing is. Errors: those of createBranch
    // and of commit. Contract: specs/4109-mg-4109-draft-and-first-version-together/contracts/draft-together.md.
    // MG-4378: with `step` the draft line is the person's, marked with the step's id as createRunBranch does, and `request`
    // (an agent_patch by `caller`) is stored on it as the step's proposal: the owner's rule on AI-written notes gives way for
    // this one version. Further errors: ws.service.not_permitted and ws.service.own_run (as createRunBranch),
    // ws.service.kind (not a draft). Contract: specs/4378-mg-4378-paid-new-song-has-a-place-to-be-stored/contracts/proposal-line.md.
    Result<CommitResult> commitOnNewBranch(std::string name, BranchKind kind, std::string_view from, ChangeRequest request,
                                           const Actor& caller, const std::optional<PersonsStep>& step = std::nullopt);
    // MG-4256: createBranch (as `creator`) and the ordered `requests` on that new branch (as `caller`) in one transaction, for a
    // change that is stored as several versions: everything is stored, or nothing. The first base token is checked against
    // `from`, later requests build on the version before them, as in commitSequence. Errors: those of both.
    Result<std::vector<CommitResult>> commitSequenceOnNewBranch(std::string name, BranchKind kind, std::string_view from,
                                                                std::vector<ChangeRequest> requests, const Actor& creator,
                                                                const Actor& caller);
    // MG-4447: a draft branch like createBranch, marked in its branch.created event as the own line of the person's run
    // `runId` (1..64 bytes without control characters). Errors: createBranch errors, ws.service.not_permitted (the caller is
    // not the person in an interactive program, or is a file import), ws.service.own_run (the run id).
    // Contract: specs/4447-mg-4447-write-in-an-ai-song/contracts/own-run-line.md.
    Result<BranchRecord> createRunBranch(std::string name, std::string_view from, std::string runId, const Actor& caller);
    // MG-381: an alternative (or draft) starting at a named version (MG-380). Like createBranch, it only adds a branch
    // record and an event: no head, version, name or stored content changes, and the source content is verified first.
    // Errors: createBranch errors, ws.version.unknown, ws.version.content.
    Result<BranchRecord> createBranchFromVersion(std::string name, BranchKind kind, std::string_view versionName, const Actor& caller);
    // Newest first along first parents; limit 1..1000 (ws.service.limit).
    Result<std::vector<RevisionSummary>> history(std::string_view branch, std::size_t limit);
    // MG-2255: the same walk starting at `from`, a version on the branch's first-parent line (else ws.service.revision),
    // so a caller can page a long history 1..1000 versions at a time (ws.service.limit).
    Result<std::vector<RevisionSummary>> historyFrom(std::string_view branch, std::string_view from, std::size_t limit);

    // Records the branch head with an optional unsaved draft (stored as a draft blob, never as the accepted plan).
    // MG-2181: `session` is the checkpoint's origin session (stored in CheckpointRecord::session; an id the workspace
    // does not hold is refused by the store, ws.store.constraint).
    Result<CheckpointRecord> checkpoint(std::string_view branch, CheckpointReason reason, std::optional<std::string> draft,
                                        const Actor& caller, std::optional<SessionId> session = std::nullopt);
    // MG-4387: a record of a run (pause, resume, "Save and close", a stored result). In the same transaction it takes over the
    // typed text of the branch's newest checkpoint that holds one, unread, so damaged text can't stop it. Without such a text
    // it has none. Errors: those of checkpoint.
    Result<CheckpointRecord> checkpointKeepingDraft(std::string_view branch, CheckpointReason reason, const Actor& caller,
                                                    std::optional<SessionId> session = std::nullopt);
    Result<std::optional<CheckpointInfo>> latestCheckpoint(std::string_view branch);
    // MG-4387: the branch's checkpoints that hold a draft, newest first, and the draft of one of them (a draft that can't
    // be read: ws.blob.*).
    Result<std::vector<CheckpointRecord>> draftCheckpoints(std::string_view branch, std::size_t limit);
    Result<std::string> draftOf(const CheckpointRecord& checkpoint);

    // MG-377 revision graph of one read snapshot (also on read-only workspaces). verifyGraph reports structural
    // findings and, with `content`, re-verifies every version's component hashes; it never writes or repairs.
    Result<RevisionGraph> graph();
    Result<GraphReport> verifyGraph(bool content = false);

    // MG-378 metadata of any retained version (one read snapshot). Errors: ws.service.revision (unknown or malformed id),
    // ws.service.metadata (recorded metadata disagrees with the version record, or several commit records), ws.store.*.
    Result<RevisionMetadata> revisionMetadata(std::string_view revision);

    // MG-379 undo/redo state of a branch head (one snapshot; at most three record lookups). A branch starts with empty
    // stacks at its fork point. Errors: ws.service.branch, ws.service.metadata (damaged undo record), ws.store.*.
    Result<UndoState> undoState(std::string_view branch);

    // MG-380 named versions (person only for changes). nameVersion errors: ws.service.read_only,
    // ws.service.not_permitted, ws.version.name, ws.version.exists, ws.service.revision, ws.store.*. removeVersionName
    // errors: ws.service.read_only, ws.service.not_permitted, ws.version.unknown, ws.store.*.
    Result<NamedVersion> nameVersion(std::string_view revision, std::string_view name, const Actor& caller);
    Status removeVersionName(std::string_view name, const Actor& caller);
    // Active names in naming order (one snapshot).
    Result<std::vector<NamedVersion>> namedVersions();
    // ASCII case-insensitive lookup. Errors: ws.version.unknown, ws.version.name.
    Result<NamedVersion> findVersionName(std::string_view name);
    // Verified content of a named version. Errors: ws.version.unknown, ws.version.content (the stored version's content
    // identity differs from the recorded one), ws.blob.*, ws.envelope.*.
    Result<Snapshot> snapshotNamed(std::string_view name);

    // MG-388: see PromotionRequest. Errors: ws.service.read_only, ws.service.not_permitted, ws.service.text,
    // ws.service.revision, ws.promote.candidate, ws.promote.hash, ws.promote.record, ws.service.name, ws.version.name,
    // ws.version.exists, ws.blob.*, ws.envelope.*, ws.store.*. Any error stores nothing.
    Result<PromotionResult> promoteCandidate(const PromotionRequest& request, const Actor& caller);

    // MG-389 explicit cleanup: removes exactly the plan previewCleanup (storage_budget.h) computes for `revisions` - their
    // draft branches, versions and the content only they use - when its code equals `code`, and appends one
    // history.cleanup record, all in one transaction. Returns the removed plan. Errors: ws.service.read_only,
    // ws.service.not_permitted, ws.cleanup.empty, ws.cleanup.ineligible, ws.cleanup.left_over, ws.cleanup.changed, ws.store.*.
    // MG-4263: `loseLeftOver` is the person's separate yes to losing changes that only these drafts hold; without it such a
    // draft is refused (ws.cleanup.left_over) and nothing is removed.
    Result<CleanupPlan> cleanupCandidates(const std::vector<RevisionId>& revisions, std::string_view code, const Actor& caller,
                                          bool loseLeftOver = false);
    // MG-404 view preferences: a person's view of a song (scope e.g. "branch:<id>", key e.g. "shell.view"). Never a
    // revision, event or decision; reading works read-only. Errors: ws.service.view_scope (1..64 bytes),
    // ws.service.view_key (1..128), ws.service.view_value (<= 4096 bytes), ws.service.read_only, ws.store.*.
    Result<std::optional<std::string>> viewPreference(std::string_view scope, std::string_view key);
    Status setViewPreference(std::string_view scope, std::string_view key, std::string_view value);

    // MG-4303: the marks that hold now, over all branches (private_present.h). Never fails: what can't be read is private.
    PresentPrivateMarks presentPrivateMarks();
    // MG-4338: the same answer at the time of each call, on any thread and also after this service is gone. For ai::SongContent.
    std::function<PrivateMarks()> privateMarksSource() const;
    // Sets, removes or settles marks on every branch whose newest version isn't a draft of a role or assistant, in one
    // transaction. Person only; a command removes, settles or opens only as CliDriver::Person (it asked at a terminal). Errors: private.not_a_person,
    // private.bad_mark, private.no_mark, private.unreadable, private.unsettled, private.draft and those of commit.
    Result<PrivateMarksChanged> changePrivateMarks(const PrivateMarksChange& change, const Actor& caller);
    // FR-012: this song was restored from a backup or an archive; it takes the marks that `original` holds now. False: `original` is
    // another song, or itself a restored copy (its marks are taken over, but it doesn't know what the original got later). Errors: private.unreadable (nothing is taken over), ws.store.* and those of commit.
    Result<bool> takePrivateMarksOf(WorkspaceStore& original, const Actor& caller);
    // After that: a restored copy counts as private as a whole until this step (private_present.h, kPrivateMarksOpenField). Ends only the
    // last restore; private.unreadable when an earlier one is still open.
    Status openRestoredCopy();

    WorkspaceStore& store() { return *store_; }

    // MG-1835: the newest version that this service object itself stored on `branch`; never another program's, whose versions
    // go through a service of its own. In memory only, for any thread. forgetStoredHere() starts over (a song was just opened).
    struct StoredHere {
        RevisionId revision;
        UtcTime at;
    };
    std::optional<StoredHere> lastStoredHere(const BranchId& branch) const;
    bool storedAnythingHere() const;
    void forgetStoredHere();
    // The notes behind the three calls above, to be shared: a service that works for this one on another thread and on a store
    // of its own (the studio's album loop) notes its versions here from then on, so they are versions of this window too.
    struct StoredHereNotes {
        std::mutex m;
        std::map<std::string, StoredHere> byBranch;
    };
    std::shared_ptr<StoredHereNotes> storedHereNotes() const { return storedHere_; }
    void noteStoredIn(std::shared_ptr<StoredHereNotes> notes) {
        if (notes) storedHere_ = std::move(notes);
    }

private:
    WorkspaceService(WorkspaceStore& store, IdGenerator& ids, Clock clock, WorkspaceRecord info)
        : store_(&store), ids_(&ids), clock_(std::move(clock)), info_(std::move(info)) {}
    struct Prepared;
    enum class StepKind {
        Change,
        PrivateMarks,  // the person's own step on the private marks (changePrivateMarks), the only one that may drop a mark
        // MG-1641: a version that another song already holds, stored again as it is. No rule about a new change is asked (locks,
        // notes written by an AI, private marks); its content is validated and its base checked as for every version.
        StoredCopy,
    };
    // `newBranch`: the first version of a new branch, which takes the present marks of the whole song along.
    Result<Prepared> prepare(StoreReader& reader, const ChangeRequest& request, const Actor& caller, StepKind step = StepKind::Change,
                             bool newBranch = false);
    static Result<RevisionEnvelope> envelopeAt(StoreReader& reader, const RevisionRecord& revision);
    // The writes of one commit inside an open write transaction (no store commit). ws.service.noop before any write.
    Result<CommitResult> writeCommit(StoreTransaction& w, const ChangeRequest& request, const Actor& caller, StepKind step = StepKind::Change,
                                     bool newBranch = false);
    // MG-4303 FR-012: a branch that was just made gets a version of its own with the present private marks, unless it has them all.
    Status writeMarksThatFollow(StoreTransaction& w, BranchRecord& branch, const Actor& caller);
    // MG-1641: one version of a damaged song, stored in the new one (StepKind::StoredCopy). Only salvage_restore.cpp calls it.
    Result<CommitResult> commitStoredCopy(const ChangeRequest& request, const Actor& caller);
    friend struct SalvageStep;
    Result<BranchRecord> branchAt(std::string name, BranchKind kind, std::string_view from, const std::optional<NamedVersion>& version,
                                  const Actor& caller, const std::string& runId = {});
    // MG-4256: the writes of a sequence on one branch inside an open write transaction (no store commit).
    Result<std::vector<CommitResult>> writeSequence(StoreTransaction& w, std::vector<ChangeRequest>& requests, const Actor& caller, bool newBranch = false);
    // MG-4109: the checks and writes of one new branch inside an open write transaction (no store commit).
    Result<BranchRecord> writeBranch(StoreTransaction& w, std::string name, BranchKind kind, std::string_view from,
                                     const std::optional<NamedVersion>& version, const Actor& caller, const std::string& runId = {});
    // One checkpoint: with `draft`, or with `keepDraft` with the text of the branch's newest checkpoint that holds one (MG-4387).
    Result<CheckpointRecord> writeCheckpoint(std::string_view branch, CheckpointReason reason, std::optional<std::string> draft, bool keepDraft,
                                             const Actor& caller, std::optional<SessionId> session);
    UtcTime now() const;
    void noteStored(const CommitResult& stored);  // after the store's commit succeeded

    WorkspaceStore* store_;
    IdGenerator* ids_;
    Clock clock_;
    WorkspaceRecord info_;
    std::shared_ptr<StoredHereNotes> storedHere_ = std::make_shared<StoredHereNotes>();
};

}  // namespace mg::ws
