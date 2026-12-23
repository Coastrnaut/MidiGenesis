# Contract: prompt history erase preview and search erase (MG-1298)

mg_core, include/midigenesis/composer/prompt_history.h (namespace mg::composer).

```cpp
struct ErasePreviewEntry { std::int64_t seq; ws::UtcTime createdAt; std::string source; ws::BranchId branch;
                           std::string excerpt; std::int64_t duplicateOf = 0; };
struct ErasePreview { std::string query; std::vector<ErasePreviewEntry> entries; std::vector<std::int64_t> unreadable;
                      std::string fingerprint; };

// Read-only. Errors: composer.history.query (MG-450 rules, or no letter or digit), ws.store.*.
Result<ErasePreview> previewPromptErase(ws::WorkspaceService& service, std::string_view query);

// Person only, all or nothing. Errors: composer.history.not_permitted, ws.service.read_only, composer.history.query,
// composer.history.empty (no match), composer.history.stale (fingerprint differs), ws.store.*.
// Returns the MG-450 erase notice with the erased count.
Result<std::string> eraseMatchingPrompts(ws::WorkspaceService& service, std::string_view query,
                                         std::string_view fingerprint, const ws::Actor& who);
```

`promptMatches` (changed rule): `text::containsFolded` over the description, genre, mood, instruments and constraints;
an empty query matches every readable brief (MG-450). Every ASCII-rule match still matches.

Notice: "N prompt texts were deleted from this song's history. The song itself, its versions and its other records are
unchanged. Earlier copies may still exist in saved checkpoint drafts, backups and exported archives made before the
deletion. Spellings that differ only by accents written as separate marks were not matched."

No CLI or MCP name is added (the studio panel is a GUI split).
