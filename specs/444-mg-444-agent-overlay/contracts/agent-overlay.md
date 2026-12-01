# Contract: agent overlay (MG-444)

`include/midigenesis/arrange/agent_overlay.h` (namespace `mg::arrange`, mg_core):

```cpp
enum class OverlayItemKind { Task, Proposal, Candidate };
std::string_view overlayItemKindName(OverlayItemKind);   // task | proposal | candidate
struct OverlayItem { OverlayItemKind kind; std::string id, role, status, summary, branch; std::optional<ws::RevisionId> revision;
                     std::string author; int added, removed, changed; bool harmonyChanged, stale; std::string note; };
struct OverlayCell { int track /* -1 harmony, -2 new tracks */, section /* -1 outside */; std::vector<std::size_t> items;
                     int added, removed, changed; };
struct AgentOverlay { std::string baseToken; std::vector<OverlayItem> items; std::vector<OverlayCell> cells;
                      std::vector<std::size_t> unscoped; const OverlayCell* cellAt(int, int) const;
                      std::string cellText(const OverlayCell&) const; std::string text() const; };
struct CandidateInput { std::string branch, author, baseToken; ws::RevisionId revision; Composition score; };
AgentOverlay buildAgentOverlay(const Composition& base, const std::string& baseToken,
                               const std::optional<ws::SessionRecord>& session, const std::vector<CandidateInput>& candidates);
Result<AgentOverlay> agentOverlayFor(ws::WorkspaceService& service, std::string_view branch = "main");  // read only
```

Qt `AgentOverlayPanel(StudioDocument*)`: object names `agentOverlayPanel`, `agentOverlayGrid`, `agentOverlayDetail`,
`agentOverlayUnscoped`, `agentOverlayRefresh`, `agentOverlayStatus`; `selectCell(row, col)` returns
"proposal:<id>", "revision:<id>", "branch:<name>", "task:<n>".
