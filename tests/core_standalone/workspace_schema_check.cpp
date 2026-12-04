// Qt-free workspace schema check (MG-319): links only mg_core and runs in every preset including the core-only one.
// Structural validation of the embedded DDL (tables, STRICT, foreign keys + indexes, bounds, pragmas), negative DDL
// fixtures, migration planning and the pinned migration hash. Execution of the DDL is covered by the independent
// SQLite oracle tests/scripts/test_workspace_schema.py.
#include "mg_test_main.h"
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
    // MG-319 initial + MG-485 provider budget ledger + MG-490 audit + MG-491 transcripts + MG-340 request journal; each
    // migration is pinned and sets its own user_version.
    // + 6: request journal link to the provider ledger (MG-340/MG-485 integration).
    // + 7: history lookup indexes (MG-546, additive).
    // + 8: prompt history (MG-450, additive table).
    static_assert(kSchemaVersion == 10);
    CHECK(ms.size() == static_cast<std::size_t>(kSchemaVersion));
    CHECK(ms[0].version == 1 && ms[0].name == "initial");
    CHECK(ms[1].version == 2 && ms[1].name == "provider_budget");
    CHECK(ms[2].version == 3 && ms[2].name == "provider_audit");
    CHECK(ms[3].version == 4 && ms[3].name == "provider_transcripts");
    CHECK(ms[4].version == 5 && ms[4].name == "request_journal");
    CHECK(ms[5].version == 6 && ms[5].name == "request_journal_provider_link");
    CHECK(ms[6].version == 7 && ms[6].name == "history_indexes");
    CHECK(ms[7].version == 8 && ms[7].name == "prompt_history");
    // + 9: engine version per revision (research mismatch item 8, additive nullable column; older revisions unknown).
    CHECK(ms.size() >= 9 && ms[8].version == 9 && ms[8].name == "revision_engine_version");
    // + 10: build provenance per revision (MG-645, additive columns with default unknown).
    CHECK(ms.size() >= 10 && ms[9].version == 10 && ms[9].name == "revision_build_provenance");
    CHECK(mg::sha256Hex(std::string(ms[8].sql)) == "e95805643ac5e1fa84f872ae57c22db08a7625cf0ec156a224db388a901f5d63");  // 0009 unchanged
    CHECK(mg::sha256Hex(std::string(ms[7].sql)) == "dad1545f9d839f65723d0edf1b155763f12f165e512f58c20f90c71b82d528fc");  // 0008 unchanged
    CHECK(mg::sha256Hex(std::string(ms[6].sql)) == "708b3f77a1447332efc87de8b4ddcafcc5cd2b22e678e7f8814144ccf152ab9d");  // 0007 unchanged
    CHECK(mg::sha256Hex(std::string(ms[5].sql)) == "a5d761cec59011a211133ec6a5551a8154c3d87288be13fd7195b99c616a0286");  // 0006 unchanged
    CHECK(mg::sha256Hex(std::string(ms[4].sql)) == "8ab533a5f8755f7d0d6354a76bb65df83ea64bbb6218a963d8c1a6dd8be33d19");  // 0005 unchanged
    CHECK(mg::sha256Hex(std::string(ms[2].sql)) == "6f45545a3a5176c0101f5c9083a0e4a8046c6b16442ab16ef5e3b20514184bc9");  // 0003 unchanged
    CHECK(mg::sha256Hex(std::string(ms[1].sql)) == "5aa27547ec9131a28f991029f591281ea94aff7c0631701848e95282fcb34595");  // 0002 unchanged
    CHECK(mg::sha256Hex(std::string(ms[0].sql)) == "6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89");  // 0001 unchanged
    for (const auto& m : ms) {
        const std::string sql(m.sql);
        CHECK(sql.rfind("-- MidiGenesis workspace schema", 0) == 0);
        CHECK(sql.find('\r') == std::string::npos);  // LF-normalised before hashing
        CHECK(mg::sha256Hex(sql) == m.sha256);
        CHECK(sql.find("PRAGMA user_version = " + std::to_string(m.version) + ";") != std::string::npos);
    }
    CHECK(std::string(ms[0].sql).find("PRAGMA application_id = " + std::to_string(kApplicationId) + ";") != std::string::npos);
    const std::string ddl = fullSchemaDdl();
    CHECK(ddl.find("CREATE TABLE provider_budgets (") != std::string::npos && ddl.find("CREATE TABLE provider_attempts (") != std::string::npos);
    CHECK(ddl.find("CREATE TABLE request_journal (") != std::string::npos);  // MG-340
    const auto issues = validateSchema(ddl);
    for (const auto& i : issues) std::fprintf(stderr, "issue %s: %s\n", i.code.c_str(), i.message.c_str());
    CHECK(issues.empty());
    const auto info = parseSchema(ddl);
    {  // 0009: the engine version column is added to revisions, nullable and bounded
        bool engine = false;
        for (const auto& t : info.tables)
            for (const auto& c : t.columns)
                if (t.name == "revisions" && c.name == "engine_version") engine = c.bounded && c.type == "TEXT";
        CHECK(engine);
        CHECK(ddl.find("ALTER TABLE revisions ADD COLUMN engine_version TEXT CHECK (engine_version IS NULL OR length(CAST(engine_version AS BLOB)) BETWEEN 1 AND 64);") != std::string::npos);
    }
    {  // 0006: the ALTER TABLE link column is parsed as a request_journal foreign key into provider_attempts
        bool linked = false;
        for (const auto& t : info.tables)
            for (const auto& c : t.columns)
                if (t.name == "request_journal" && c.name == "provider_attempt_id") linked = c.referencesTable == "provider_attempts" && c.referencesColumn == "id";
        CHECK(linked);
    }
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
    const std::string ddl = fullSchemaDdl();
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
    // MG-485: the provider ledger tables are required and keep their foreign-key indexes.
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE TABLE provider_attempts (", "CREATE TABLE provider_calls (")),
                   "ws.schema.missing_table", "provider_attempts"));
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE INDEX provider_attempts_role ON provider_attempts (role_budget_id);\n", "")),
                   "ws.schema.fk_index", "provider_attempts.role_budget_id"));
    // MG-490: the audit table is required and its result link keeps an index.
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE TABLE provider_audit (", "CREATE TABLE provider_log (")), "ws.schema.missing_table",
                   "provider_audit"));
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE INDEX provider_audit_result ON provider_audit (result_hash);\n", "")),
                   "ws.schema.fk_index", "provider_audit.result_hash"));
    // MG-491: the transcript tables are required; the ciphertext column must stay bounded.
    CHECK(hasIssue(validateSchema(replaced(ddl, "CREATE TABLE provider_transcripts (", "CREATE TABLE transcripts (")),
                   "ws.schema.missing_table", "provider_transcripts"));
    CHECK(hasIssue(validateSchema(replaced(ddl, "    ciphertext         BLOB    NOT NULL CHECK (length(ciphertext) BETWEEN 1 AND 2097152),",
                                           "    ciphertext         BLOB    NOT NULL,")),
                   "ws.schema.unbounded", "provider_transcripts.ciphertext"));
    // A comment or string containing keywords does not confuse the parser.
    CHECK(validateSchema("-- CREATE TABLE nope (x TEXT);\n" + ddl).empty());
    return 0;
}

