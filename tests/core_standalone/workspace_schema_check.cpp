// Qt-free workspace schema check (MG-319): links only mg_core and runs in every preset including the core-only one.
// Structural validation of the embedded DDL (tables, STRICT, foreign keys + indexes, bounds, pragmas), negative DDL
// fixtures, migration planning and the pinned migration hash. Execution of the DDL is covered by the independent
// SQLite oracle tests/scripts/test_workspace_schema.py.
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/schema.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

bool hasIssue(const std::vector<SchemaIssue>& v, const std::string& code, const std::string& needle) {
    return std::any_of(v.begin(), v.end(), [&](const SchemaIssue& i) { return i.code == code && i.message.find(needle) != std::string::npos; });
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
    const auto p = s.find(from);
    if (p != std::string::npos) s.replace(p, from.size(), to);
    return s;
}

int checkShippedSchema() {
    // MG-340: migrations 1 (initial) and 5 (request_journal); 2..4 are the provider-budget migrations of another
    // branch and are merged in order by the lead. Versions strictly increase; the last one equals kSchemaVersion.
    const auto& ms = migrations();
    CHECK(ms.size() >= 2 && ms.front().version == 1 && ms.front().name == "initial");
    CHECK(ms.back().version == kSchemaVersion && kSchemaVersion >= 5);
    bool has5 = false;
    std::string ddl;
    for (std::size_t i = 0; i < ms.size(); ++i) {
        if (i > 0) CHECK(ms[i].version > ms[i - 1].version);
        const std::string text(ms[i].sql);
        CHECK(text.rfind("-- MidiGenesis workspace schema", 0) == 0);
        CHECK(text.find('\r') == std::string::npos);  // LF-normalised before hashing
        CHECK(mg::sha256Hex(text) == ms[i].sha256);
        CHECK(text.find("PRAGMA user_version = " + std::to_string(ms[i].version) + ";") != std::string::npos);
        if (ms[i].version == 5) has5 = ms[i].name == "request_journal" && text.find("CREATE TABLE request_journal") != std::string::npos;
        ddl += text + "\n";
    }
    CHECK(has5);
    CHECK(std::string(ms.front().sql).find("PRAGMA application_id = " + std::to_string(kApplicationId) + ";") != std::string::npos);
    const auto issues = validateSchema(ddl);  // the cumulative schema
    for (const auto& i : issues) std::fprintf(stderr, "issue %s: %s\n", i.code.c_str(), i.message.c_str());
    CHECK(issues.empty());
    const auto info = parseSchema(ddl);
    CHECK(info.tables.size() >= requiredTables().size() + 1);  // + request_journal (MG-340)
    std::size_t fks = 0, cols = 0;
    for (const auto& t : info.tables) {
        CHECK(t.strict);
        for (const auto& c : t.columns) {
            ++cols;
            if (!c.referencesTable.empty()) ++fks;
        }
    }
    std::printf("schema v%d: %zu tables, %zu columns, %zu foreign keys, %zu indexes\n", kSchemaVersion, info.tables.size(), cols, fks,
                info.indexes.size());
    CHECK(fks >= 30);
    return 0;
}

int checkNegativeDdl() {
    const std::string ddl(migrations()[0].sql);
    // Missing required table.
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE TABLE audit (", "CREATE TABLE audit_log (")), "ws.schema.missing_table", "audit"));
    // Not STRICT.
    CHECK(hasIssue(validateSchema(replaced(ddl, "    PRIMARY KEY (scope, key)\n) STRICT;", "    PRIMARY KEY (scope, key)\n);")),
                   "ws.schema.not_strict", "view_preferences"));
    // Foreign key to an undeclared table.
    CHECK(hasIssue(validateSchema(replaced(ddl, "REFERENCES sessions (id)", "REFERENCES session (id)")), "ws.schema.fk_target", "session"));
    // Foreign key to a non-key column.
    CHECK(hasIssue(validateSchema(replaced(ddl, "REFERENCES candidates (id)", "REFERENCES candidates (metrics)")), "ws.schema.fk_target",
                   "candidates.metrics"));
    // Foreign key without an index.
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE INDEX proposals_candidate ON proposals (candidate_id);\n", "")),
                   "ws.schema.fk_index", "proposals.candidate_id"));
    // Unbounded payload column.
    CHECK(hasIssue(validateSchema(replaced(ddl, "    payload     TEXT    NOT NULL CHECK (length(CAST(payload AS BLOB)) <= 16384),",
                                           "    payload     TEXT    NOT NULL,")),
                   "ws.schema.unbounded", "events.payload"));
    // Connection pragmas do not belong in a migration.
    CHECK(hasIssue(validateSchema("PRAGMA foreign_keys = OFF;\n" + ddl), "ws.schema.pragma", "foreign_keys"));
    CHECK(hasIssue(validateSchema("PRAGMA journal_mode = DELETE;\n" + ddl), "ws.schema.pragma", "journal_mode"));
    // A comment or string containing keywords does not confuse the parser.
    CHECK(validateSchema("-- CREATE TABLE nope (x TEXT);\n" + ddl).empty());
    return 0;
}

int checkMigrationPlanning() {
    auto from0 = planMigrations(0);
    CHECK(from0.ok() && from0->size() == migrations().size() && from0->front().version == 1);
    auto from1 = planMigrations(1);
    CHECK(from1.ok() && !from1->empty() && from1->back().version == kSchemaVersion);
    for (const auto& m : from1.value()) CHECK(m.version > 1);
    auto fromTop = planMigrations(kSchemaVersion);
    CHECK(fromTop.ok() && fromTop->empty());
    CHECK(planMigrations(kSchemaVersion + 1).error().code == "ws.schema.newer");
    CHECK(planMigrations(-1).error().code == "ws.schema.version");
    CHECK(std::string(kMinSqliteVersion) == "3.37.0");
    return 0;
}
}  // namespace

int main() {
    if (checkShippedSchema()) return 1;
    if (checkNegativeDdl()) return 1;
    if (checkMigrationPlanning()) return 1;
    std::printf("workspace_schema_check: OK\n");
    return 0;
}
