#pragma once
// MCP workspace sessions (MG-185). Contract: specs/185-mg-185-workspace-sessions/contracts/workspace.md.
// Tools never see or accept file-system paths: the user configures allowed roots when launching the server; a session
// (opaque 128-bit id) lists MGL projects under those roots as opaque per-session project ids, opens them read-only into
// session memory (plan + compiled score + revision), and stores temporary candidates produced by MGL transactions
// (locks enforced by mgl::applyTransaction). Nothing is ever written to disk; candidates vanish with the session. Ids are
// minted per session, so one session can never reach or change another session's projects or candidates.
// Toolservice layer: no Qt, no sockets, no process launches.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::mcp {

class ToolRegistry;

struct WorkspaceLimits {
    std::size_t maxSessions = 8;
    std::size_t maxOpenProjects = 16;       // per session
    std::size_t maxCandidates = 32;         // per session
    std::size_t maxListedProjects = 500;    // per listing
    int maxDepth = 4;                       // directory levels below a root
    std::uintmax_t maxProjectBytes = 1024u * 1024u;
    std::size_t maxCompiledNotes = 200000;
};

struct WorkspaceConfig {
    std::vector<std::filesystem::path> roots;  // absolute, existing directories chosen by the user at launch
    WorkspaceLimits limits;
    // MG-3953: workspace.list_projects also offers the song of the bound song workspace (the song server midigenesis_ws_mcp).
    bool offersSong = false;
};

struct ProjectEntry {
    std::string id;           // "p_" + 32 lowercase hex, minted per session
    std::string rootId;       // "r1", "r2", ... (order of configured roots)
    std::string name;         // path relative to its root, '/' separated (never absolute)
    std::filesystem::path file;  // canonical absolute path (server side only, never returned by tools)
};

struct OpenProject {
    mgl::Project project;
    std::string revision;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4274: parts of the opened plan that another engine wrote, or that are silent
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-4889: what the pad and bass guard repaired in the opened plan
    std::string songToken;  // MG-3953: revision token of the workspace's song when it was opened; empty for every other project
    std::string fileHash;   // MG-4887: SHA-256 of the plan file as it was read; empty for a project without a file
};

struct Candidate {
    std::string id;           // "c_" + 32 lowercase hex
    std::string projectId;
    std::shared_ptr<const OpenProject> madeFrom;  // MG-4887: the state of the project it comes from; empty = the one that is open now
    std::string baseRevision;
    mgl::Project project;
    std::string revision;
    mgl::ScoreDiff diff;
    std::string parentCandidateId;  // MG-194: candidate the transaction was applied to; empty = the opened project
    std::string transactionJson;    // MG-194: compact MGL patch JSON that produced this candidate
    // MG-626: how the candidate was made: "transaction" (candidate.create, edit.apply, evolve.search), "mgl_compile"
    // (mgl.compile_candidate) or "evolve_refine" (evolve.refine_keep); replay = what re-creates it exactly (the
    // transaction JSON, or the compile seed, or the compact refinement request).
    std::string origin = "transaction";
    std::string replay;
    std::vector<gen::PadBassRepair> padBassRepairs;  // MG-1544: what the song's pad and bass guard repaired
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4274: the bars its transaction wrote with another engine, or left silent
    std::vector<mgl::DroppedNote> droppedNotes;  // MG-5352: new notes its transaction left out because a kept note has their pitch and time
    std::vector<mgl::Diagnostic> notes;  // MG-3551: what the transaction's receipt said although it went well
    // MG-3590: the MG-3578 record of this candidate (whole-song scope; base token = the base revision; tool = the origin;
    // no prompts, transcripts or credentials). Candidate tools return it; nothing here applies a candidate to a song.
    edit::CandidateRecord record;
};
// MG-3590: the MG-3578 record of a candidate made from `before` (revision `baseRevision`) with result `after`.
edit::CandidateRecord sessionCandidateRecord(const Composition& before, const Composition& after, const std::string& baseRevision,
                                             const std::string& tool, const std::string& parentRecordId);

// MG-5352: "<code>: <message>; <advice>" of a refused transaction's first error; for a lock also who can unlock it.
inline constexpr const char* kWhoUnlocks = "Only the person can unlock it: ask them, or change another part.";
std::string transactionRefusal(const std::vector<mgl::Diagnostic>& diagnostics);
// The same for a lock found when the result is compared: the message of checkLocksBeforeSaving, then who can unlock it.
std::string lockRefusal(const std::string& message);

// MG-194 undo receipt: the state a removed candidate was derived from.
struct UndoReceipt {
    std::string parentCandidateId;  // empty = the opened project
    std::string restoredRevision;   // equals the removed candidate's base revision
};

