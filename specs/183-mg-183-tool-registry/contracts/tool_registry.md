# Contract: `midigenesis/mcp/schema_validator.h`, `midigenesis/mcp/tool_registry.h` (MG-183)

```cpp
namespace mg::mcp {
struct ValidationIssue { std::string path; std::string message; };
inline constexpr std::size_t kMaxIssues = 20;
struct SchemaRules { bool requireBounds = true; };            // input schemas: closed objects, bounded strings/arrays
// Checks that `schema` uses only the supported subset; returns issues (empty = acceptable).
std::vector<ValidationIssue> checkSchema(const Json& schema, const SchemaRules& rules);
// Validates `value` against a schema already accepted by checkSchema; at most kMaxIssues issues.
std::vector<ValidationIssue> validate(const Json& schema, const Json& value);

enum class SideEffect { ReadOnly, CandidateWrite, ProjectMutation };
std::string sideEffectName(SideEffect);                       // read_only | candidate_write | project_mutation
const std::vector<std::string>& capabilitySet();             // closed, sorted
bool isValidToolName(std::string_view);
bool containsForbiddenToken(std::string_view);               // shell, exec, process, spawn, cmd, file, path, fs, dir,
                                                              // net, http, url, socket, download (segment match)
class WorkspaceSessions;                                      // MG-185
struct ToolContext { std::chrono::steady_clock::time_point deadline; WorkspaceSessions* workspace = nullptr; bool expired() const; };
struct ToolOutcome { Json structured; bool isError = false; std::string text; };
using ToolHandler = std::function<ToolOutcome(const Json& args, ToolContext& ctx)>;
struct ToolSpec { std::string name, title, description; int version = 1; Json inputSchema, outputSchema;
                  std::vector<std::string> capabilities; SideEffect sideEffect = SideEffect::ReadOnly; ToolHandler handler; };

class ToolRegistry {
public:
    Status add(ToolSpec spec);                                // error codes below; registry unchanged on error
    const ToolSpec* find(std::string_view name) const;
    std::vector<const ToolSpec*> tools() const;               // sorted by name
    std::size_t size() const;
    Json exportDocument() const;                              // registry export (data-model.md)
    static Json toolListEntry(const ToolSpec&);               // MCP Tool object (+ _meta vendor keys), same for both eras
    Json toolList() const;                                    // array of toolListEntry, sorted by name
    // Validates args, runs the handler with a deadline, validates the output. Unknown tool: nullopt.
    std::optional<ToolOutcome> call(std::string_view name, const Json& args, ToolContext& ctx) const;
};
void addBuiltin(ToolRegistry&, ToolSpec);                     // refusal of a built-in = programming error: std::logic_error
ToolOutcome errorOutcome(const std::string& message, const std::string& path = {});
ToolRegistry builtinRegistry();                               // mgl.validate, mgl.format (+ MG-185 workspace tools)
}
```

Registration error codes (`Status` error `code`): `mcp.registry.duplicate_name`, `mcp.registry.bad_name`,
`mcp.registry.forbidden_name`, `mcp.registry.bad_text`, `mcp.registry.bad_version`, `mcp.registry.bad_capability`,
`mcp.registry.forbidden_capability`, `mcp.registry.side_effect_mismatch`, `mcp.registry.bad_input_schema`,
`mcp.registry.bad_output_schema`, `mcp.registry.no_handler`.

Call outcomes: argument issues → `{isError:true, structured:{errors:[{path,message}]}}` without running the handler; handler
exception → `{isError:true, structured:{errors:[{path:"",message:"internal tool error"}]}}`; output violating outputSchema →
same error shape with message "tool output failed its output schema" (+ issues).
