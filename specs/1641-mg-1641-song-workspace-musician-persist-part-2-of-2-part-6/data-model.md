# Data model: MG-1641

- `struct LostVersion { std::string sourceId; std::uint64_t sequence; std::string branch; UtcTime createdAt; std::string code; }`.
- `struct Refork { std::string branch; std::string sourceFork; std::string usedInstead; }`.
- `struct SalvageReport { std::string sourceWorkspace, newWorkspace; std::size_t total, saved, lost;
  std::vector<LostVersion> lostVersions; std::vector<Refork> reforks; std::vector<std::string> droppedMergeParents /* source merge ids */; std::vector<std::string> notCarried; bool fingerprintMismatch = false; }`; no field holds a path (the caller knows the target);
  `fingerprintMismatch` is true only when the database's folder holds a backup manifest whose recorded SHA-256 differs
  from the database file;
  `saved + lost == total` always; `notCarried` = {"sessions", "proposals", "named versions", "checkpoints"}.
- `Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory,
  const std::string& databaseFileName, const StoreOpener& open, std::optional<UtcTime> now = std::nullopt)`.
  Errors: `ws.salvage.open` (source does not open), `ws.salvage.nothing` (no intact version), `ws.restore.exists`,
  `ws.restore.target`, `ws.restore.io`, `ws.store.*`. On any error nothing is left at the target.
- Event `workspace.salvaged` payload: `{"source": <workspace id>, "total", "saved", "lost", "lostVersions": [{"id",
  "sequence", "branch", "code"}], "reforks": [...]}`; no paths, no music.
