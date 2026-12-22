// MG-319 governance.workspace_schema_oracle, converted to C++ by MG-967 (Round 7 HA, decision D1; was
// test_workspace_schema.py). Executes the workspace schema DDL (src/workspace/schema/0001..0011*.sql, the subject, read
// as text) in Qt's SQLite engine through QSqlDatabase only: no workspace service, schema or migration code is linked or
// included. Every expectation is a hand-written constant or SQL statement of this file (table names, user_version,
// application_id, pinned hashes, negative rows); the negative and seed fixtures come from
// tests/fixtures/workspace/schema. Statements are split by a test-only splitter (checked first on a planted script
// with a quoted and a commented semicolon). Hashes use the test-only sha256 of tests/harness. The pinned migration
// hashes are also looked up as quoted text in src/workspace/schema.cpp (read as text, never compiled in).
// Ids SCH-<n> name line <n> of the old test. Prints `workspace_schema_oracle: OK checks=<n>` only when every check passed.
// Usage: mg_qt_tests workspace_schema_oracle [--root <repo root>]
// Assertion map: specs/967-mg-967-convert-workspace-oracles/evidence/test_workspace_schema.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "report.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QString>
#include <QVariant>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

mgh::Report* R = nullptr;
fs::path gRoot;

const std::vector<std::string> kRequired = {
    "schema_migrations", "workspace", "blobs", "revisions", "revision_parents", "branches", "sessions", "tasks",
    "task_dependencies", "attempts", "candidates", "proposals", "decisions", "events", "checkpoints", "audit",
    "view_preferences", "provider_budgets", "provider_attempts", "provider_audit", "transcript_settings",
    "provider_transcripts"};
const char* const kTs = "2026-11-30T00:00:00.000Z";

std::string lfText(const fs::path& p) {
    std::string s = mgh::readBytes(p);
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') {
            continue;
        }
        out.push_back(s[i]);
    }
    return out;
}

std::string ddl(int n) {
    static const std::map<int, std::string> names = {
        {1, "0001_initial.sql"},           {2, "0002_provider_budget.sql"},
        {3, "0003_provider_audit.sql"},    {4, "0004_provider_transcripts.sql"},
        {5, "0005_request_journal.sql"},   {6, "0006_request_journal_provider_link.sql"},
        {7, "0007_history_indexes.sql"},   {8, "0008_prompt_history.sql"},
        {9, "0009_revision_engine_version.sql"}, {10, "0010_revision_build_provenance.sql"},
        {11, "0011_provider_audit_chain.sql"}, {12, "0012_provider_budget_guards.sql"}};
    return lfText(gRoot / "src" / "workspace" / "schema" / names.at(n));
}

std::string fixture(const std::string& name) { return lfText(gRoot / "tests" / "fixtures" / "workspace" / "schema" / name); }

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return s;
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size())) {
        s.replace(at, from.size(), to);
    }
    return s;
}

// Lines that do not start with "--", joined with LF (the old `"\n".join(x for x in ... if not x.startswith("--"))`).
std::string withoutCommentLines(const std::string& text) {
    std::istringstream in(text);
    std::string line, out;
    bool first = true;
    while (std::getline(in, line)) {
        if (line.rfind("--", 0) == 0) {
            continue;
        }
        if (!first) {
            out.push_back('\n');
        }
        out += line;
        first = false;
    }
    return out;
}

// Test-only statement splitter: semicolons inside '...', "...", -- comments and /* */ comments do not end a statement;
// statements holding only comments and white space are dropped.
std::vector<std::string> splitSql(const std::string& text) {
    std::vector<std::string> out;
    std::string cur;
    bool content = false;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '\'' || c == '"') {
            const size_t end = text.find(c, i + 1);
            const size_t stop = end == std::string::npos ? text.size() : end + 1;
            cur.append(text, i, stop - i);
            content = true;
            i = stop - 1;
        } else if (c == '-' && i + 1 < text.size() && text[i + 1] == '-') {
            const size_t end = text.find('\n', i);
            const size_t stop = end == std::string::npos ? text.size() : end;
            cur.append(text, i, stop - i);
            i = stop - 1;
        } else if (c == '/' && i + 1 < text.size() && text[i + 1] == '*') {
            const size_t end = text.find("*/", i + 2);
            const size_t stop = end == std::string::npos ? text.size() : end + 2;
            cur.append(text, i, stop - i);
            i = stop - 1;
        } else if (c == ';') {
            if (content) {
                out.push_back(cur);
            }
            cur.clear();
            content = false;
        } else {
            cur.push_back(c);
            if (!std::isspace(static_cast<unsigned char>(c))) {
                content = true;
            }
        }
    }
    if (content) {
        out.push_back(cur);
    }
    return out;
}

using Args = std::vector<QVariant>;
using Row = std::vector<QVariant>;

// Empty values stay empty, never NULL (the old sqlite3 binding of "" and b""): Qt binds a null QString/QByteArray as NULL.
QVariant S(const std::string& s) { return QVariant(s.empty() ? QStringLiteral("") : QString::fromStdString(s)); }
QVariant I(long long n) { return QVariant(static_cast<qlonglong>(n)); }
QVariant N() { return QVariant(); }
QVariant B(const std::string& bytes) {
    return QVariant(bytes.empty() ? QByteArray("") : QByteArray(bytes.data(), static_cast<qsizetype>(bytes.size())));
}

// One in-memory SQLite connection of Qt's driver; read back with plain SQL and PRAGMAs.
class Db {
public:
    explicit Db(bool foreignKeys) : name_(QStringLiteral("schema_oracle_%1").arg(++counter_)) {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        db.setDatabaseName(QStringLiteral(":memory:"));
        opened_ = db.open();
        if (foreignKeys) {
            exec("PRAGMA foreign_keys=ON");
        }
    }
    ~Db() {
        {
            QSqlDatabase db = QSqlDatabase::database(name_, false);
            db.close();
        }
        QSqlDatabase::removeDatabase(name_);
    }
    Db(const Db&) = delete;
    Db& operator=(const Db&) = delete;

