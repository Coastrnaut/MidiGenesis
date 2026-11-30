# Contract: workspace schema (namespace `mg::ws`, Qt-free)

Header: `include/midigenesis/workspace/schema.h`. DDL: `src/workspace/schema/0001_initial.sql` (see data-model.md).

```cpp
inline constexpr int kSchemaVersion = 1;
inline constexpr std::int32_t kApplicationId = 1296520011;   // PRAGMA application_id in the DDL
inline constexpr const char* kMinSqliteVersion = "3.37.0";   // STRICT tables; adapter refuses older engines
struct Migration { int version; std::string_view name, sql, sha256; };
const std::vector<Migration>& migrations();                  // embedded, LF-normalised
Result<std::vector<Migration>> planMigrations(int currentVersion);  // ws.schema.newer | version | pin
SchemaInfo parseSchema(std::string_view ddl);
std::vector<SchemaIssue> validateSchema(std::string_view ddl);     // ws.schema.missing_table | not_strict | unbounded
                                                                    // | fk_target | fk_index | pragma
const std::vector<std::string_view>& requiredTables();
```

Adapter obligations (MG-323): set `journal_mode=WAL`, `synchronous=FULL`, `foreign_keys=ON` outside a transaction and
read them back; refuse SQLite older than `kMinSqliteVersion`; apply each planned migration in one `BEGIN IMMEDIATE`
transaction and insert its `schema_migrations` row (version, name, sha256, applied_at) in the same transaction; refuse
`ws.schema.newer` databases for writing; check `application_id` before migrating a non-empty file.

Rule: a released migration file is never edited; schema changes add `NNNN_<name>.sql` plus a pinned hash.