int checkMigrationPlanning() {
    auto from0 = planMigrations(0);
    CHECK(from0.ok() && from0->size() == 9 && from0->front().version == 1 && from0->back().version == 9);
    auto from1 = planMigrations(1);  // a version-1 workspace upgrades with 0002..0009
    CHECK(from1.ok() && from1->size() == 8 && from1->front().version == 2);
    auto from2 = planMigrations(2);
    CHECK(from2.ok() && from2->size() == 7 && from2->front().version == 3);
    auto from3 = planMigrations(3);  // MG-491
    CHECK(from3.ok() && from3->size() == 6 && from3->front().version == 4);
    auto from4 = planMigrations(4);  // MG-340
    CHECK(from4.ok() && from4->size() == 5 && from4->front().version == 5);
    auto from5 = planMigrations(5);  // MG-340/MG-485 link
    CHECK(from5.ok() && from5->size() == 4 && from5->front().version == 6);
    auto from6 = planMigrations(6);  // MG-546 history lookup indexes
    CHECK(from6.ok() && from6->size() == 3 && from6->front().version == 7);
    auto from7 = planMigrations(7);  // MG-450 prompt history
    CHECK(from7.ok() && from7->size() == 2 && from7->front().version == 8);
    auto from8 = planMigrations(8);  // research mismatch item 8: engine version per revision
    CHECK(from8.ok() && from8->size() == 1 && from8->front().version == 9);
    auto from9 = planMigrations(9);
    CHECK(from9.ok() && from9->empty());
    CHECK(planMigrations(10).error().code == "ws.schema.newer");
    CHECK(planMigrations(-1).error().code == "ws.schema.version");
    CHECK(std::string(kMinSqliteVersion) == "3.37.0");
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_schema_core_check) {
    if (checkShippedSchema()) return 1;
    if (checkNegativeDdl()) return 1;
    if (checkMigrationPlanning()) return 1;
    std::printf("workspace_schema_check: OK\n");
    return 0;
}