    bool opened() const { return opened_; }

    // Empty on success, else the engine's message.
    std::string exec(const std::string& sql, const Args& args = {}) {
        QSqlQuery q(QSqlDatabase::database(name_, false));
        bool ok = false;
        if (args.empty()) {
            ok = q.exec(QString::fromStdString(sql));
        } else {
            ok = q.prepare(QString::fromStdString(sql));
            if (ok) {
                for (const auto& a : args) {
                    q.addBindValue(a);
                }
                ok = q.exec();
            }
        }
        return ok ? std::string() : errorText(q);
    }

    // The old executescript("BEGIN;" + text + "COMMIT;"): statements in order, stops at the first error.
    std::string script(const std::string& text) {
        for (const auto& stmt : splitSql("BEGIN;" + text + "\nCOMMIT;")) {
            const std::string e = exec(stmt);
            if (!e.empty()) {
                return e;
            }
        }
        return std::string();
    }

    std::vector<Row> rows(const std::string& sql, const Args& args = {}) {
        std::vector<Row> out;
        QSqlQuery q(QSqlDatabase::database(name_, false));
        q.setForwardOnly(true);
        bool ok = q.prepare(QString::fromStdString(sql));
        for (const auto& a : args) {
            q.addBindValue(a);
        }
        ok = ok && q.exec();
        if (!ok) {
            // A read-back query that fails is a failed check, never an empty (passing) answer.
            R->check(false, "SCH-QUERY", "query failed: " + sql.substr(0, 120) + ": " + errorText(q));
            return out;
        }
        while (q.next()) {
            Row r;
            for (int i = 0; i < q.record().count(); ++i) {
                r.push_back(q.value(i));
            }
            out.push_back(r);
        }
        return out;
    }

    QVariant one(const std::string& sql, const Args& args = {}) {
        const auto r = rows(sql, args);
        return r.empty() || r[0].empty() ? QVariant() : r[0][0];
    }
    long long num(const std::string& sql, const Args& args = {}) { return one(sql, args).toLongLong(); }
    std::string text(const std::string& sql, const Args& args = {}) { return one(sql, args).toString().toStdString(); }
    std::vector<std::string> column(const std::string& sql, int col) {
        std::vector<std::string> out;
        for (const auto& r : rows(sql)) {
            out.push_back(col < static_cast<int>(r.size()) ? r[col].toString().toStdString() : std::string());
        }
        return out;
    }
    std::map<std::string, long long> counts(const std::vector<std::string>& tables) {
        std::map<std::string, long long> out;
        for (const auto& t : tables) {
            out[t] = num("select count(*) from " + t);
        }
        return out;
    }
    std::vector<std::string> userTables() {
        return column("select name from sqlite_master where type = 'table' and name not like 'sqlite_%'", 0);
    }
    bool fkClean() { return rows("PRAGMA foreign_key_check").empty(); }

private:
    static std::string errorText(const QSqlQuery& q) {
        const QSqlError e = q.lastError();
        std::string t = (e.databaseText() + QStringLiteral(" ") + e.driverText()).toStdString();
        return t.empty() || t == " " ? std::string("error") : t;
    }
    static inline int counter_ = 0;
    QString name_;
    bool opened_ = false;
};

void must(const std::string& err, const std::string& what) {
    R->check(err.empty(), "SCH-SETUP", what + ": " + err);  // set-up statement of a test (the old test errored)
}

std::unique_ptr<Db> fresh() {
    auto db = std::make_unique<Db>(true);
    must(db->script(ddl(1) + ddl(2) + ddl(3) + ddl(4)), "fresh schema v1..v4");
    return db;
}

std::unique_ptr<Db> seeded() {
    auto db = fresh();
    must(db->script(fixture("v1_seed.sql")), "seed fixture");
    return db;
}

std::string schemaCpp() { return lfText(gRoot / "src" / "workspace" / "schema.cpp"); }
bool pinned(const std::string& text) { return contains(schemaCpp(), "\"" + mgh::sha256Hex(text) + "\""); }

std::string bdg(int n) { return "bdg_0190163d-8694-739b-aea5-966c26f8ad9" + std::to_string(n); }
std::string pat(int n) { return "pat_0190163d-8694-739b-aea5-966c26f8ad9" + std::to_string(n); }

using Stmt = std::pair<std::string, Args>;

Stmt budgetRow(int n, const std::string& kind = "session", const QVariant& parent = N(), const std::string& label = "s",
               const QVariant& role = N(), long long limit = 0) {
    return {"INSERT INTO provider_budgets VALUES (?, ?, ?, ?, ?, ?, 0, 0, 0, 'USD', ?)",
            {S(bdg(n)), S(kind), parent, S(label), role, I(limit), S(kTs)}};
}

Stmt attemptRow(int n, int session = 1, const std::string& state = "reserved", long long dispatched = 0,
                long long usageKnown = 0, const QVariant& inp = N(), const QVariant& roleBudget = N()) {
    return {"INSERT INTO provider_attempts VALUES (?, ?, ?, 'r', 'prof', 'm', ?, ?, 10, 10, NULL, ?, ?, NULL, NULL, 0, '', ?, ?)",
            {S(pat(n)), S(bdg(session)), roleBudget, S(state), I(dispatched), I(usageKnown), inp, S(kTs), S(kTs)}};
}

const std::string kAtt = "att_00000000-0000-7000-8000-000000000000";