// MG-3757: a song being written over MCP. It lives in session memory only, in a real workspace (memory store) with the
// person's `main` branch untouched: every commit goes to the draft branch `writing` as kind agent_patch by the MCP host's
// agent actor. Contract: specs/3757-mg-3757-mcp-song-create-commit/contracts/session-song-tools.md.
inline constexpr const char* kSongBranch = "writing";
inline constexpr std::size_t kMaxSongTitleBytes = 200;
struct SongProposal {
    std::string id;         // "q_" + 32 lowercase hex
    std::string baseToken;  // song revision the proposal was made against
    ws::RevisionEnvelope envelope;
    std::string transactionJson;
    mgl::ScoreDiff diff;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4274
    std::vector<mgl::DroppedNote> droppedNotes;  // MG-5352
};
struct SessionSong {
    std::string id;  // "g_" + 32 lowercase hex
    std::string title;
    std::unique_ptr<ws::MemoryWorkspaceStore> store;
    std::unique_ptr<ws::WorkspaceService> service;
    std::map<std::string, SongProposal> proposals;  // by proposal id
};
struct SongState {
    std::string songId, title, revision, mgl;
    Composition score;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4274: of the call that made this revision; empty from openSong
    // MG-4887, set by openSong: whether `mgl` compiles to exactly this song; when not, notesText is an MGL text that
    // does (empty when the notes cannot be written as MGL).
    bool planMatches = true;
    std::string notesText;
};

// MG-4887: what a call must know about the plan files behind it. A refusal ends the call; a notice goes into its answer.
struct PlanFileNews {
    std::optional<Error> refusal;
    std::string notice;
};

inline constexpr const char* kSongRootId = "song";      // MG-3953: root id of the workspace's song in a listing
inline constexpr std::size_t kMaxDiscardedIds = 256;    // MG-3953: per session
struct Session {
    std::string id;           // "s_" + 32 lowercase hex
    std::map<std::string, ProjectEntry> projects;   // by project id
    std::map<std::string, OpenProject> open;        // by project id
    std::map<std::string, OpenProject> offered;     // MG-3953: the workspace's song, listed and not opened yet; by project id
    std::vector<std::string> discarded;             // MG-3953: discarded and undone candidate ids, oldest first, at most kMaxDiscardedIds
    std::map<std::string, Candidate> candidates;    // by candidate id
    std::map<std::string, SessionSong> songs;       // MG-3757: by song id; count with `open` against maxOpenProjects
    // MG-196: capabilities this session is restricted to (set by the embedding application); empty optional = no restriction.
    std::optional<std::set<std::string, std::less<>>> restriction;
};

class WorkspaceSessions {
public:
    // Validates roots: absolute, existing directories, not a network (UNC) path and not a whole drive; canonicalized and
    // de-duplicated. Error code mcp.workspace.bad_root.
    static Result<std::unique_ptr<WorkspaceSessions>> create(const WorkspaceConfig& config);

    const std::vector<std::filesystem::path>& roots() const { return roots_; }
    const WorkspaceLimits& limits() const { return limits_; }
    bool offersSong() const { return offersSong_; }

    Result<std::string> openSession();
    Status closeSession(const std::string& sessionId);
    Session* session(const std::string& sessionId);  // nullptr when unknown
    std::size_t sessionCount() const { return sessions_.size(); }
    std::vector<std::string> sessionIds() const;  // MG-4285: of every open session

