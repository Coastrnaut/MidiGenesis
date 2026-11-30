# Contract: `midigenesis/mcp/workspace.h` and workspace tools (MG-185)

```cpp
namespace mg::mcp {
class WorkspaceSessions {
public:
    static Result<std::unique_ptr<WorkspaceSessions>> create(const WorkspaceConfig&);   // mcp.workspace.bad_root
    const std::vector<std::filesystem::path>& roots() const;
    Result<std::string> openSession();
    Status closeSession(const std::string& sessionId);
    Session* session(const std::string& sessionId);
    Result<std::vector<const ProjectEntry*>> listProjects(const std::string& sessionId);
    Result<const OpenProject*> openProject(const std::string& sessionId, const std::string& projectId);
    Result<const Candidate*> createCandidate(const std::string& sessionId, const std::string& projectId,
                                             const mgl::Transaction& tx, const std::string& fromCandidate = {});
    Status discardCandidate(const std::string& sessionId, const std::string& candidateId);
    bool insideRoots(const std::filesystem::path&) const;
};
void registerWorkspaceTools(ToolRegistry&);
}
```

| Tool | Side effect | Capabilities | Input (all closed objects) | Output |
|---|---|---|---|---|
| `workspace.open_session` | candidate_write | workspace.session | `{}` | `session_id`, `roots[{root_id,name}]`, `limits` |
| `workspace.close_session` | candidate_write | workspace.session | `session_id` | `closed`, `discarded_candidates` |
| `workspace.list_projects` | read_only | workspace.session | `session_id` | `projects[{project_id,root_id,name}]`, `truncated` |
| `workspace.open_project` | read_only | workspace.session, score.read | `session_id`, `project_id` | `project_id,name,revision,title,tracks,sections,notes` |
| `candidate.create` | candidate_write | candidate.write, score.read | `session_id`, `project_id`, `transaction` (MGL patch JSON string ≤ 262144), optional `from_candidate_id` | `candidate_id, project_id, base_revision, revision, notes_added/removed/modified, tracks_changed, sections_changed` |
| `candidate.list` | read_only | workspace.session | `session_id` | `candidates[{candidate_id,project_id,base_revision,revision}]` |
| `candidate.discard` | candidate_write | candidate.write | `session_id`, `candidate_id` | `discarded` |

Workspace failures are tool execution errors (`isError: true`, text `mcp.workspace.<code>: <message>`), never containing an
absolute path. `midigenesis_mcp --root DIR` (repeatable); an invalid root exits 2 with a stderr message and empty stdout.