// ------------------------------------------------------------------------------------------------------------ tests
void splitterSelfTest() {
    const auto parts = splitSql("INSERT INTO t VALUES ('a;b'); -- note; here\nSELECT \"x;y\" /* c; d */ FROM t;\n-- end;\n");
    R->check(parts.size() == 2 && contains(parts[0], "'a;b'") && contains(parts[1], "/* c; d */"), "SCH-SPLIT",
             "test-only splitter: quoted and commented semicolons must not split (" + std::to_string(parts.size()) +
                 " statements)");
}

void testSqliteSupportsStrict() {
    Db db(false);
    const std::string v = db.text("select sqlite_version()");
    int a = 0, b = 0, c = 0;
    std::sscanf(v.c_str(), "%d.%d.%d", &a, &b, &c);
    R->check(std::make_tuple(a, b, c) >= std::make_tuple(3, 37, 0), "SCH-092", "SQLite " + v + " lacks STRICT tables");
}

void testTablesVersionsAndIds() {
    auto db = fresh();
    const auto names = db->column("select name from sqlite_master where type='table'", 0);
    std::string missing;
    for (const auto& t : kRequired) {
        if (std::find(names.begin(), names.end(), t) == names.end()) {
            missing += t + " ";
        }
    }
    R->check(missing.empty(), "SCH-097", "missing tables: " + missing);
    R->equal(db->num("PRAGMA user_version"), 4LL, "SCH-098");
    R->equal(db->num("PRAGMA application_id"), 1296520011LL, "SCH-099");
    for (const auto& sql : db->column("select sql from sqlite_master where type='table'", 0)) {
        R->check(contains(upper(sql), "STRICT"), "SCH-101", "not STRICT: " + sql.substr(0, 80));
    }
}

void testEveryForeignKeyIsIndexed() {
    auto db = fresh();
    for (const auto& t : db->column("select name from sqlite_master where type='table'", 0)) {
        std::set<std::string> idxFirst;
        for (const auto& iname : db->column("PRAGMA index_list('" + t + "')", 1)) {
            const auto cols = db->column("PRAGMA index_info('" + iname + "')", 2);
            if (!cols.empty()) {
                idxFirst.insert(cols[0]);
            }
        }
        std::vector<std::pair<long long, std::string>> pk;
        for (const auto& r : db->rows("PRAGMA table_info('" + t + "')")) {
            if (r[5].toLongLong() > 0) {
                pk.push_back({r[5].toLongLong(), r[1].toString().toStdString()});
            }
        }
        std::sort(pk.begin(), pk.end());
        for (const auto& fk : db->rows("PRAGMA foreign_key_list('" + t + "')")) {
            const std::string col = fk[3].toString().toStdString();
            R->check(idxFirst.count(col) > 0 || (!pk.empty() && pk[0].second == col), "SCH-115",
                     t + "." + col + " has no index");
            R->check(fk[6].toString() == QStringLiteral("RESTRICT"), "SCH-116",
                     t + "." + col + " must be ON DELETE RESTRICT");
        }
    }
}

void testSeedIsValid() {
    auto db = seeded();
    R->check(db->fkClean(), "SCH-120", "foreign_key_check not empty after the seed");
    R->equal(db->text("PRAGMA integrity_check"), std::string("ok"), "SCH-121");
    R->equal(db->num("select count(*) from revisions"), 2LL, "SCH-122");
}

void testNegativeCasesFail() {
    // '-- case: <name> | <expected error substring>' followed by statements until the next case.
    const std::string text = fixture("v1_negative.sql");
    std::vector<std::tuple<std::string, std::string, std::string>> cases;
    const std::regex head("(^|\n)-- case: ");
    std::vector<size_t> starts;
    for (std::sregex_iterator it(text.begin(), text.end(), head), end; it != end; ++it) {
        starts.push_back(static_cast<size_t>(it->position() + it->length()));
    }
    for (size_t k = 0; k < starts.size(); ++k) {
        const size_t stop = k + 1 < starts.size() ? text.rfind("-- case: ", starts[k + 1] - 1) : text.size();
        const std::string block = text.substr(starts[k], stop - starts[k]);
        const size_t nl = block.find('\n');
        const std::string h = block.substr(0, nl);
        const std::string body = nl == std::string::npos ? std::string() : block.substr(nl + 1);
        const size_t bar = h.find('|');
        auto strip = [](std::string s) {
            const auto b = s.find_first_not_of(" \t\r\n");
            const auto e = s.find_last_not_of(" \t\r\n");
            return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
        };
        cases.emplace_back(strip(h.substr(0, bar)), bar == std::string::npos ? std::string() : strip(h.substr(bar + 1)),
                           strip(body));
    }
    R->check(cases.size() >= 12, "SCH-126", "only " + std::to_string(cases.size()) + " negative cases");
    for (const auto& [name, expect, body] : cases) {
        auto db = seeded();
        const std::string err = db->script(body);
        R->check(!err.empty(), "SCH-130", "negative case " + name + " did not fail");
        R->check(contains(lower(err), lower(expect)), "SCH-132", name + ": expected '" + expect + "' in '" + err + "'");
    }
}

void testMigrationFixtures() {
    {
        Db con(false);
        R->equal(con.num("PRAGMA user_version"), 0LL, "SCH-137");
        must(con.script(ddl(1)), "v1 on an empty database");
        R->equal(con.num("PRAGMA user_version"), 1LL, "SCH-139");
        R->check(!con.script(ddl(1)).empty(), "SCH-141", "re-applying 0001 was not refused");
        con.exec("ROLLBACK");
        R->equal(con.num("PRAGMA user_version"), 1LL, "SCH-144");
    }
    {
        const std::string broken = ddl(1) + "\nCREATE TABLE broken (x TEXT) STRICT; INSERT INTO broken VALUES (1, 2);\n";
        Db con2(false);
        R->check(!con2.script(broken).empty(), "SCH-148", "the broken migration did not fail");
        con2.exec("ROLLBACK");
        R->equal(con2.num("select count(*) from sqlite_master"), 0LL, "SCH-152");
        R->equal(con2.num("PRAGMA user_version"), 0LL, "SCH-153");
    }
}

