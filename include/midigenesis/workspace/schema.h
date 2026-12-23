#pragma once
// Workspace database schema (MG-319). Contract: specs/319-mg-319-workspace-schema/contracts/schema.md.
// The DDL lives in src/workspace/schema/NNNN_*.sql and is embedded at build time; each migration is pinned by SHA-256 so
// an accidental edit fails the tests (change the schema only by adding a migration). The structural validator parses
// the DDL text without a database engine: required tables, STRICT tables, foreign keys that name declared tables and
// columns, an index for every foreign-key column, bounded TEXT/BLOB columns, no connection pragmas. Executing the DDL
// is tested by an independent SQLite oracle (tests/scripts/test_workspace_schema.cpp, converted from Python by MG-967) and by the adapter (MG-323).
// Part of mg_core: no Qt, no network, no database.
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::ws {

// 1: MG-319 initial; 2: MG-485 provider budget ledger; 3: MG-490 audit; 4: MG-491 encrypted transcripts;
// 5: MG-340 request intent journal; 6: request journal link to the MG-485 provider ledger (one accounting truth)
inline constexpr int kSchemaVersion = 12;  // 9: engine version per revision; 10: build provenance per revision (MG-645); 11: provider audit hash chain (MG-1718); 12: budget guards (MG-2529)
inline constexpr std::int32_t kApplicationId = 1296520011;  // 0x4D47574B "MGWK"
inline constexpr const char* kMinSqliteVersion = "3.37.0";

struct Migration {
    int version = 0;
    std::string_view name;
    std::string_view sql;
    std::string_view sha256;  // pinned hash of `sql`
};
// Migrations ordered by strictly increasing version; the last one is kSchemaVersion (versions may have gaps).
const std::vector<Migration>& migrations();

// Migrations to run on a database at `currentVersion` (0 = empty). Errors: ws.schema.newer (database written by a
// newer MidiGenesis; open read-only or refuse), ws.schema.version (negative), ws.schema.pin (a migration's text does
// not match its pinned hash).
Result<std::vector<Migration>> planMigrations(int currentVersion);

struct SchemaIssue {
    std::string code;     // ws.schema.*
    std::string message;
};
struct ColumnInfo {
    std::string name, type;
    bool bounded = false;       // INTEGER/REAL, or a CHECK bounding length
    std::string referencesTable, referencesColumn;
};
struct TableInfo {
    std::string name;
    bool strict = false;
    std::vector<ColumnInfo> columns;
    std::vector<std::string> primaryKey;  // first column(s)
};
struct SchemaInfo {
    std::vector<TableInfo> tables;
    std::vector<std::pair<std::string, std::string>> indexes;  // (table, first column)
};
SchemaInfo parseSchema(std::string_view ddl);
// Empty when the DDL satisfies every structural rule.
std::vector<SchemaIssue> validateSchema(std::string_view ddl);
// All migrations concatenated in order (the DDL of a database at kSchemaVersion), for the structural validator.
std::string fullSchemaDdl();
// Tables every workspace schema must declare (autocreator.md section 5).
const std::vector<std::string_view>& requiredTables();

}  // namespace mg::ws