    // Lists *.mgl files under the roots (no symlink or junction escapes) and assigns per-session ids.
    Result<std::vector<const ProjectEntry*>> listProjects(const std::string& sessionId);
    // MG-4339: true when a plan file that is open in the session came from a song with private parts, read from the file as it is now.
    bool holdsPrivateFile(const std::string& sessionId);
    // Reads (<= maxProjectBytes), parses and compiles a listed project into session memory. MG-4887: when the file of an open
    // project has another plan now, that plan replaces it and every candidate keeps the state it was made from; a file that
    // is no longer usable is an error and changes nothing; a file that has gone leaves the open state.
    Result<const OpenProject*> openProject(const std::string& sessionId, const std::string& projectId);
    // MG-4887: compares the plan file of every project (p_...) or candidate (c_...) named in a tool's arguments with what was opened.
    // `opens` = the call is workspace.open_project. Contract: specs/4887-mg-4887-mcp-plan-is-the-music/contracts/plan-file.md.
    PlanFileNews planFileNews(const Json& args, bool opens);
    // Applies an MGL transaction to a copy of an open project (or of a candidate) and stores the result as a new candidate.
    Result<const Candidate*> createCandidate(const std::string& sessionId, const std::string& projectId,
                                             const mgl::Transaction& tx, const std::string& fromCandidate = {});
    // MG-3026: the candidate that createCandidate or storeCandidate would keep for the same arguments, with their refusals, but
    // without an id and not stored. Room for it is not asked for: candidateRoom says whether it could be stored now.
    Result<Candidate> previewCandidate(const std::string& sessionId, const std::string& projectId, const mgl::Transaction& tx,
                                       const std::string& fromCandidate = {});
    Result<Candidate> previewCandidate(const std::string& sessionId, const std::string& projectId, mgl::Project result,
                                       const std::string& fromCandidate, std::string origin, std::string replay);
    Status candidateRoom(const std::string& sessionId);
    Status discardCandidate(const std::string& sessionId, const std::string& candidateId);
    // MG-194: removes the newest step of a candidate chain. Refusals (nothing removed): mcp.workspace.unknown_session,
    // mcp.workspace.unknown_candidate, mcp.edit.stale_revision (expectedRevision differs from the candidate's revision),
    // mcp.edit.has_descendants (another candidate was derived from it).
    // MG-196: restricts one session to `capabilities` (closed set; workspace.session and audit.read are always kept). Calls naming
    // the session get the server grants intersected with this set (narrowing only). Errors: mcp.workspace.unknown_session,
    // mcp.permission.unknown_capability.
    Status restrictSession(const std::string& sessionId, const std::vector<std::string>& capabilities);
    Result<UndoReceipt> undoCandidate(const std::string& sessionId, const std::string& candidateId, const std::string& expectedRevision);
    // MG-626: a session-only project (opaque id, root id "session", name "session/<title>", no file) opened with an
    // empty plan and score, so a candidate compiled from MGL text has a project. It counts against maxOpenProjects and
    // vanishes with the session; file listings never return it. Errors: mcp.workspace.unknown_session,
    // mcp.workspace.too_many_projects.
    Result<const ProjectEntry*> createSessionProject(const std::string& sessionId, const std::string& title);
    // MG-626: stores an already computed state of an opened project (or of one of its candidates, `fromCandidate`) as a
    // new candidate with the same limits, ids and diff as createCandidate. The caller is responsible for the lock audit.
    // Errors: mcp.workspace.unknown_session, mcp.workspace.not_open, mcp.workspace.too_many_candidates,
    // mcp.workspace.unknown_candidate.
    Result<const Candidate*> storeCandidate(const std::string& sessionId, const std::string& projectId, mgl::Project result,
                                            const std::string& fromCandidate, std::string origin, std::string replay);

    // MG-3953: the song of the bound workspace at revision `token` as a project of this session (root id kSongRootId, name
    // "song/<title>", printable ASCII only, at most 64 characters). The same token gives the same entry; an entry
    // that was never opened follows the song under its id, an opened one stays as it is. Offering does not count against maxOpenProjects; opening does.
    // Errors: mcp.workspace.unknown_session.
    Result<const ProjectEntry*> offerSong(const std::string& sessionId, const std::string& token, const std::string& title, mgl::Project project);
    // MG-3953: true when another open session holds this candidate.
    bool heldByOtherSession(const std::string& sessionId, const std::string& candidateId) const;

    // MG-3757: songs written by id. createSong compiles `mgl` (session limits) into a new song and commits it to `writing`;
    // openSong reads the head of `writing`; reviseSong applies a transaction (locks enforced) to that head against
    // `baseRevision` and keeps the result as a proposal (counted with candidates against maxCandidates); commitSong commits
    // a proposal against `baseRevision` (a restricted session may only propose: mcp.workspace.propose_only). Errors:
    // mcp.workspace.unknown_session, unknown_song, unknown_proposal, too_many_projects, too_many_candidates, invalid_plan,
    // bad_title, transaction_refused, propose_only; ws.service.stale, ws.service.noop and other service errors.
    Result<SongState> createSong(const std::string& sessionId, const std::string& title, const std::string& mgl, bool guardPadBass = true);
    Result<SongState> openSong(const std::string& sessionId, const std::string& songId);
    Result<const SongProposal*> reviseSong(const std::string& sessionId, const std::string& songId, const std::string& baseRevision,
                                           const mgl::Transaction& tx);
    Result<SongState> commitSong(const std::string& sessionId, const std::string& songId, const std::string& proposalId,
                                 const std::string& baseRevision);

    // True when `file` (canonicalized) lies inside one of the roots.
    bool insideRoots(const std::filesystem::path& file) const;

private:
    WorkspaceSessions() = default;
    std::string newId(const char* prefix);
    const Candidate* keepCandidate(Session& s, Candidate c);  // gives it an id and stores it
    std::vector<std::filesystem::path> roots_;
    WorkspaceLimits limits_;
    bool offersSong_ = false;
    std::map<std::string, Session> sessions_;
};

void registerWorkspaceTools(ToolRegistry& r);  // workspace.* and candidate.* tools (MG-185)
void registerAuthoringTools(ToolRegistry& r);  // MG-626: mgl.compile_candidate
// MG-626: the documented MGL patch operations (names and fields), shared by the transaction/patch input descriptions.
const char* transactionOpsDoc();

}  // namespace mg::mcp
