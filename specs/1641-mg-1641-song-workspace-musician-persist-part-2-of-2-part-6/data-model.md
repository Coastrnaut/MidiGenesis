# Data model: MG-1641

- `struct LostVersion { std::string sourceId; std::uint64_t sequence; std::string branch; UtcTime createdAt; std::string code; }`.
  With `code == ws.store.version_missing` (`kMissingVersionCode`) the version's row is gone: `sourceId` and `branch` may be empty, `sequence`
  and `createdAt` 0; each means "the song no longer tells". `total` counts every stored version, also one no branch leads to, and these.
- `struct Refork { std::string branch; std::string sourceFork; std::string usedInstead; }`.
- `struct SameVersion { std::string sourceId; std::uint64_t sequence; std::string branch; std::string equals; }` (`equals`: the source
  version whose copy it equals).
- `struct SalvageReport { std::string sourceWorkspace, newWorkspace; std::size_t total, saved, lost;
  std::vector<LostVersion> lostVersions; std::vector<SameVersion> sameAsBefore; std::vector<Refork> reforks; std::vector<std::string> droppedMergeParents /* source merge ids */; std::vector<std::string> notCarried; bool fingerprintMismatch = false; bool partlyRead = false /* a row or record can't be read */; bool moreMayBeMissing = false; }`; no field holds a path (the caller knows the target);
  `fingerprintMismatch` is true only when the database's folder holds a backup manifest whose recorded SHA-256 differs
  from the database file;
  `saved + sameAsBefore + lost == total` always; `Refork::usedInstead` is empty when the branch starts from the new song's empty first version; `notCarried` = {"sessions", "proposals", "named versions", "checkpoints"}.
- `Result<SalvageReport> salvageAsNewWorkspace(const std::string& sourceDatabase, const std::string& targetDirectory,
  const std::string& databaseFileName, const StoreOpener& open, std::optional<UtcTime> now = std::nullopt)`.
  Errors: `ws.salvage.open` (source does not open), `ws.salvage.nothing` (no intact version), `ws.restore.exists`,
  `ws.restore.target`, `ws.restore.io`, `ws.store.*`. On any error nothing is left at the target.
- `Result<std::optional<SalvageReport>> storedSalvageReport(StoreReader&)`: the report read back from the new song; none when the song was
  not salvaged; `ws.salvage.record` when a part is missing or damaged or the counts and the lists don't add up.
- Event `workspace.salvaged`, subject the new song: `{"actor", "part", "parts", "source", "total", "saved", "lost", "fingerprint_mismatch", "partly_read", "more_may_be_missing",
  "items": [...]}`; an item has a `kind`: `lost` (id, sequence, branch, created, code), `same` (id, sequence, branch, equals), `refork`
  (branch, source_fork, used_instead), `merge` (id), `not_carried` (name). Several events when the items don't fit in one; no paths, no music.
