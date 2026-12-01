# Contract: role context and per-role tools (MG-361)

## Core (mg_core, Qt-free)

```cpp
// role_tools.h
enum class ToolClass { Read, Analyze, Propose };
struct RoleToolEntry { std::string tool; ToolClass cls; std::vector<std::string> optional; };
struct RoleToolSet { std::string role; std::vector<RoleToolEntry> tools; };
inline constexpr int kRoleToolSetVersion = 1; inline constexpr std::size_t kMaxRoleTools = 12;
const std::vector<RoleToolSet>& roleToolSets();            // 20 roles, role-profile order
const RoleToolSet* roleToolSet(std::string_view role);
std::vector<std::string> roleToolNames(std::string_view role);
std::vector<std::string> roleToolSetProblems(const std::vector<RoleToolSet>& sets);  // core rules; empty = valid
Json roleToolSetsToJson();                                  // {"schema":"mg.role.tools/1","version":1,"roles":[...]}

// role_context.h
struct TaskContextOptions { std::size_t maxBytes = 8192; std::size_t maxNotes = 256; };
struct TaskContext { Json context; std::string text, hash; std::size_t bytes = 0, estimatedTokens = 0;
                     ws::RevisionId baseRevision; std::string baseToken; int toolSetVersion = 0; std::vector<std::string> tools; };
Result<TaskContext> buildTaskContext(const ws::Snapshot& base, const SessionTaskView& task, const TaskContextOptions& o = {});
Result<TaskContext> buildTaskContextFor(ws::WorkspaceService& svc, const SessionTaskView& task, const TaskContextOptions& o = {});
Status recordTaskContext(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const TaskContext& c, ws::UtcTime at);
```

### Errors

The `buildTaskContext` functions can fail with these errors:

| Code | Meaning |
|---|---|
| `orch.ctx.bad_options` | Options are outside their bounds (inherited from MG-220). |
| `orch.ctx.budget_too_small` | The byte budget is too small (inherited from MG-220). |
| `orch.ctx.base` | The base revision is not available, or it does not match the task's assignment. |
| `orch.ctx.minimization` | The context contains path-like or secret-like text. |
| `orch.ctx.scope` | No track in the scope exists in the score. |

## MCP bridge (mg_mcp)

```cpp
// mcp/role_tools.h
ToolRegistry inAppRegistry();
enum class ToolAdmission { Read, Analyze, Propose, Inadmissible };
ToolAdmission classifyTool(const ToolSpec& spec);
std::string providerToolName(std::string_view mcpName);    // dots -> "_"
Result<Json> strictProjection(const Json& inputSchema, const std::vector<std::string>& optional);
struct RoleToolIssue { std::string role, tool, code, message; };
std::vector<RoleToolIssue> validateRoleToolSets(const ToolRegistry& r, const std::vector<orch::RoleToolSet>& sets = orch::roleToolSets());
struct StagedProposal { std::string tool, candidateRevision, candidateBranch, candidateHash, baseToken; };
struct RoleToolRun { std::vector<StagedProposal> proposals; std::vector<std::string> calls; std::string mainToken; bool mainChanged = false; };
Result<std::vector<ai::ClientTool>> buildRoleClientTools(const ToolRegistry& r, std::string_view role, ws::WorkspaceService& song, RoleToolRun& run);
```

### Errors

`buildRoleClientTools` can fail with these errors:

| Code | Meaning |
|---|---|
| `mcp.roletools.role` | The role is unknown. |
| `mcp.roletools.invalid` | Validation found issues in the role's tool set. |

A handler can return these errors as tool errors with `isError` set:

| Code | Meaning |
|---|---|
| `mcp.roletools.main_changed` | The main head changed during the run (the guard). |
| Registry refusals | Any refusal the registry returns is passed through as a tool error. |
