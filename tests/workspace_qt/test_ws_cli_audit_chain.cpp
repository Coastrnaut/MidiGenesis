// MG-1718: the provider audit hash chain on real workspace files, checked by `midigenesis_ws validate` (in-process
// through mg::wscli::run). Rows are written through the normal audit path, then edited, deleted, swapped or relinked
// directly in workspace.sqlite (raw SQL, as an outside tool would). Oracles: validate's exit code, its --json
// auditChain object and problems, its text line, and the database file's SHA-256 before and after (validate never
// writes). Planted negative: the store's own integrity check, which ignores the chain, finds nothing wrong with the
// edited row, so only the chain catches it. The in-memory store computes the same chain values as SQLite.
// Contract: specs/1718-mg-1718-mgl-plan-and-diagnostics-operator-measure/contracts/audit-chain.md.
// MG-4643: the build record of a row (MG-2609) is the witness that the row was there with a chain value; emptied chains and
// removed rows are broken, songs from before both and songs without exchange records stay without a problem.
// Contract: specs/4643-mg-4643-audit-chain-null-and-last-row/contracts/audit-chain-witness.md.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <sstream>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/json.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

using namespace mg::ws;

namespace {
std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

Out runCli(std::vector<std::string> args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}

ProviderAuditRecord row(int i) {
    ProviderAuditRecord e;
    e.sessionLabel = "song";
    e.role = "arranger";
    e.providerProfile = "prof_local";
    e.providerName = "mock:fixed";
    e.providerKind = "mock";
    e.mock = true;
    e.model = "local-model";
    e.requestId = "req-" + std::to_string(i);
    e.schemaHash = std::string(64, 'a');
    e.requestHash = std::string(63, 'b') + static_cast<char>('0' + i);
    e.responseHash = std::string(64, 'c');
    e.tools = {"score_summary", "harmony_cadence"};
    e.stopReason = "end_turn";
    e.outcome = AuditOutcome::Completed;
    e.httpStatus = 200;
    e.usageKnown = true;
    e.inputTokens = 10 + i;
    e.outputTokens = 100 + i;
    e.createdAt = UtcTime{1765000000000 + i * 1000};
    return e;
}

struct Fixture {
    std::string scoreHash;
    RevisionId revision;
};

// A workspace with `rows` audit rows written through ProviderAuditLog (the normal path).
Fixture buildWorkspace(const QString& dir, int rows) {
    Fixture f;
    auto opened = openWorkspaceDirectory(u8(dir), "test-audit-chain");
    if (!opened.ok() || opened->readOnly) return f;
    auto svc = WorkspaceService::create(*opened->store, "Audit song");
    if (!svc.ok()) return f;
    auto snap = svc->snapshot("main");
    if (snap.ok()) {
        f.scoreHash = snap->revision.scoreHash;
        f.revision = snap->revision.id;
    }
    ProviderAuditLog log(*opened->store);
    for (int i = 1; i <= rows; ++i) (void)log.append(row(i));
    return f;
}

bool linkRow(const QString& dir, std::int64_t seq, const Fixture& f) {
    auto opened = openWorkspaceDirectory(u8(dir), "test-audit-chain");
    if (!opened.ok() || opened->readOnly) return false;
    ProviderAuditLog log(*opened->store);
    return log.link(seq, ResultLink{f.scoreHash, std::nullopt, f.revision}).ok();
}

bool appendRow(const QString& dir, int i) {
    auto opened = openWorkspaceDirectory(u8(dir), "test-audit-chain");
    if (!opened.ok() || opened->readOnly) return false;
    ProviderAuditLog log(*opened->store);
    return log.append(row(i)).ok();
}

// Raw SQL on <dir>/workspace.sqlite, the way an outside tool would edit it.
bool sql(const QString& dir, const QStringList& statements) {
    static std::atomic<int> n{0};
    const QString name = QStringLiteral("audit_chain_edit_%1").arg(n++);
    bool ok = true;
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(QDir(dir).filePath(QString::fromUtf8(kDatabaseFileName)));
        ok = db.open();
        if (ok) {
            for (const auto& s : statements) {
                QSqlQuery q(db);
                if (!q.exec(s)) {
                    qWarning() << s << q.lastError().text();
                    ok = false;
                }
            }
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(name);
    return ok;
}

bool copyWorkspace(const QString& from, const QString& to) {
    QDir().mkpath(to);
    for (const auto& name : QDir(from).entryList(QDir::Files)) {
        if (name.endsWith(QStringLiteral(".lock"))) continue;
        if (!QFile::copy(QDir(from).filePath(name), QDir(to).filePath(name))) return false;
    }
    return true;
}

struct Verdict {
    int code = -1;
    std::string status, reason;
    std::int64_t brokenAt = 0, chained = -1, unchained = -1;
    bool problemNamed = false;
    bool unchangedFile = false;
};

Verdict validate(const QString& dir) {
    const QString db = QDir(dir).filePath(QString::fromUtf8(kDatabaseFileName));
    const QByteArray before = fileHash(db);
    const Out r = runCli({"validate", u8(dir), "--json"});
    Verdict v;
    v.code = r.code;
    v.unchangedFile = fileHash(db) == before;
    const mg::Json j = r.json();
    if (!j.isObject() || !j.contains("auditChain")) return v;
    const mg::Json& a = j["auditChain"];
    v.status = a["status"].asString();
    v.chained = a["chained"].asInt();
    v.unchained = a["unchained"].asInt();
    if (a.contains("brokenAt")) v.brokenAt = a["brokenAt"].asInt();
    if (a.contains("reason")) v.reason = a["reason"].asString();
    for (const auto& p : j["problems"].asArray())
        if (p.asString().rfind("audit_chain_broken: provider audit row " + std::to_string(v.brokenAt) + ":", 0) == 0) v.problemNamed = true;
    return v;
}
}  // namespace

class TestWsCliAuditChain : public QObject {
    Q_OBJECT
private:
    QTemporaryDir tmp_;
    QString base_;  // three untouched rows
    int copies_ = 0;

