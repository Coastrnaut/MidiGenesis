# Data model: MG-1643

- `struct CopyEntry { std::string folderName; SongLabel label; bool openable; std::string errorCode;
  std::vector<RevisionId> missing; }` (folder name only, never a full path).
- `struct RecoveryListing { RevisionId lastVerified; std::uint64_t lastVerifiedSequence; std::vector<CopyEntry> copies; }`;
  `Result<RecoveryListing> recoveryListing(const std::string& originalFolder, const std::string& databaseFileName,
  const StoreOpener& open)`; errors `ws.recovery.open`, `ws.store.*`. Checks at most `kRecoveryListLimit` (200) siblings.
- `inline constexpr std::string_view kLastBranchScope = "song", kLastBranchKey = "last_branch";`
  `Status recordLastBranch(WorkspaceService&, const BranchId&)`; `struct ReopenView { BranchRecord branch; bool lastViewed;
  std::string message; }`; `Result<ReopenView> reopenBranch(WorkspaceService&)` (read-only).
- `struct SectionMove { std::string label; int fromBar = 0, toBar = 0; std::size_t notes = 0; bool operator==(const
  SectionMove&) const = default; }`; `std::vector<SectionMove> detectSectionMoves(const RevisionEnvelope& from, const
  RevisionEnvelope& to)`; `HistoryEntry::sectionMoves`.
- `struct DroppedNote { std::string track; int bar = 0; int beat = 0; int pitch = 0; std::string reason; }`;
  `TxReceipt::droppedOverlaps` (`std::vector<DroppedNote>`, operation order; empty in dry runs).
