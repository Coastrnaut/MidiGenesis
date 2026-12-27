# Data model: MG-1642

- `struct MergeLink { std::uint64_t sequence; BranchId targetBranch; bool operator==(const MergeLink&) const = default; }`;
  `HistoryEntry::mergedVia` : `std::vector<MergeLink>`, ascending sequence, empty for versions never merged.
  Archived or removed state of a named branch is read from the index's branch list (`HistoryIndex::branches`); a
  branch id with no record there is reported as removed.
- `enum class SongOrigin { Original, Restored }`; `struct SongLabel { SongOrigin origin; std::string backupId; UtcTime
  backupCreatedAt; bool fromRestoredCopy = false; std::string text; }` (`text` "Original" or "Restored copy of backup
  <id>, made <time>").
- `struct HistoryComparison { std::vector<RevisionId> shared, onlyFirst, onlySecond; }` (each ascending sequence);
  `Result<HistoryComparison> compareHistories(WorkspaceStore& first, WorkspaceStore& second)` (reads each through
  `read()`). Errors: `ws.compare.unrelated` (different workspace ids), `ws.store.*`.
- `Result<SongLabel> songLabel(StoreReader& reader)` reads every event (the call's largest limit, newest first) and
  uses the newest `workspace.restored`; an older `workspace.restored` in the same song sets `fromRestoredCopy`.
- `std::vector<RevisionId> RevisionGraph::mergeBases(const RevisionId& a, const RevisionId& b) const` (ascending
  sequence; empty when unrelated or a node is absent).
- `struct BaseChanges { RevisionId base; VersionDiff current; VersionDiff incoming; }`; `struct MergeBaseReport {
  std::vector<BaseChanges> bases; }`; `Result<MergeBaseReport> mergeBaseReport(WorkspaceService&, std::string_view
  currentRef, std::string_view incomingRef)`. Errors: `ws.merge.unrelated`, the `resolveVersionRef` errors.