void testMigration0005() {
    const std::string d5 = ddl(5);
    R->check(pinned(d5), "SCH-157", "0005_request_journal.sql changed: add a new migration instead of editing a released one");
    R->check(!contains(d5, "PRAGMA foreign_keys"), "SCH-159", "0005 sets PRAGMA foreign_keys");
    R->check(!contains(d5, "application_id"), "SCH-160", "0005 sets application_id");
    auto con = seeded();
    must(con->script(d5), "0005");
    R->equal(con->num("PRAGMA user_version"), 5LL, "SCH-163");
    R->check(contains(upper(con->text("select sql from sqlite_master where name='request_journal'")), "STRICT"),
             "SCH-165", "request_journal is not STRICT");
    const auto idx = con->column("PRAGMA index_list('request_journal')", 1);
    R->check(std::find(idx.begin(), idx.end(), "request_journal_retry") != idx.end(), "SCH-167",
             "request_journal_retry index missing");
    for (const auto& fk : con->rows("PRAGMA foreign_key_list('request_journal')")) {
        R->check(fk[2].toString() == QStringLiteral("attempts") && fk[6].toString() == QStringLiteral("RESTRICT"),
                 "SCH-169", "request_journal foreign key " + fk[2].toString().toStdString() + " " +
                                fk[6].toString().toStdString());
    }
    const std::string task = con->text("select id from tasks limit 1");
    must(con->exec("insert into attempts (id, task_id, dispatch_state, reserved_budget_micros, usage_known, created_at, "
                   "updated_at) values (?, ?, 'intent', 10, 0, ?, ?)",
                   {S(kAtt), S(task), S(kTs), S(kTs)}),
         "attempt row");
    must(con->exec("insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values "
                   "(?, 1, ?, ?, ?)",
                   {S(kAtt), S(std::string(64, 'a')), S(kTs), S(kTs)}),
         "journal row");
    R->equal(con->text("select response_state from request_journal"), std::string("none"), "SCH-178");
    const std::vector<std::tuple<std::string, std::string, Args>> bad = {
        {"digest",
         "insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values (?, 1, 'XYZ', ?, ?)",
         {S(kAtt), S(kTs), S(kTs)}},
        {"orphan",
         "insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values ('att_missing', "
         "1, ?, ?, ?)",
         {S(std::string(64, 'b')), S(kTs), S(kTs)}},
        {"self-retry", "update request_journal set retry_of = attempt_id", {}},
        {"state", "update request_journal set response_state = 'partial'", {}},
        {"resolution", "update request_journal set resolution = 'maybe'", {}},
        {"billable", "update request_journal set billable = 2", {}}};
    for (const auto& [name, stmt, args] : bad) {
        R->check(!con->exec(stmt, args).empty(), "SCH-189", "0005 bad case " + name + " accepted");
    }
    R->check(con->fkClean(), "SCH-191", "foreign_key_check not empty after 0005");
}

void testMigration0006() {
    const std::string d5 = ddl(5), d6 = ddl(6);
    R->check(pinned(d6), "SCH-196",
             "0006_request_journal_provider_link.sql changed: add a new migration instead of editing a released one");
    R->check(!contains(d6, "PRAGMA foreign_keys"), "SCH-198", "0006 sets PRAGMA foreign_keys");
    auto con = seeded();
    must(con->script(d5 + d6), "0005+0006");
    R->equal(con->num("PRAGMA user_version"), 6LL, "SCH-201");
    bool link = false;
    for (const auto& fk : con->rows("PRAGMA foreign_key_list('request_journal')")) {
        link = link || (fk[3].toString() == QStringLiteral("provider_attempt_id") &&
                        fk[2].toString() == QStringLiteral("provider_attempts") &&
                        fk[6].toString() == QStringLiteral("RESTRICT"));
    }
    R->check(link, "SCH-203", "request_journal.provider_attempt_id -> provider_attempts RESTRICT missing");
    long long unique = -1;
    for (const auto& r : con->rows("PRAGMA index_list('request_journal')")) {
        if (r[1].toString() == QStringLiteral("request_journal_provider_attempt")) {
            unique = r[2].toLongLong();
        }
    }
    R->equal(unique, 1LL, "SCH-205");
    const std::string task = con->text("select id from tasks limit 1");
    must(con->exec("insert into attempts (id, task_id, dispatch_state, reserved_budget_micros, usage_known, created_at, "
                   "updated_at) values (?, ?, 'intent', 0, 0, ?, ?)",
                   {S(kAtt), S(task), S(kTs), S(kTs)}),
         "attempt row");
    must(con->exec("insert into request_journal (attempt_id, billable, request_digest, created_at, updated_at) values "
                   "(?, 1, ?, ?, ?)",
                   {S(kAtt), S(std::string(64, 'a')), S(kTs), S(kTs)}),
         "journal row");
    const auto pa = con->rows("select provider_attempt_id from request_journal");
    R->check(!pa.empty() && pa[0][0].isNull(), "SCH-213", "provider_attempt_id is not NULL");
    R->check(!con->exec("update request_journal set provider_attempt_id = 'pat_missing'").empty(), "SCH-214",
             "orphan provider_attempt_id accepted");
    R->check(con->fkClean(), "SCH-216", "foreign_key_check not empty after 0006");
}

