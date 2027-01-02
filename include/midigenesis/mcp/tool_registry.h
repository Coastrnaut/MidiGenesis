#pragma once
// MCP tool registry (MG-183). Contract: specs/183-mg-183-tool-registry/contracts/tool_registry.md; export schema:
// docs/mcp/tool-registry.schema.json. Every tool is a typed musical contract: stable name, title, description, version,
// bounded input schema, output schema, capabilities from a closed set and one side-effect class. There are no shell,
// process, file-system or network capabilities, and names or capabilities that mention them are refused.
// Toolservice layer: no Qt, no I/O.
#include <chrono>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::mcp {

enum class SideEffect { ReadOnly, CandidateWrite, ProjectMutation, Export };  // Export: MG-195
std::string sideEffectName(SideEffect s);  // read_only | candidate_write | project_mutation | export

// Closed capability set, sorted: audit.read (MG-196), candidate.write, catalog.read, export.render (MG-195), mgl.read,
// project.mutate, score.read, workspace.session. export.render belongs to the export class only (and the export class requires it).
const std::vector<std::string>& capabilitySet();
// 1..64 chars, ^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)*$
bool isValidToolName(std::string_view name);
// True when a '.', '_', '-', '/' or ' ' separated segment (case-insensitive) is one of: shell, exec, process, spawn, cmd, file,
// path, fs, dir, net, http, url, socket, download and (MG-196) credential, credentials, secret, secrets, password, passwd, token,
// tokens, apikey, keychain, keyring, vault, network, web, fetch, upload, curl, wget, browser.
bool containsForbiddenToken(std::string_view text);
// MG-2961: true when a segment (same splitting) names code execution: eval, script, scripts, code, python, lua,
// javascript, js, powershell, pwsh, bash, sh, interpreter, repl, wasm. Applied to tool names and capabilities at
// registration only (input property names such as a diagnostic "code" field are not tool names).
bool containsCodeExecutionToken(std::string_view text);

class WorkspaceSessions;  // MG-185
class PermissionPolicy;   // MG-196
class AuditLog;           // MG-196
class QuotaTracker;       // MG-199
}  // namespace mg::mcp
namespace mg::ws {
class WorkspaceService;  // MG-331
}  // namespace mg::ws
namespace mg::mcp {

inline constexpr std::chrono::milliseconds kDefaultToolBudget{10000};

struct ToolContext {
    std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + kDefaultToolBudget;
    WorkspaceSessions* workspace = nullptr;
    bool exportAllowed = false;  // MG-195: the user granted export.render when starting the server
    const PermissionPolicy* permissions = nullptr;  // MG-196: set by the server (permissions.status)
    const AuditLog* audit = nullptr;                // MG-196: set by the server (permissions.status)
    const QuotaTracker* quotas = nullptr;           // MG-199: set by the server (workspace.quota)
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();  // MG-199: server clock at admission
    ws::WorkspaceService* songWorkspace = nullptr;  // MG-331: song workspace bound by the host (null = not available)
    std::optional<std::string> songMergeTarget;     // MG-654: branch named by the person's --grant-merge (empty = none)
    std::function<void(const std::string& revision)> songWritten;  // MG-4036: a song tool's successful write (may be null)
    std::function<bool()> cancelled;  // MG-3028: the client cancelled this call (null = never)
    bool aiRole = false;  // MG-3579: set for AI callers (role tool loops, stdio MCP); host controls refused unless granted
    std::optional<Error> songSavingStopped;  // MG-4384: the host's last save check failed (song.info names it)
    bool expired() const { return std::chrono::steady_clock::now() > deadline; }
};

struct ToolOutcome {
    Json structured;       // result object (conforms to outputSchema unless isError); for errors {"errors":[{path,message}]}
    bool isError = false;
    std::string text;      // human-readable content block; empty = compact JSON of `structured`
    // MG-4114: what this answer said about damage of the stored song. The caller only reads that the song isn't available;
    // the host writes these words to the person's own log and never sends them.
    std::string withheld{};
};

using ToolHandler = std::function<ToolOutcome(const Json& args, ToolContext& ctx)>;

struct ToolSpec {
    std::string name;
    std::string title;        // 1..80 bytes
    std::string description;  // 1..1024 bytes, no control characters
    int version = 1;
    Json inputSchema;
    Json outputSchema;
    std::vector<std::string> capabilities;
    SideEffect sideEffect = SideEffect::ReadOnly;
    ToolHandler handler;
};

ToolOutcome errorOutcome(const std::string& message, const std::string& path = {});

class ToolRegistry {
public:
    // Refusal codes: mcp.registry.{duplicate_name, bad_name, forbidden_name, bad_text, bad_version, bad_capability,
    // forbidden_capability, side_effect_mismatch, bad_input_schema, bad_output_schema, no_handler}. Unchanged on error.
    // MG-2961: a name or capability naming code execution (containsCodeExecutionToken) is refused as forbidden_name or
    // forbidden_capability, like shell, process, file and network words.
    Status add(ToolSpec spec);
    // find() and tools() return pointers into this registry, so they are refused on a temporary (builtinRegistry()
    // returns by value; `builtinRegistry().find(...)` would dangle at the end of the full expression).
    const ToolSpec* find(std::string_view name) const&;
    const ToolSpec* find(std::string_view name) const&& = delete;
    std::vector<const ToolSpec*> tools() const&;  // sorted by name
    std::vector<const ToolSpec*> tools() const&& = delete;
    std::size_t size() const { return tools_.size(); }
    Json exportDocument() const;
    static Json toolListEntry(const ToolSpec& spec);  // MCP Tool object
    Json toolList() const;                             // array of toolListEntry, sorted by name
    // Validates arguments, runs the handler, validates its output. nullopt when the tool is unknown.
    // MG-3579: refused before the handler runs: a generate-class tool that would keep the song or a file
    // (mcp.tool.generate_writes_song), and a host control called with ctx.aiRole set and no songMergeTarget grant
    // (mcp.tool.host_control_closed).
    std::optional<ToolOutcome> call(std::string_view name, const Json& args, ToolContext& ctx) const;

private:
    std::map<std::string, ToolSpec, std::less<>> tools_;
};

// Registers a built-in tool; a refusal is a programming error and throws std::logic_error with the refusal code.
void addBuiltin(ToolRegistry& r, ToolSpec spec);
void registerMglTools(ToolRegistry& r);  // mgl.validate, mgl.format (MG-183), mgl.lint (MG-619)
ToolRegistry builtinRegistry();          // every built-in tool

}  // namespace mg::mcp
