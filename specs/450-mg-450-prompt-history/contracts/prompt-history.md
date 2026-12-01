# Contract: prompt history (MG-450)

Store port (`mg::ws`):

```cpp
struct PromptRecord { std::int64_t seq; BranchId branch; RevisionId revision; std::string source, promptText, briefJson;
                      UtcTime createdAt; std::optional<UtcTime> erasedAt; };
// StoreReader
virtual Result<std::vector<PromptRecord>> promptHistory();            // seq order; default ws.store.unsupported
virtual Result<std::optional<PromptRecord>> promptEntry(std::int64_t seq);
// StoreTransaction
virtual Result<std::int64_t> insertPrompt(const PromptRecord& r);      // ws.store.constraint on bad fields/references
virtual Status erasePrompt(std::int64_t seq, UtcTime at);              // ws.store.constraint unknown / already erased
```

Composer (`mg::composer`):

```cpp
Result<std::int64_t> recordPrompt(ws::WorkspaceService& s, std::string_view branch, const SongBrief& b, std::string_view source);
    // composer.history.source | composer.history.full | composer.brief.* | ws.service.read_only | ws.store.*
Result<std::vector<PromptEntry>> listPrompts(ws::WorkspaceService& s);           // newest first
Result<std::vector<PromptEntry>> searchPrompts(ws::WorkspaceService& s, std::string_view query);  // composer.history.query
bool promptMatches(const SongBrief& b, std::string_view query);                    // the search rule
Result<SongBrief> reusePrompt(ws::WorkspaceService& s, std::int64_t seq);          // composer.history.unknown|erased|unreadable
Result<std::string> erasePrompt(ws::WorkspaceService& s, std::int64_t seq, const ws::Actor& who);  // notice text
    // composer.history.unknown|erased|not_permitted, ws.service.read_only
Result<BriefTicket> saveForDispatchAndRecord(ws::WorkspaceService& s, std::string_view branch, const SongBrief& b, std::string_view source);
```

Panel: `mg::gui::PromptHistoryPanel(StudioDocument* doc, BriefPanel* target, QWidget* parent)`; `refresh()`,
`setQuery()`, `listedCount()`, `reuseSelected()`, `eraseSelected()` (confirm hook), signal `reused(qint64 seq)`.
