#pragma once
// In-app role tools (MG-361, owner amendment 2026-12-01). Contract: specs/361-mg-361-role-context/contracts/role-context.md.
// Offers a role's curated tool set (orch::roleToolSets) to Claude or a local Qwen model as strict client tools for the
// MG-174 tool loop, on the in-app registry (built-in tools plus the MG-331 song-workspace tools). Admission is decided
// from the registry's own metadata (side-effect class and capabilities, never free-text annotations: S585): read =
// read-only with score.read; analyze = read-only with catalog.read or mgl.read; propose = candidate-write with only
// candidate.write and on the propose allow-list (song.propose, which stores a candidate on a new draft branch; MG-3601:
// chart.patch, candidate.write plus score.read, which keeps one candidate of the bound song for the person to apply).
// Project mutation, export, audit, workspace-session tools and every tool that needs a file-workspace session or
// project id are inadmissible; the registry itself has no shell, process, file or network tools. Offered schemas are a
// strict projection of the registry schema (S582, S583): unsupported keywords dropped, additionalProperties false on
// every object, only the listed optional parameters kept, nested optional properties dropped, no identity, path,
// session or project fields. Handlers bind the song workspace themselves, validate against the full registry schema,
// record every successful propose call as a staged proposal and refuse to continue when the main branch head changed.
// Toolservice layer: no Qt, no sockets, no process launches.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/service.h"