    QString freshCopy() {
        const QString d = tmp_.filePath(QStringLiteral("copy-%1").arg(copies_++));
        if (!copyWorkspace(base_, d)) return {};
        return d;
    }

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        base_ = tmp_.filePath(QStringLiteral("base"));
        QVERIFY(QDir().mkpath(base_));
        const Fixture f = buildWorkspace(base_, 3);
        QVERIFY(!f.scoreHash.empty());
    }

    // AC-1 intact half: an untouched chain validates intact, exit 0, nothing written.
    void untouchedChainIsIntact() {
        const QString d = freshCopy();
        const Verdict v = validate(d);
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("intact"));
        QCOMPARE(v.chained, std::int64_t(3));
        QCOMPARE(v.unchained, std::int64_t(0));
        QVERIFY(v.unchangedFile);
        const Out text = runCli({"validate", u8(d)});
        QCOMPARE(text.code, 0);
        QVERIFY(text.out.find("audit chain: intact, 3 chained rows, 0 unchained rows") != std::string::npos);
    }

    // MG-2609: validate counts the rows per build; rows without a build are counted apart; a damaged build record is a problem.
    void rowsNameTheirBuild() {
        const QString d = freshCopy();
        const std::string build = mg::thisToolchain().engineVersion + " " + mg::thisToolchain().sourceCommit;
        Out r = runCli({"validate", u8(d), "--json"});
        QCOMPARE(r.code, 0);
        QCOMPARE(r.json()["auditChain"]["builds"].size(), std::size_t(1));
        QCOMPARE(r.json()["auditChain"]["builds"].asArray()[0]["build"].asString(), build);
        QCOMPARE(r.json()["auditChain"]["builds"].asArray()[0]["rows"].asInt(), std::int64_t(3));
        QCOMPARE(r.json()["auditChain"]["withoutBuild"].asInt(), std::int64_t(0));
        QVERIFY(sql(d, {QStringLiteral("DELETE FROM events WHERE kind = 'provider.audit.build' AND payload LIKE '%\"audit_id\":1,%'")}));
        r = runCli({"validate", u8(d), "--json"});
        QCOMPARE(r.code, 0);  // as in a song written before MG-2609
        QCOMPARE(r.json()["auditChain"]["withoutBuild"].asInt(), std::int64_t(1));
        QVERIFY(sql(d, {QStringLiteral("UPDATE events SET payload = replace(payload, 'python', 'pythom') WHERE kind = 'provider.audit.build'")}));
        r = runCli({"validate", u8(d), "--json"});
        QCOMPARE(r.code, 5);
        QVERIFY(r.out.find("audit_build_damaged") != std::string::npos);
    }

    // AC-1 edited half (backlog.cap_0262.ac01_audit_chain_detects_edit): every append-time field of row 2 edited in
    // turn, and the last row, is reported broken at that row with exit code 5.
    void editedRowIsBroken() {
        struct Edit {
            int seq;
            const char* set;
        };
        const Edit edits[] = {
            {2, "session_label = 'other'"},
            {2, "role = 'critic'"},
            {2, "provider_profile = 'prof_cloud'"},
            {2, "provider_name = 'mock:other'"},
            {2, "provider_kind = 'claude'"},
            {2, "mock = 0"},
            {2, "model = 'other-model'"},
            {2, "request_id = 'req-x'"},
            {2, "schema_hash = 'dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd'"},
            {2, "request_hash = 'eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee'"},
            {2, "response_hash = 'ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff'"},
            {2, "tools = '[\"score_summary\"]'"},
            {2, "stop_reason = 'max_tokens'"},
            {2, "outcome = 'failed', response_hash = NULL"},
            {2, "failure_kind = 'http'"},
            {2, "failure_code = 'x.y'"},
            {2, "http_status = 500"},
            {2, "usage_known = 0, input_tokens = NULL, output_tokens = NULL"},
            {2, "input_tokens = 999"},
            {2, "output_tokens = 999"},
            {2, "created_at = '2026-01-01T00:00:00.000Z'"},
            {3, "output_tokens = 5"},
        };
        for (const auto& e : edits) {
            const QString d = freshCopy();
            const QString stmt = QStringLiteral("UPDATE provider_audit SET %1 WHERE seq = %2").arg(QString::fromStdString(e.set)).arg(e.seq);
            QVERIFY2(sql(d, {stmt}), qPrintable(stmt));
            const Verdict v = validate(d);
            QVERIFY2(v.code == kExitValidationForTest(), qPrintable(stmt));
            QVERIFY2(v.status == "broken", qPrintable(stmt));
            QVERIFY2(v.brokenAt == e.seq, qPrintable(stmt));
            QVERIFY2(v.reason == "chain_mismatch", qPrintable(stmt));
            QVERIFY2(v.problemNamed, qPrintable(stmt));
            QVERIFY2(v.unchangedFile, qPrintable(stmt));
        }
        // Planted negative: the store's own integrity check ignores the chain, so it alone lets an edited row pass.
        const QString d = freshCopy();
        QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET output_tokens = 999 WHERE seq = 2")}));
        {
            auto store = SqliteWorkspaceStore::open(u8(QDir(d).filePath(QString::fromUtf8(kDatabaseFileName))));
            QVERIFY(store.ok());
            auto problems = store.value()->integrityProblems();
            QVERIFY(problems.ok());
            QVERIFY(problems.value().empty());
        }
        const Out text = runCli({"validate", u8(d)});
        QCOMPARE(text.code, kExitValidationForTest());
        QVERIFY(text.out.find("audit chain: broken at row 2 (chain_mismatch)") != std::string::npos);
        QVERIFY(text.out.find("problem: audit_chain_broken: provider audit row 2: chain_mismatch") != std::string::npos);
    }

    void deletedOrSwappedRowIsBroken() {
        {
            const QString d = freshCopy();
            QVERIFY(sql(d, {QStringLiteral("DELETE FROM provider_audit WHERE seq = 2")}));
            Verdict v = validate(d);  // MG-4643: the removed row itself, named by its build record
            QCOMPARE(v.code, kExitValidationForTest());
            QCOMPARE(v.brokenAt, std::int64_t(2));
            QCOMPARE(v.reason, std::string("row_missing"));
            QVERIFY(sql(d, {QStringLiteral("DELETE FROM events WHERE kind = 'provider.audit.build'")}));
            v = validate(d);  // as in a song from before MG-2609: the next row no longer matches
            QCOMPARE(v.brokenAt, std::int64_t(3));
            QCOMPARE(v.reason, std::string("chain_mismatch"));
        }
        {
            const QString d = freshCopy();
            QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET request_id = 'tmp' WHERE seq = 2"),
                            QStringLiteral("UPDATE provider_audit SET request_id = 'req-2' WHERE seq = 3"),
                            QStringLiteral("UPDATE provider_audit SET request_id = 'req-3' WHERE seq = 2")}));
            const Verdict v = validate(d);
            QCOMPARE(v.code, kExitValidationForTest());
            QCOMPARE(v.brokenAt, std::int64_t(2));
        }
        {
            const QString d = freshCopy();
            QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET chain_hash = 'ABC' WHERE seq = 1")}) == false);  // CHECK refuses
            QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET chain_hash = '%1' WHERE seq = 1").arg(QString(64, QLatin1Char('0')))}));
            const Verdict v = validate(d);
            QCOMPARE(v.brokenAt, std::int64_t(1));
            QCOMPARE(v.reason, std::string("chain_mismatch"));
        }
    }

    // User story 2: the one-time link is covered by the link value.
    void linkEditsAreBroken() {
        const QString d = tmp_.filePath(QStringLiteral("linked"));
        QVERIFY(QDir().mkpath(d));
        const Fixture f = buildWorkspace(d, 2);
        QVERIFY(linkRow(d, 1, f));
        Verdict v = validate(d);
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("intact"));
        QCOMPARE(v.chained, std::int64_t(2));

        const QString edited = tmp_.filePath(QStringLiteral("linked-edited"));
        QVERIFY(copyWorkspace(d, edited));
        QVERIFY(sql(edited, {QStringLiteral("UPDATE provider_audit SET linked_at = '2026-01-01T00:00:00.000Z' WHERE seq = 1")}));
        v = validate(edited);
        QCOMPARE(v.code, kExitValidationForTest());
        QCOMPARE(v.brokenAt, std::int64_t(1));
        QCOMPARE(v.reason, std::string("link_mismatch"));

        const QString dropped = tmp_.filePath(QStringLiteral("linked-dropped"));
        QVERIFY(copyWorkspace(d, dropped));
        QVERIFY(sql(dropped, {QStringLiteral("UPDATE provider_audit SET link_hash = NULL WHERE seq = 1")}));
        v = validate(dropped);
        QCOMPARE(v.brokenAt, std::int64_t(1));
        QCOMPARE(v.reason, std::string("link_missing"));
    }

    // User story 3: rows written before migration 0011 (no chain value) are unchained, not a problem; an unchained row
    // after a chained one is broken; linking an unchained row stores no link value.
    void olderRowsStayValid() {
        const QString d = tmp_.filePath(QStringLiteral("legacy"));
        QVERIFY(QDir().mkpath(d));
        const Fixture f = buildWorkspace(d, 2);
        // as written before 0011: no chain value and no build record
        QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET chain_hash = NULL"), QStringLiteral("DELETE FROM events WHERE kind = 'provider.audit.build'")}));
        Verdict v = validate(d);  // MG-4643 AC-3: nothing was checked, and that is no problem
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("unchecked"));
        QCOMPARE(v.unchained, std::int64_t(2));
        QVERIFY(v.unchangedFile);
        Out text = runCli({"validate", u8(d)});
        QCOMPARE(text.code, 0);
        QVERIFY(text.out.find("audit chain: unchecked, 2 rows from an older version\n") != std::string::npos);
        QVERIFY(text.out.find("no problems found") != std::string::npos);
        const QString one = tmp_.filePath(QStringLiteral("legacy-one"));
        QVERIFY(copyWorkspace(d, one));
        QVERIFY(sql(one, {QStringLiteral("DELETE FROM provider_audit WHERE seq = 2")}));
        text = runCli({"validate", u8(one)});
        QCOMPARE(text.code, 0);
        QVERIFY(text.out.find("audit chain: unchecked, 1 row from an older version\n") != std::string::npos);
        QVERIFY(appendRow(d, 3));
        QVERIFY(linkRow(d, 1, f));
        v = validate(d);
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("intact"));
        QCOMPARE(v.unchained, std::int64_t(2));
        QCOMPARE(v.chained, std::int64_t(1));
        {
            auto store = SqliteWorkspaceStore::open(u8(QDir(d).filePath(QString::fromUtf8(kDatabaseFileName))));
            QVERIFY(store.ok());
            auto first = store.value()->read().value()->providerAudit(1);
            QVERIFY(first.ok() && first.value());
            QVERIFY(first.value()->resultHash.has_value());
            QVERIFY(!first.value()->chainHash && !first.value()->linkHash);
        }

        const QString gap = freshCopy();
        QVERIFY(sql(gap, {QStringLiteral("UPDATE provider_audit SET chain_hash = NULL WHERE seq = 2")}));
        v = validate(gap);
        QCOMPARE(v.code, kExitValidationForTest());
        QCOMPARE(v.brokenAt, std::int64_t(2));
        QCOMPARE(v.reason, std::string("chain_missing"));
    }

    // MG-4643 AC-1, AC-2 (planted): an edit behind emptied chain values, and removed rows. The build records name what was there.
    void clearedChainAndRemovedRowsAreBroken() {
        struct Case {
            const char* name;
            QStringList edits;
            bool append;  // a new exchange is stored after the edit
            std::int64_t at;
            const char* reason;
        };
        const QString clear = QStringLiteral("UPDATE provider_audit SET chain_hash = NULL");
        const QString dropLast = QStringLiteral("DELETE FROM provider_audit WHERE seq = 3");
        const Case cases[] = {
            {"all chain values emptied, row 2 edited", {QStringLiteral("UPDATE provider_audit SET output_tokens = 5 WHERE seq = 2"), clear}, false, 1, "chain_missing"},
            {"the first two chain values emptied", {clear + QStringLiteral(" WHERE seq < 3")}, false, 1, "chain_missing"},
            {"the last row removed", {dropLast}, false, 3, "row_missing"},
            {"the last row removed, its number given again", {dropLast}, true, 3, "row_missing"},
            {"every row removed", {QStringLiteral("DELETE FROM provider_audit")}, false, 1, "row_missing"},
            {"the first row removed", {QStringLiteral("DELETE FROM provider_audit WHERE seq = 1")}, false, 1, "row_missing"},
        };
        for (const auto& c : cases) {
            const QString d = freshCopy();
            QVERIFY2(sql(d, c.edits), c.name);
            if (c.append) QVERIFY2(appendRow(d, 4), c.name);
            const Verdict v = validate(d);
            const std::string said = std::string(c.name) + ": " + v.status + " at " + std::to_string(v.brokenAt) + " " + v.reason;
            QVERIFY2(v.code == kExitValidationForTest() && v.status == "broken" && v.brokenAt == c.at && v.reason == c.reason, said.c_str());
            QVERIFY2(v.problemNamed && v.unchangedFile, said.c_str());
            const Out text = runCli({"validate", u8(d)});
            QVERIFY2(text.out.find("audit chain: broken at row " + std::to_string(c.at) + " (" + c.reason + ")") != std::string::npos, c.name);
        }
        const Out json = runCli({"validate", u8(freshCopy()), "--json"});  // control: the same song without an edit
        QCOMPARE(json.code, 0);
        QCOMPARE(json.json()["auditChain"]["status"].asString(), std::string("intact"));
    }

    // MG-4643 (planted): build records that can't be read never leave "intact", also when a row is gone or the chain is emptied.
    void unreadableBuildRecordsAreNeverIntact() {
        const QString noRead = QStringLiteral("UPDATE events SET id = 'evt_ZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZZ' WHERE seq = "
                                              "(SELECT max(seq) FROM events WHERE kind = 'provider.audit.build')");
        const QString damaged = QStringLiteral("UPDATE events SET payload = '{}' WHERE kind = 'provider.audit.build'");
        const QStringList edits = {QString(), QStringLiteral("DELETE FROM provider_audit WHERE seq = 3"),
                                   QStringLiteral("UPDATE provider_audit SET chain_hash = NULL"), QStringLiteral("DELETE FROM provider_audit")};
        for (const QString& how : {noRead, damaged}) {
            for (const QString& edit : edits) {
                const QString d = freshCopy();
                QVERIFY(sql(d, edit.isEmpty() ? QStringList{how} : QStringList{edit, how}));
                const Verdict v = validate(d);
                const std::string said = u8(how.left(30) + QStringLiteral(" / ") + edit) + ": exit " + std::to_string(v.code) + ", " + v.status;
                QVERIFY2(v.code == kExitValidationForTest() && v.status == "incomplete" && v.unchangedFile, said.c_str());
                const Out text = runCli({"validate", u8(d)});
                QVERIFY2(text.code == kExitValidationForTest(), said.c_str());
                QVERIFY2(text.out.find("audit chain: not fully checked, because the build records of AI exchanges can't all be read\n") != std::string::npos, text.out.c_str());
                QVERIFY2(text.out.find("no problems found") == std::string::npos && text.out.find("problem: ") != std::string::npos, text.out.c_str());
            }
        }
        const QString d = freshCopy();  // what the chain values alone show is still named
        QVERIFY(sql(d, {QStringLiteral("UPDATE provider_audit SET output_tokens = 5 WHERE seq = 2"), noRead}));
        const Verdict v = validate(d);
        QCOMPARE(v.status, std::string("broken"));
        QCOMPARE(v.brokenAt, std::int64_t(2));
    }

    // MG-4643 AC-4: rows removed on purpose take their build records along: no problem, before and after the next exchange.
    void recordsRemovedOnPurposeAreNoProblem() {
        const QString d = freshCopy();
        const QString root = tmp_.filePath(QStringLiteral("backups"));
        std::string copy;
        {
            auto opened = openWorkspaceDirectory(u8(d), "test-audit-chain");
            QVERIFY(opened.ok() && !opened->readOnly);
            BackupRequest request;
            request.root = u8(root);
            request.includeExchangeRecords = false;
            auto backup = createBackup(*opened->store, request, sqliteStoreOpener());
            QVERIFY2(backup.ok(), backup.ok() ? "" : backup.error().message.c_str());
            copy = backup->directory;
            auto removed = TranscriptVault(*opened->store).removeRecords();
            QVERIFY2(removed.ok(), removed.ok() ? "" : removed.error().message.c_str());
            QCOMPARE(removed.value(), 3);
        }
        Verdict v = validate(d);
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("empty"));
        QVERIFY(appendRow(d, 4));
        v = validate(d);
        QCOMPARE(v.code, 0);
        QCOMPARE(v.status, std::string("intact"));
        QCOMPARE(v.chained, std::int64_t(1));
        {
            auto store = SqliteWorkspaceStore::open(u8(QDir(d).filePath(QString::fromUtf8(kDatabaseFileName))));
            QVERIFY(store.ok());
            QVERIFY(store.value()->read().value()->providerAudit(4).value().has_value());  // its number is not 1
        }
        // The copy without the records holds neither rows nor witnesses, although the song had both.
        const auto files = QDir(QString::fromStdString(copy)).entryList({QStringLiteral("*.sqlite")}, QDir::Files);
        QCOMPARE(files.size(), qsizetype(1));
        auto store = SqliteWorkspaceStore::open(u8(QDir(QString::fromStdString(copy)).filePath(files.front())));
        QVERIFY(store.ok());
        auto rd = store.value()->read();
        QVERIFY(rd.ok());
        const auto builds = auditBuilds(*rd.value());
        QVERIFY(builds.ok() && builds->byRow.empty() && builds->repeated.empty() && builds->damaged == 0);
        QCOMPARE(verifyAuditChain(rd.value()->providerAuditEntries(100).value(), builds.value()).status, std::string("empty"));
    }

    // FR-010: the Qt-free core gives the same values in the in-memory store; an empty audit is "empty".
    void memoryStoreMatchesSqlite() {
        QCOMPARE(verifyAuditChain({}).status, std::string("empty"));
        MemoryWorkspaceStore mem;
        auto svc = WorkspaceService::create(mem, "Audit song");
        QVERIFY(svc.ok());
        ProviderAuditLog memLog(mem);
        for (int i = 1; i <= 3; ++i) QVERIFY(memLog.append(row(i)).ok());
        const auto memRows = memLog.entries(10).value();
        auto store = SqliteWorkspaceStore::open(u8(QDir(base_).filePath(QString::fromUtf8(kDatabaseFileName))));
        QVERIFY(store.ok());
        const auto dbRows = ProviderAuditLog(*store.value()).entries(10).value();
        QCOMPARE(memRows.size(), dbRows.size());
        for (std::size_t i = 0; i < memRows.size(); ++i) {
            QVERIFY(memRows[i].chainHash && dbRows[i].chainHash);
            QCOMPARE(*memRows[i].chainHash, *dbRows[i].chainHash);
        }
        QCOMPARE(verifyAuditChain(memRows).status, std::string("intact"));
        QCOMPARE(*memRows[0].chainHash, auditChainHash(kAuditChainGenesis, memRows[0]));
    }

private:
    static int kExitValidationForTest() { return mg::wscli::kExitValidation; }
};

MG_QTEST_GUILESS_MAIN(test_ws_cli_audit_chain, TestWsCliAuditChain)
#include "test_ws_cli_audit_chain.moc"
