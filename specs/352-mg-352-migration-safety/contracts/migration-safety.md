# Contract: MG-352 migration safety

## mg_core (`midigenesis/workspace/migration_safety.h`)

```cpp
inline constexpr const char* kMigrationBackupSchema = "mg.migration-backup/1";
inline constexpr const char* kMigrationBackupDirectoryName = "migration-backups";
enum class SchemaState { Fresh, Current, Upgrade, Newer };
Result<SchemaState> classifySchema(long long tableCount, int userVersion);   // ws.schema.version
struct MigrationBackupManifest { std::string id; UtcTime createdAt; int fromVersion, toVersion;
                                 std::string file, fileSha256; std::uint64_t fileBytes; };
std::string migrationManifestToJson(const MigrationBackupManifest&);
Result<MigrationBackupManifest> migrationManifestFromJson(std::string_view);  // ws.migration.manifest
std::string migrationBackupFolderName(int from, int to, UtcTime t, std::uint32_t random);
Result<MigrationBackupManifest> verifyMigrationBackupFolder(const std::string& dir);
//   ws.migration.manifest, ws.migration.missing (file set not exact), ws.migration.hash (size or SHA-256)
```

## Adapter (`SqliteOptions`, `SqliteWorkspaceStore`)

- `std::string migrationBackupRoot` - empty: `<db folder>/migration-backups`.
- `std::function<std::optional<Error>(int version, int statementIndex)> migrationHookForTest` - called before each
  migration statement (index from 1 across the whole plan); an error rolls back and fails the open.
- `const std::optional<MigrationBackupInfo>& migrationBackup() const` - the copy published by this open (directory and
  manifest) or nullopt.
- Error added to `open`: `ws.migration.backup` (copy could not be written or verified; the file is unchanged).
- Unchanged codes: `ws.schema.newer` (now raised before any pragma for both modes), `ws.store.read_only` for an upgrade
  on a read-only open (no copy written).