namespace mg::mcp {

// builtinRegistry() plus registerSongWorkspaceTools().
ToolRegistry inAppRegistry();

enum class ToolAdmission { Read, Analyze, Propose, Inadmissible };
std::string_view toolAdmissionName(ToolAdmission a);  // read | analyze | propose | inadmissible
ToolAdmission classifyTool(const ToolSpec& spec);

// "song.read" -> "song_read" (provider names allow [A-Za-z0-9_-]{1,64}).
std::string providerToolName(std::string_view mcpName);

// Strict projection of an input schema keeping the required properties and the listed optional ones. Error
// mcp.roletools.optional when a listed optional parameter is not an optional property of the schema.
Result<Json> strictProjection(const Json& inputSchema, const std::vector<std::string>& optional);

// MG-3601: song-bound registry tools. Their `project_id` names the song workspace the role bridge binds (the MCP
// song workspace of buildRoleClientTools), so they are admitted although they name a project: the offered schema leaves
// project_id out and the handler sets it to the bound workspace's id. They are never offered in the session binding.
// MG-2172: evaluate.critique_support measures its facts from the bound song; its optional session and candidate fields are
// never offered (strict projection), so the bridge's project_id alone selects the song.
inline constexpr const char* kSongBoundTools[] = {"chart.format_preview", "chart.from_score", "chart.patch", "evaluate.critique_support"};
bool isSongBoundTool(std::string_view name);
// The strict schema a role is offered for `spec`: strictProjection, after removing project_id from a song-bound tool.
Result<Json> roleProjection(const ToolSpec& spec, const std::vector<std::string>& optional);

struct RoleToolIssue {
    std::string role, tool;
    std::string code;  // unknown | class | inadmissible | optional | name | limits | schema | identity
    std::string message;
};
// Validates every set against the registry: names exist, declared class equals the registry class, admissible,
// listed optional parameters exist, provider names unique and valid, projected schemas pass ai::checkProviderSchema
// and carry no identity/path/session/project property, and per role at most 20 strict tools, 24 optional parameters
// and 16 union-typed parameters (S582). Also reports orch::roleToolSetProblems. Empty = valid.
std::vector<RoleToolIssue> validateRoleToolSets(const ToolRegistry& registry,
                                                const std::vector<orch::RoleToolSet>& sets = orch::roleToolSets());

// MG-2464 (contracts in specs/2464-*/contracts/role-tool-lineage.md): which tracks a staged proposal edits, from the
// candidate compared with its base revision (ws::diffVersions). Identified by its proposal id: the candidate revision
// (song.propose and the other registry proposals) or the kept candidate's hash (chart.patch).
struct LineageTrack {
    StableId track = 0;
    std::string name;    // in the candidate (the base when removed); names and ids only, never note content
    std::string change;  // changed | added | removed
};
struct ProposalLineage {
    bool recorded = false;  // false: written before MG-2464 ("not recorded")
    std::string proposal;   // the proposal id
    int callIndex = -1;     // position of the propose call in RoleToolRun::calls
    std::string tool;
    bool noop = false;      // the candidate changes no track
    std::vector<LineageTrack> tracks;  // by track id
};
Json lineageToJson(const ProposalLineage& l);
ProposalLineage lineageFromJson(const Json& j);  // absent or not an object: {"recorded":false,"tracks":[]}

struct StagedProposal {
    std::string tool;               // MCP name
    std::string candidateRevision;  // rev_...
    std::string candidateBranch;    // draft branch name
    std::string candidateHash;
    std::string baseToken;          // revision token the proposal was prepared against
    ProposalLineage lineage;        // MG-2464
};

// MG-2464: a tool call the role asked for and was refused because the tool is not offered to it. Reason: not_in_role_set
// (an admissible registry tool outside the role's set), inadmissible (a registry tool never offered to roles) or unknown.
// The name is the provider name as asked, at most 64 bytes, every byte outside [A-Za-z0-9_-] written as \xNN.
struct MissingOperation {
    std::string role, tool, reason;
    int calls = 0;
};
inline constexpr std::size_t kMaxMissingOperations = 32;  // per role
// From the loop's log: every event not executed whose note starts "unknown tool". Changes no tool set.
std::vector<MissingOperation> missingOperations(const ToolRegistry& registry, std::string_view role, const ai::ToolLoopResult& loop);
Json missingOperationsToJson(const std::vector<MissingOperation>& m);
std::vector<MissingOperation> missingOperationsFromJson(const Json& j);  // absent: []

struct RoleToolRun {
    std::vector<StagedProposal> proposals;
    std::vector<std::string> calls;  // MCP names in call order (executed handlers)
    std::string mainToken;           // the bound branch's head token when the tools were built (main by default)
    bool mainChanged = false;        // the bound branch changed during the run
    // MG-1955: the branch the tools are bound to and the revision id they read (set for every binding).
    std::string boundBranch;
    std::string readRevision;
    // MG-2464: the song workspace the run is bound to (a propose call naming another song's version is refused with
    // mcp.roletools.song_mismatch) and the refused tool names of the role.
    std::string boundWorkspace;
    std::vector<MissingOperation> missing;
};
// MG-2464: {"proposals":[{"tool","candidate_revision","candidate_branch","candidate_hash","base_revision","lineage"}],
// "missing_operations":[...]} per role.
Json roleToolRunJson(const RoleToolRun& run);

// MG-1955: the branch a role's workspace tools read (default main: the behaviour before MG-1955, byte for byte). Any other
// branch is a draft binding: both routes (the core song tools and the registry song tools) read that branch's head as it
// was at bind time, every successful song-reading result names it (`read_from`), the guard watches it
// (mcp.roletools.draft_changed), and song-bound tools that can read only main are not offered.
struct RoleToolBinding {
    std::string branch = "main";
};
// MG-1955: the one rule both routes take their version from.
struct BoundSongVersion {
    std::string branch;    // branch name
    std::string revision;  // opaque revision id
    std::string token;     // revision token (proposals are prepared against it)
    orch::SnapshotPtr snapshot;  // the song at that head; null when it cannot be read as a song (no core song tools)
};
// Errors: mcp.roletools.branch (no such branch), then the workspace's read errors.
Result<BoundSongVersion> boundSongVersion(ws::WorkspaceService& song, std::string_view branch);
// MG-1955: a successful result with `read_from` {branch, revision}: added to a JSON object result, otherwise the result
// becomes {"read_from": ..., "result": <text>}. A failed result is returned unchanged.
ai::ToolOutcome withReadNote(ai::ToolOutcome outcome, const BoundSongVersion& version);

// The role's workspace-binding tools as strict client tools bound to `song` (MG-611: the core song tools read the main
// head; session-only tools such as song.propose_change are not offered here). The registry, `song` and `run` must
// outlive the tools. Errors: mcp.roletools.role (unknown role), mcp.roletools.invalid (validation issues for this role).
// MG-1227: `scope` StatisticsOnly leaves out the withheld tools and parameters (orch::entryUnderScope). Of song.read and
// song.history it also leaves out the revision token (it holds a content hash, which would confirm a guessed score) and,
// in the history, everything but id, sequence, author, plan state and time: a typed reason can name a note.
// MG-1955: `binding` names the branch the tools read (default main); see RoleToolBinding. Error mcp.roletools.branch when
// the branch does not exist (no tool is built).
Result<std::vector<ai::ClientTool>> buildRoleClientTools(const ToolRegistry& registry, std::string_view role, ws::WorkspaceService& song,
                                                         RoleToolRun& run, orch::ContentScope scope = orch::ContentScope::LiteralNotes,
                                                         const RoleToolBinding& binding = {});

// MG-611: the resolver a composer session's RoleToolPolicy uses for registry entries in the session binding: only
// analyze-class material/catalog tools (no song workspace, no session, no propose), strict projection of the entry's
// optional parameters, handlers call the registry with an empty context. The registry must outlive the resolver.
orch::RegistryToolResolver registryToolResolver(const ToolRegistry& registry);

}  // namespace mg::mcp
