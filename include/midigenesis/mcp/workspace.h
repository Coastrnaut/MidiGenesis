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

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/transaction.h"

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
};

struct Candidate {
    std::string id;           // "c_" + 32 lowercase hex
    std::string projectId;
    std::string baseRevision;
    mgl::Project project;
    std::string revision;
    mgl::ScoreDiff diff;
    std::string parentCandidateId;  // MG-194: candidate the transaction was applied to; empty = the opened project
    std::string transactionJson;    // MG-194: compact MGL patch JSON that produced this candidate
};

// MG-194 undo receipt: the state a removed candidate was derived from.
struct UndoReceipt {
    std::string parentCandidateId;  // empty = the opened project
    std::string restoredRevision;   // equals the removed candidate's base revision
};

struct Session {
    std::string id;           // "s_" + 32 lowercase hex
    std::map<std::string, ProjectEntry> projects;   // by project id
    std::map<std::string, OpenProject> open;        // by project id
    std::map<std::string, Candidate> candidates;    // by candidate id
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

    Result<std::string> openSession();
    Status closeSession(const std::string& sessionId);
    Session* session(const std::string& sessionId);  // nullptr when unknown
    std::size_t sessionCount() const { return sessions_.size(); }

    // Lists *.mgl files under the roots (no symlink or junction escapes) and assigns per-session ids.
    Result<std::vector<const ProjectEntry*>> listProjects(const std::string& sessionId);
    // Reads (<= maxProjectBytes), parses and compiles a listed project into session memory.
    Result<const OpenProject*> openProject(const std::string& sessionId, const std::string& projectId);
    // Applies an MGL transaction to a copy of an open project (or of a candidate) and stores the result as a new candidate.
    Result<const Candidate*> createCandidate(const std::string& sessionId, const std::string& projectId,
                                             const mgl::Transaction& tx, const std::string& fromCandidate = {});
    Status discardCandidate(const std::string& sessionId, const std::string& candidateId);
    // MG-194: removes the newest step of a candidate chain. Refusals (nothing removed): mcp.workspace.unknown_session,
    // mcp.workspace.unknown_candidate, mcp.edit.stale_revision (expectedRevision differs from the candidate's revision),
    // mcp.edit.has_descendants (another candidate was derived from it).
    // MG-196: restricts one session to `capabilities` (closed set; workspace.session and audit.read are always kept). Calls naming
    // the session get the server grants intersected with this set (narrowing only). Errors: mcp.workspace.unknown_session,
    // mcp.permission.unknown_capability.
    Status restrictSession(const std::string& sessionId, const std::vector<std::string>& capabilities);
    Result<UndoReceipt> undoCandidate(const std::string& sessionId, const std::string& candidateId, const std::string& expectedRevision);

    // True when `file` (canonicalized) lies inside one of the roots.
    bool insideRoots(const std::filesystem::path& file) const;

private:
    WorkspaceSessions() = default;
    std::string newId(const char* prefix);
    std::vector<std::filesystem::path> roots_;
    WorkspaceLimits limits_;
    std::map<std::string, Session> sessions_;
};

void registerWorkspaceTools(ToolRegistry& r);  // workspace.* and candidate.* tools (MG-185)

}  // namespace mg::mcp