void testMigration0007() {
    const std::string d5 = ddl(5), d6 = ddl(6), d7 = ddl(7);
    R->check(pinned(d7), "SCH-224", "0007_history_indexes.sql changed: add a new migration instead of editing a released one");
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "ALTER ", "VACUUM"}) {
        R->check(!contains(replaceAll(upper(d7), "-- ", "#"), word), "SCH-227",
                 std::string("0007 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(d5 + d6), "0005+0006");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    must(con->script(d7), "0007");
    R->equal(con->num("PRAGMA user_version"), 7LL, "SCH-233");
    R->check(con->counts(tables) == before, "SCH-234", "row counts changed by 0007");
    const std::vector<std::pair<std::string, std::string>> plans = {
        {"SELECT id FROM checkpoints WHERE branch_id = ? ORDER BY created_at DESC, rowid DESC LIMIT 1",
         "checkpoints_branch_created"},
        {"SELECT payload FROM events WHERE kind = ? ORDER BY seq DESC LIMIT 1", "events_kind"},
        {"SELECT id FROM proposals WHERE status = ? ORDER BY rowid LIMIT ?", "proposals_status"},
        {"SELECT id FROM decisions ORDER BY created_at DESC, rowid DESC LIMIT ?", "decisions_created"}};
    for (const auto& [sql, index] : plans) {
        Args args(static_cast<size_t>(std::count(sql.begin(), sql.end(), '?')), S("x"));
        std::string detail;
        for (const auto& r : con->rows("EXPLAIN QUERY PLAN " + sql, args)) {
            detail += (detail.empty() ? "" : " | ") + r[3].toString().toStdString();
        }
        R->check(contains(detail, index), "SCH-243", sql + ": " + detail);
        R->check(!contains(detail, "TEMP B-TREE"), "SCH-244", sql + ": " + detail);
    }
    R->check(con->fkClean(), "SCH-245", "foreign_key_check not empty after 0007");
}

void testMigration0008() {
    const std::string d8 = ddl(8);
    R->check(pinned(d8), "SCH-252", "0008_prompt_history.sql changed: add a new migration instead of editing a released one");
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "ALTER ", "VACUUM"}) {
        R->check(!contains(replaceAll(upper(withoutCommentLines(d8)), "ON DELETE", ""), word), "SCH-255",
                 std::string("0008 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(ddl(5) + ddl(6) + ddl(7)), "0005..0007");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    must(con->script(d8), "0008");
    R->equal(con->num("PRAGMA user_version"), 8LL, "SCH-261");
    R->check(con->counts(tables) == before, "SCH-262", "row counts changed by 0008");
    const std::string branch = con->text("select id from branches limit 1");
    const std::string revision = con->text("select id from revisions limit 1");
    const std::string ins = "INSERT INTO prompt_history (branch_id, revision_id, source, prompt_text, brief_json, "
                            "created_at, erased_at) VALUES (?, ?, ?, ?, ?, ?, ?)";
    must(con->exec(ins, {S(branch), S(revision), S("plan"), S("warm ballad"), S("{}"), S(kTs), N()}), "prompt row 1");
    must(con->exec(ins, {S(branch), S(revision), S("quick_start"), S(""), S(""), S(kTs), S(kTs)}), "prompt row 2");
    const std::vector<Args> bad = {
        {S(branch), S(revision), S("agent"), S("x"), S("{}"), S(kTs), N()},                    // unknown source
        {S(branch), S(revision), S("plan"), S("x"), S("{}"), S(kTs), S(kTs)},                  // erased but text kept
        {S("brn_missing"), S(revision), S("plan"), S("x"), S("{}"), S(kTs), N()},              // missing branch
        {S(branch), S(revision), S("plan"), S(std::string(16385, 'x')), S("{}"), S(kTs), N()}  // text over 16 KiB
    };
    for (const auto& row : bad) {
        R->check(!con->exec(ins, row).empty(), "SCH-272", "a bad prompt_history row was accepted");
    }
    R->equal(con->num("select count(*) from prompt_history"), 2LL, "SCH-274");
    R->check(con->fkClean(), "SCH-275", "foreign_key_check not empty after 0008");
}

void testMigration0010() {
    const std::string d10 = ddl(10);
    R->check(pinned(d10), "SCH-282",
             "0010_revision_build_provenance.sql changed: add a new migration instead of editing a released one");
    const std::string body = upper(withoutCommentLines(d10));
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"}) {
        R->check(!contains(body, word), "SCH-286", std::string("0010 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(ddl(5) + ddl(6) + ddl(7) + ddl(8) + ddl(9)), "0005..0009");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    const auto rowsBefore = con->rows("select * from revisions order by sequence");
    must(con->script(d10), "0010");
    R->equal(con->num("PRAGMA user_version"), 10LL, "SCH-293");
    R->check(con->counts(tables) == before, "SCH-294", "row counts changed by 0010");
    auto rowsAfter = con->rows("select * from revisions order by sequence");
    for (auto& r : rowsAfter) {
        r.resize(r.size() >= 3 ? r.size() - 3 : 0);
    }
    R->check(rowsAfter == rowsBefore, "SCH-295", "existing revision rows changed by 0010");
    R->equal(con->num("select count(*) from revisions where build_compiler = 'unknown' and build_fp_mode = 'unknown' "
                      "and build_type = 'unknown'"),
             static_cast<long long>(rowsBefore.size()), "SCH-296");
    const std::string rid = con->text("select id from revisions order by sequence limit 1");
    must(con->exec("update revisions set build_compiler = ?, build_fp_mode = ?, build_type = ? where id = ?",
                   {S("MSVC 19.50.35717.0"), S("precise"), S("Release"), S(rid)}),
         "provenance update");
    for (const char* col : {"build_compiler", "build_fp_mode", "build_type"}) {
        for (const QVariant& bad : {S(""), S(std::string(65, 'e')), N()}) {
            R->check(!con->exec(std::string("update revisions set ") + col + " = ? where id = ?", {bad, S(rid)}).empty(),
                     "SCH-303", std::string("bad ") + col + " accepted");
        }
    }
    const auto r = con->rows("select build_compiler, build_fp_mode, build_type from revisions where id = ?", {S(rid)});
    R->check(!r.empty() && r[0][0].toString() == QStringLiteral("MSVC 19.50.35717.0") &&
                 r[0][1].toString() == QStringLiteral("precise") && r[0][2].toString() == QStringLiteral("Release"),
             "SCH-305", "provenance values not kept");
    R->check(con->fkClean(), "SCH-307", "foreign_key_check not empty after 0010");
}

// MG-1718: 0011 adds the provider audit chain columns; additive, existing audit rows keep NULL (unchained).
void testMigration0011() {
    const std::string d11 = ddl(11);
    R->check(pinned(d11), "SCH-400",
             "0011_provider_audit_chain.sql changed: add a new migration instead of editing a released one");
    const std::string body = upper(withoutCommentLines(d11));
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"}) {
        R->check(!contains(body, word), "SCH-401", std::string("0011 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(ddl(5) + ddl(6) + ddl(7) + ddl(8) + ddl(9) + ddl(10)), "0005..0010");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    must(con->script(d11), "0011");
    R->equal(con->num("PRAGMA user_version"), 11LL, "SCH-402");
    R->check(con->counts(tables) == before, "SCH-403", "row counts changed by 0011");
    R->equal(con->num("select count(*) from provider_audit where chain_hash is not null or link_hash is not null"), 0LL, "SCH-404");
    R->check(con->fkClean(), "SCH-405", "foreign_key_check not empty after 0011");
}

// MG-2529: 0012 adds the budget guard columns; additive, existing budget and attempt rows keep NULL (the MG-485 route).
void testMigration0012() {
    const std::string d12 = ddl(12);
    R->check(pinned(d12), "SCH-410",
             "0012_provider_budget_guards.sql changed: add a new migration instead of editing a released one");
    const std::string body = upper(withoutCommentLines(d12));
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"}) {
        R->check(!contains(body, word), "SCH-411", std::string("0012 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(ddl(5) + ddl(6) + ddl(7) + ddl(8) + ddl(9) + ddl(10) + ddl(11)), "0005..0011");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    must(con->script(d12), "0012");
    R->equal(con->num("PRAGMA user_version"), 12LL, "SCH-412");
    R->check(con->counts(tables) == before, "SCH-413", "row counts changed by 0012");
    R->equal(con->num("select count(*) from provider_budgets where max_call_cost_micros is not null or breaker_threshold is not null"), 0LL,
             "SCH-414");
    R->equal(con->num("select count(*) from provider_attempts where retained_context_tokens is not null"), 0LL, "SCH-415");
    R->check(con->fkClean(), "SCH-416", "foreign_key_check not empty after 0012");
}

void testMigration0009() {
    const std::string d9 = ddl(9);
    R->check(pinned(d9), "SCH-314",
             "0009_revision_engine_version.sql changed: add a new migration instead of editing a released one");
    const std::string body = upper(withoutCommentLines(d9));
    for (const char* word : {"DROP ", "DELETE ", "UPDATE ", "CREATE ", "VACUUM"}) {
        R->check(!contains(body, word), "SCH-318", std::string("0009 must be additive (") + word + ")");
    }
    auto con = seeded();
    must(con->script(ddl(5) + ddl(6) + ddl(7) + ddl(8)), "0005..0008");
    const auto tables = con->userTables();
    const auto before = con->counts(tables);
    const auto rowsBefore = con->rows("select * from revisions order by sequence");
    must(con->script(d9), "0009");
    R->equal(con->num("PRAGMA user_version"), 9LL, "SCH-325");
    R->check(con->counts(tables) == before, "SCH-326", "row counts changed by 0009");
    auto rowsAfter = con->rows("select * from revisions order by sequence");
    for (auto& r : rowsAfter) {
        r.resize(r.empty() ? 0 : r.size() - 1);
    }
    R->check(rowsAfter == rowsBefore, "SCH-327", "existing revision rows changed by 0009");
    R->equal(con->num("select count(*) from revisions where engine_version is not null"), 0LL, "SCH-328");
    const std::string rid = con->text("select id from revisions order by sequence limit 1");
    must(con->exec("update revisions set engine_version = ? where id = ?", {S("midigenesis 1.0.0"), S(rid)}),
         "engine version update");
    for (const QVariant& bad : {S(""), S(std::string(65, 'e'))}) {
        R->check(!con->exec("update revisions set engine_version = ? where id = ?", {bad, S(rid)}).empty(), "SCH-332",
                 "bad engine_version accepted");
    }
    R->equal(con->text("select engine_version from revisions where id = ?", {S(rid)}), std::string("midigenesis 1.0.0"),
             "SCH-334");
    R->check(con->fkClean(), "SCH-335", "foreign_key_check not empty after 0009");
}

void testPinnedHashMatches() {
    const std::string cpp = schemaCpp();
    const std::string d1 = mgh::sha256Hex(ddl(1));
    R->equal(d1, std::string("6706ef98b7844d57cd31a75254febf5a2344b06051caeb210bef46cede570e89"), "SCH-339");
    R->check(contains(cpp, "\"" + d1 + "\""), "SCH-341",
             "0001_initial.sql changed: add a new migration instead of editing a released one");
    R->check(contains(cpp, "\"" + mgh::sha256Hex(ddl(4)) + "\""), "SCH-344",
             "0004_provider_transcripts.sql changed: add a new migration instead of editing a released one");
    const std::string d3 = mgh::sha256Hex(ddl(3));
    R->equal(d3, std::string("6f45545a3a5176c0101f5c9083a0e4a8046c6b16442ab16ef5e3b20514184bc9"), "SCH-347");
    R->check(contains(cpp, "\"" + d3 + "\""), "SCH-348",
             "0003_provider_audit.sql changed: add a new migration instead of editing a released one");
    const std::string d2 = mgh::sha256Hex(ddl(2));
    R->equal(d2, std::string("5aa27547ec9131a28f991029f591281ea94aff7c0631701848e95282fcb34595"), "SCH-351");
    R->check(contains(cpp, "\"" + d2 + "\""), "SCH-352",
             "0002_provider_budget.sql changed: add a new migration instead of editing a released one");
}

void testV1UpgradesToV2() {
    Db con(true);
    must(con.script(ddl(1)), "v1");
    must(con.script(fixture("v1_seed.sql")), "seed fixture");
    R->equal(con.num("PRAGMA user_version"), 1LL, "SCH-360");
    must(con.script(ddl(2)), "v2");
    R->equal(con.num("PRAGMA user_version"), 2LL, "SCH-362");
    R->equal(con.num("select count(*) from revisions"), 2LL, "SCH-363");
    R->check(con.fkClean(), "SCH-364", "foreign_key_check not empty after v2");
}

void testV2UpgradesToV3() {
    Db con(true);
    must(con.script(ddl(1) + ddl(2)), "v1+v2");
    R->equal(con.num("PRAGMA user_version"), 2LL, "SCH-370");
    must(con.script(ddl(3)), "v3");
    R->equal(con.num("PRAGMA user_version"), 3LL, "SCH-372");
    must(con.script(ddl(4)), "v4");
    R->equal(con.num("PRAGMA user_version"), 4LL, "SCH-374");
}

void testTranscriptConstraints() {
    auto con = fresh();
    const std::string h(64, 'a');
    must(con->exec("INSERT INTO provider_audit (session_label, role, provider_profile, provider_name, provider_kind, mock, "
                   "model, request_id, schema_hash, request_hash, response_hash, tools, stop_reason, outcome, failure_kind, "
                   "failure_code, http_status, usage_known, created_at) VALUES ('s', 'r', 'p', 'm', 'offline', 1, 'm', '', "
                   "?, ?, ?, '[]', '', 'completed', '', '', 0, 0, ?)",
                   {S(h), S(h), S(h), S(kTs)}),
         "audit row");
    const std::string later = "2026-12-30T00:00:00.000Z";
    const std::string ins = "INSERT INTO provider_transcripts (audit_seq, scheme, ciphertext, ciphertext_sha256, "
                            "plaintext_bytes, created_at, expires_at) VALUES (?, ?, ?, ?, ?, ?, ?)";
    must(con->exec(ins, {I(1), S("dpapi-user-v1"), B(std::string("\x01\x02", 2)), S(h), I(10), S(kTs), S(later)}),
         "transcript row");
    const std::vector<std::pair<std::string, Args>> bad = {
        {"second transcript for one audit row", {I(1), S("dpapi-user-v1"), B("\x01"), S(h), I(1), S(kTs), S(later)}},
        {"orphan audit row", {I(9), S("dpapi-user-v1"), B("\x01"), S(h), I(1), S(kTs), S(later)}},
        {"unknown scheme", {I(1), S("plain"), B("\x01"), S(h), I(1), S(kTs), S(later)}},
        {"empty ciphertext", {I(1), S("dpapi-user-v1"), B(""), S(h), I(1), S(kTs), S(later)}},
        {"expiry not after creation", {I(1), S("dpapi-user-v1"), B("\x01"), S(h), I(1), S(kTs), S(kTs)}},
        {"plaintext too large", {I(1), S("dpapi-user-v1"), B("\x01"), S(h), I(1048577), S(kTs), S(later)}}};
    for (const auto& [name, row] : bad) {
        R->check(!con->exec(ins, row).empty(), "SCH-396", "transcript case accepted: " + name);
    }
    for (long long days : {0LL, 366LL}) {
        R->check(!con->exec("INSERT INTO transcript_settings VALUES (1, 1, ?, ?)", {I(days), S(kTs)}).empty(), "SCH-399",
                 "retention days " + std::to_string(days) + " accepted");
    }
    must(con->exec("INSERT INTO transcript_settings VALUES (1, 0, 30, ?)", {S(kTs)}), "settings row");
    R->check(!con->exec("INSERT INTO transcript_settings VALUES (2, 0, 30, ?)", {S(kTs)}).empty(), "SCH-402",
             "a second transcript_settings row was accepted");
    R->check(!con->exec("DELETE FROM provider_audit WHERE seq = 1").empty(), "SCH-404",
             "an audit row with a transcript was deleted");
}

void testProviderAuditConstraints() {
    auto con = seeded();
    const std::string blob = con->text("SELECT hash FROM blobs LIMIT 1");
    const std::string rev = con->text("SELECT id FROM revisions LIMIT 1");
    const std::string h(64, 'a');
    const std::vector<std::string> cols = {
        "session_label", "role", "provider_profile", "provider_name", "provider_kind", "mock", "model", "request_id",
        "schema_hash", "request_hash", "response_hash", "tools", "stop_reason", "outcome", "failure_kind",
        "failure_code", "http_status", "usage_known", "input_tokens", "output_tokens", "result_hash", "revision_id",
        "created_at", "linked_at"};
    using Fields = std::map<std::string, QVariant>;
    auto row = [&](const Fields& kw) {
        Fields base = {{"session_label", S("s")}, {"role", S("r")}, {"provider_profile", S("p")},
                       {"provider_name", S("mock")}, {"provider_kind", S("offline")}, {"mock", I(1)},
                       {"model", S("m")}, {"request_id", S("")}, {"schema_hash", S(h)}, {"request_hash", S(h)},
                       {"response_hash", S(h)}, {"tools", S("[]")}, {"stop_reason", S("")}, {"outcome", S("completed")},
                       {"failure_kind", S("")}, {"failure_code", S("")}, {"http_status", I(0)}, {"usage_known", I(0)},
                       {"input_tokens", N()}, {"output_tokens", N()}, {"result_hash", N()}, {"revision_id", N()},
                       {"created_at", S(kTs)}, {"linked_at", N()}};
        for (const auto& [k, v] : kw) {
            base[k] = v;
        }
        return base;
    };
    auto insert = [&](const Fields& r) {
        std::string names, marks;
        Args args;
        for (const auto& c : cols) {
            names += (names.empty() ? "" : ", ") + c;
            marks += marks.empty() ? "?" : ", ?";
            args.push_back(r.at(c));
        }
        return con->exec("INSERT INTO provider_audit (" + names + ") VALUES (" + marks + ")", args);
    };
    must(insert(row({})), "audit row 1");
    must(insert(row({{"result_hash", S(blob)}, {"revision_id", S(rev)}, {"linked_at", S(kTs)}})), "audit row 2");
    must(insert(row({{"outcome", S("refused")}, {"response_hash", N()}, {"failure_code", S("budget.persistent_refused")}})),
         "audit row 3");
    const std::vector<std::pair<std::string, Fields>> bad = {
        {"completed without response", row({{"response_hash", N()}})},
        {"failed with response", row({{"outcome", S("failed")}})},
        {"bad outcome", row({{"outcome", S("sent")}})},
        {"link without time", row({{"result_hash", S(blob)}})},
        {"revision without result", row({{"revision_id", S(rev)}})},
        {"orphan result", row({{"result_hash", S(std::string(64, 'b'))}, {"linked_at", S(kTs)}})},
        {"uppercase hash", row({{"request_hash", S(std::string(64, 'A'))}})},
        {"usage without flag", row({{"input_tokens", I(3)}})},
        {"status out of range", row({{"http_status", I(1000)}})}};
    for (const auto& [name, r] : bad) {
        R->check(!insert(r).empty(), "SCH-443", "provider_audit case accepted: " + name);
    }
    R->check(!con->exec("DELETE FROM blobs WHERE hash = ?", {S(blob)}).empty(), "SCH-445",
             "a linked result blob was deleted");
}

void testProviderBudgetConstraints() {
    auto run = [](Db& con, const std::vector<Stmt>& stmts) {
        con.exec("BEGIN");
        for (const auto& [sql, args] : stmts) {
            const std::string e = con.exec(sql, args);
            if (!e.empty()) {
                con.exec("ROLLBACK");
                return e;
            }
        }
        const std::string e = con.exec("COMMIT");
        if (!e.empty()) {
            con.exec("ROLLBACK");
        }
        return e;
    };
    auto con = fresh();
    must(run(*con, {budgetRow(1), budgetRow(2, "role", S(bdg(1)), "s", S("arranger"), 3), attemptRow(1),
                    attemptRow(2, 1, "completed", 1, 1, I(5), S(bdg(2)))}),
         "budget rows");
    R->check(con->fkClean(), "SCH-462", "foreign_key_check not empty after the budget rows");
    const std::vector<std::pair<std::string, std::vector<Stmt>>> bad = {
        {"duplicate session label", {budgetRow(3)}},
        {"duplicate role budget", {budgetRow(3, "role", S(bdg(1)), "s", S("arranger"))}},
        {"role without parent", {budgetRow(3, "role", N(), "s", S("x"))}},
        {"session with role", {budgetRow(3, "session", N(), "t", S("x"))}},
        {"negative limit", {budgetRow(3, "session", N(), "u", N(), -1)}},
        {"orphan attempt", {attemptRow(3, 9)}},
        {"bad state", {attemptRow(3, 1, "sent")}},
        {"dispatched flag", {attemptRow(3, 1, "dispatched", 0)}},
        {"usage without flag", {attemptRow(3, 1, "reserved", 0, 0, I(7))}},
        {"bad prefix",
         {{"INSERT INTO provider_budgets VALUES (?, 'session', NULL, 'v', NULL, 0, 0, 0, 0, 'USD', ?)",
           {S("brn_0190163d-8694-739b-aea5-966c26f8ad91"), S(kTs)}}}}};
    for (const auto& [name, stmts] : bad) {
        R->check(!run(*con, stmts).empty(), "SCH-478", "budget case accepted: " + name);
    }
    R->check(!con->exec("DELETE FROM provider_budgets WHERE id = ?", {S(bdg(1))}).empty(), "SCH-480",
             "a budget with attempts was deleted");
}

fs::path defaultRoot() {
    const fs::path fromSource = fs::path(__FILE__).parent_path().parent_path().parent_path();
    if (fs::exists(fromSource / "src" / "workspace" / "schema")) {
        return fromSource;
    }
    return fs::current_path();
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_schema_oracle, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    gRoot = defaultRoot();
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--root") {
            gRoot = argv[i + 1];
        }
    }
    mgh::Report report("workspace_schema_oracle");
    R = &report;
    {
        Db probe(false);
        if (!report.check(probe.opened(), "SCH-OPEN", "Qt's QSQLITE driver did not open an in-memory database")) {
            return report.finish();
        }
    }
    try {
        splitterSelfTest();
        testSqliteSupportsStrict();
        testTablesVersionsAndIds();
        testEveryForeignKeyIsIndexed();
        testSeedIsValid();
        testNegativeCasesFail();
        testMigrationFixtures();
        testMigration0005();
        testMigration0006();
        testMigration0007();
        testMigration0008();
        testMigration0010();
        testMigration0011();
        testMigration0012();
        testMigration0009();
        testPinnedHashMatches();
        testV1UpgradesToV2();
        testV2UpgradesToV3();
        testTranscriptConstraints();
        testProviderAuditConstraints();
        testProviderBudgetConstraints();
    } catch (const std::exception& e) {
        report.check(false, "SCH-EXCEPTION", e.what());
    }
    return report.finish();
}
