# Contract: history search (MG-387)

`include/midigenesis/workspace/history_search.h` (mg_core, namespace `mg::ws`):

```cpp
inline constexpr std::size_t kDefaultHistoryPage = 200;
struct TouchedTrack { StableId id; std::string name; int program; };
struct TouchedSection { std::string label; int startBar; };
struct HistoryEntry { std::uint64_t sequence; RevisionId revision; BranchId branch; ActorKind authorType;
                      std::string role, author, operation; std::optional<ProviderRef> provider; UtcTime createdAt;
                      std::vector<TouchedTrack> tracks; std::vector<TouchedSection> sections;
                      std::vector<DecisionKind> decisions; std::string summary; bool recorded; };
struct HistoryQuery { std::optional<ActorKind> authorType; std::string role, providerProfile, model;
                      std::optional<UtcTime> from, to; std::string instrument, section;
                      std::optional<DecisionKind> decision; std::string branch;
                      std::size_t limit = kDefaultHistoryPage; std::optional<std::uint64_t> before; };
struct HistoryPage { std::vector<HistoryEntry> entries; std::optional<std::uint64_t> next; std::size_t examined = 0; };

// Facts of one version from its envelope and its first parent's (pure).
HistoryEntry historyFacts(const RevisionMetadata&, const RevisionEnvelope* parent, const RevisionEnvelope& self);

class HistoryIndex {
public:
    static Result<HistoryIndex> build(WorkspaceService&);   // errors: ws.store.*, ws.blob.*, ws.envelope.*, ws.service.*
    Status extend(WorkspaceService&);                       // indexes versions newer than the last indexed one
    Result<HistoryPage> query(const HistoryQuery&) const;   // errors: ws.search.query, ws.service.branch
    std::size_t size() const; std::uint64_t lastSequence() const;
    const std::vector<HistoryEntry>& entries() const;       // ascending sequence
};
// Reference scan over the same entries (oracle for tests); same errors as query.
Result<HistoryPage> scanHistory(const std::vector<HistoryEntry>& entries, const std::vector<BranchRecord>& branches,
                                const HistoryQuery& q);
```

Guarantees: nothing is written; results ordered by sequence descending; identical inputs give identical pages; with a
narrowing filter `examined` <= the shortest lookup list; `query` == `scanHistory` for every query.

Studio: Edit > Search history... (Ctrl+Alt+H) opens `HistorySearchDialog` (object name `historySearchDialog`): fields
author (any/person/agent/system), role, provider, model, from, to, instrument, section, decision, branch; Search button
(default); result list with accessible name "History search results"; read only.
