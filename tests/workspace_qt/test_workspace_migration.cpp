// MG-352: migration safety on real SQLite files. Fixtures at older schema versions are built from the embedded
// migrations (1..N) on a new file with known rows (workspace, blob, events), the way an older MidiGenesis left them
// (write-ahead journal, closed cleanly). Oracles use an independent raw read-only engine connection (user_version,
// integrity_check, foreign_key_check, the fixture rows) and file SHA-256 values, never the adapter under test.
// Covers: an upgrade publishes a verified safety copy in the old layout before migrating and keeps every row; a multi-
// step upgrade writes one copy; current and fresh workspaces write none; an unusable safety-copy root refuses the open
// with the file unchanged; a failure injected at every migration statement leaves the original at its old version,
// intact, with the copy; a child process killed inside the migration transaction leaves the original intact and a later
// open completes the upgrade; a newer schema is refused writable and read-only with zero bytes changed; a read-only open
// of an older workspace is refused without a copy. Process-kill evidence only: no power cut is simulated or claimed.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

std::atomic<int> g_conn{0};

struct RawDb {
    QString name;
    explicit RawDb(const QString& path, bool readOnly) : name(QStringLiteral("mig_raw_%1").arg(++g_conn)) {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        if (readOnly) db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
        db.open();
    }
    ~RawDb() {
        { QSqlDatabase::database(name, false).close(); }
        QSqlDatabase::removeDatabase(name);
    }
    QSqlDatabase db() const { return QSqlDatabase::database(name, false); }
    bool exec(const QString& sql) {
        QSqlQuery q(db());
        if (!q.exec(sql)) {
            qWarning() << sql << q.lastError().text();
            return false;
        }
        return true;
    }
    QString text(const QString& sql) {
        QSqlQuery q(db());
        if (!q.exec(sql) || !q.next()) return QStringLiteral("<error>");
        return q.value(0).toString();
    }
    // The fixture rows, as one comparable text.
    QString digest() {
        QString out;
        QSqlQuery q(db());
        for (const char* sql : {"SELECT uuid || '|' || title FROM workspace",
                                "SELECT hash || '|' || kind || '|' || size FROM blobs ORDER BY hash",
                                "SELECT id || '|' || payload FROM events WHERE kind = 'fixture.row' ORDER BY seq"}) {
            if (!q.exec(QString::fromLatin1(sql))) return QStringLiteral("<error>");
            while (q.next()) out += q.value(0).toString() + QLatin1Char('\n');
        }
        return out;
    }
};

// A workspace file at `version` built from the embedded migrations, with fixture rows, closed cleanly.
bool buildFixture(const QString& path, int version) {
    RawDb raw(path, false);
    if (!raw.db().isOpen()) return false;
    if (!raw.exec(QStringLiteral("PRAGMA journal_mode = WAL"))) return false;
    if (!raw.exec(QStringLiteral("BEGIN"))) return false;
    for (const auto& m : migrations()) {
        if (m.version > version) break;
        for (const auto& stmt : splitSqlStatements(std::string(m.sql)))
            if (!raw.exec(QString::fromStdString(stmt))) return false;
        QSqlQuery rec(raw.db());
        rec.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (?, ?, ?, ?)"));
        rec.addBindValue(m.version);
        rec.addBindValue(QString::fromStdString(std::string(m.name)));
        rec.addBindValue(QString::fromStdString(std::string(m.sha256)));
        rec.addBindValue(QStringLiteral("2026-01-01T00:00:00.000Z"));
        if (!rec.exec()) return false;
    }
    if (!raw.exec(QStringLiteral("INSERT INTO workspace (singleton, uuid, schema_version, title, created_at, app_version) VALUES "
                                 "(1, 'wsp_0123456789abcdef0123456789abcdef0123', %1, 'Old song', '2026-01-01T00:00:00.000Z', '0.9.0')")
                      .arg(version)))
        return false;
    const std::string data = "fixture score bytes";
    QSqlQuery blob(raw.db());
    blob.prepare(QStringLiteral("INSERT INTO blobs (hash, kind, size, data, created_at) VALUES (?, 'score', ?, ?, '2026-01-01T00:00:00.000Z')"));
    blob.addBindValue(QString::fromStdString(mg::sha256Hex(data)));
    blob.addBindValue(static_cast<int>(data.size()));
    blob.addBindValue(QByteArray::fromStdString(data));
    if (!blob.exec()) return false;
    for (int i = 0; i < 3; ++i)
        if (!raw.exec(QStringLiteral("INSERT INTO events (id, kind, subject, payload, created_at) VALUES "
                                     "('evt_0123456789abcdef0123456789abcdef012%1', 'fixture.row', NULL, '{\"n\":%1}', "
                                     "'2026-01-01T00:00:00.000Z')")
                          .arg(i)))
            return false;
    return raw.exec(QStringLiteral("COMMIT"));
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}

int migrationStatementsAbove(int version) {
    int n = 0;
    for (const auto& m : migrations())
        if (m.version > version) n += static_cast<int>(splitSqlStatements(std::string(m.sql)).size());
    return n;
}

}  // namespace

class TestWorkspaceMigration : public QObject {
    Q_OBJECT

    static std::string u8(const QString& s) { return s.toUtf8().toStdString(); }
    static QString db(const QTemporaryDir& d) { return d.filePath(QStringLiteral("song.db")); }
    static QStringList copies(const QTemporaryDir& d) {
        return QDir(d.filePath(QString::fromLatin1(kMigrationBackupDirectoryName)))
            .entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden, QDir::Name);
    }

    // The original is at `version`, integrity clean, with the fixture rows `rows`.
    static void expectOriginal(const QString& path, int version, const QString& rows) {
        RawDb raw(path, true);
        QVERIFY(raw.db().isOpen());
        QCOMPARE(raw.text(QStringLiteral("PRAGMA user_version")).toInt(), version);
        QCOMPARE(raw.text(QStringLiteral("PRAGMA integrity_check")), QStringLiteral("ok"));
        QCOMPARE(raw.text(QStringLiteral("SELECT count(*) FROM pragma_foreign_key_check")).toInt(), 0);
        QCOMPARE(raw.text(QStringLiteral("SELECT max(version) FROM schema_migrations")).toInt(), version);
        QCOMPARE(raw.digest(), rows);
    }

    // Exactly one published copy from `from`, verified by the Qt-free check and by the raw engine.
    static void expectCopy(const QTemporaryDir& d, int from, const QString& rows, int expectedCount = 1) {
        const QStringList names = copies(d);
        QCOMPARE(names.size(), expectedCount);
        for (const auto& n : names) QVERIFY2(!n.startsWith(QLatin1Char('.')), "a staging folder was left behind");
        const QString dir = d.filePath(QString::fromLatin1(kMigrationBackupDirectoryName) + QLatin1Char('/') + names.front());
        auto m = verifyMigrationBackupFolder(u8(dir));
        QVERIFY2(m.ok(), m.ok() ? "" : m.error().message.c_str());
        QCOMPARE(m.value().fromVersion, from);
        QCOMPARE(m.value().toVersion, kSchemaVersion);
        QCOMPARE(QString::fromStdString(m.value().id), names.front());
        QVERIFY(names.front().startsWith(QStringLiteral("pre-v%1-to-v%2-").arg(from).arg(kSchemaVersion)));
        expectOriginal(dir + QStringLiteral("/backup.sqlite"), from, rows);
    }

private slots:
    void upgradePublishesVerifiedCopy() {
        QTemporaryDir d;
        QVERIFY(buildFixture(db(d), kSchemaVersion - 1));
        QString rows;
        {
            RawDb raw(db(d), true);
            rows = raw.digest();
        }
        QVERIFY(rows.count(QLatin1Char('\n')) == 5);
        {
            auto store = SqliteWorkspaceStore::open(u8(db(d)));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            QVERIFY(store.value()->migrationBackup().has_value());
            QCOMPARE(store.value()->migrationBackup()->manifest.fromVersion, kSchemaVersion - 1);
            auto diag = store.value()->diagnostics();
            QVERIFY(diag.ok());
            QCOMPARE(diag.value().userVersion, kSchemaVersion);
        }
        expectCopy(d, kSchemaVersion - 1, rows);
        expectOriginal(db(d), kSchemaVersion, rows);
        // A second open has nothing to migrate and writes no further copy.
        {
            auto store = SqliteWorkspaceStore::open(u8(db(d)));
            QVERIFY(store.ok());
            QVERIFY(!store.value()->migrationBackup().has_value());
        }
        QCOMPARE(copies(d).size(), 1);
    }

    void multiStepUpgradeOneCopy() {
        QTemporaryDir d;
        QVERIFY(buildFixture(db(d), 1));
        QString rows;
        {
            RawDb raw(db(d), true);
            rows = raw.digest();
        }
        {
            auto store = SqliteWorkspaceStore::open(u8(db(d)));
            QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        }
        expectCopy(d, 1, rows);
        expectOriginal(db(d), kSchemaVersion, rows);
    }

    void currentAndFreshWriteNoCopy() {
        QTemporaryDir d;
        {
            auto store = SqliteWorkspaceStore::open(u8(db(d)));
            QVERIFY(store.ok());
            QVERIFY(!store.value()->migrationBackup().has_value());
        }
        {
            auto store = SqliteWorkspaceStore::open(u8(db(d)));
            QVERIFY(store.ok());
            QVERIFY(!store.value()->migrationBackup().has_value());
        }
        QVERIFY(!QDir(d.filePath(QString::fromLatin1(kMigrationBackupDirectoryName))).exists());
    }

    void unusableRootRefusesUnchanged() {
        QTemporaryDir d;
        QVERIFY(buildFixture(db(d), kSchemaVersion - 1));
        const QByteArray before = fileHash(db(d));
        QString rows;
        {
            RawDb raw(db(d), true);
            rows = raw.digest();
        }
        // The root is an existing regular file: no folder can be created there.
        const QString blocker = d.filePath(QStringLiteral("not-a-folder"));
        {
            QFile f(blocker);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("x");
        }
        SqliteOptions options;
        options.migrationBackupRoot = u8(blocker);
        auto store = SqliteWorkspaceStore::open(u8(db(d)), options);
        QVERIFY(!store.ok());
        QCOMPARE(QString::fromStdString(store.error().code), QStringLiteral("ws.migration.backup"));
        QVERIFY(store.error().message.find(u8(d.path())) == std::string::npos);
        QVERIFY(store.error().message.find(u8(QDir::toNativeSeparators(d.path()))) == std::string::npos);
        QCOMPARE(fileHash(db(d)), before);
        expectOriginal(db(d), kSchemaVersion - 1, rows);
        // The default root works afterwards.
        auto again = SqliteWorkspaceStore::open(u8(db(d)));
        QVERIFY(again.ok());
    }

    void failureAtEveryStatementKeepsOriginal() {
        QTemporaryDir fixtureDir;
        QVERIFY(buildFixture(db(fixtureDir), 1));
        const QString rows = [&] {
            RawDb raw(db(fixtureDir), true);
            return raw.digest();
        }();
        const int total = migrationStatementsAbove(1);
        QVERIFY(total >= 10);
        for (int i = 1; i <= total; ++i) {
            QTemporaryDir d;
            QVERIFY(QFile::copy(db(fixtureDir), db(d)));
            SqliteOptions options;
            options.migrationHookForTest = [i](int, int index) -> std::optional<mg::Error> {
                if (index == i) return mg::Error{"test.injected", "injected migration failure"};
                return std::nullopt;
            };
            {
                auto store = SqliteWorkspaceStore::open(u8(db(d)), options);
                QVERIFY(!store.ok());
                QCOMPARE(QString::fromStdString(store.error().code), QStringLiteral("test.injected"));
            }
            expectOriginal(db(d), 1, rows);
            expectCopy(d, 1, rows);
            if (i == total) {
                auto store = SqliteWorkspaceStore::open(u8(db(d)));
                QVERIFY(store.ok());
            }
        }
    }

    void processKillInsideMigrationKeepsOriginal() {
        const int total = migrationStatementsAbove(1);
        for (int target : {1, total / 2, total}) {
            QTemporaryDir d;
            QVERIFY(buildFixture(db(d), 1));
            QString rows;
            {
                RawDb raw(db(d), true);
                rows = raw.digest();
            }
            QProcess child;
            child.setProgram(QStringLiteral(MG_MIGRATION_CHILD));
            child.setArguments({QStringLiteral(MG_MIGRATION_CHILD_PROGRAM), db(d), QString::number(target)});
            child.start();
            QVERIFY(child.waitForStarted(30000));
            QByteArray buffer;
            while (!buffer.contains('\n')) {
                if (!child.waitForReadyRead(60000)) break;
                buffer += child.readAllStandardOutput();
            }
            child.kill();  // TerminateProcess inside the migration transaction
            child.waitForFinished(30000);
            QVERIFY2(buffer.startsWith("READY migration " + QByteArray::number(target) + " "),
                     (buffer + child.readAllStandardError()).constData());
            expectOriginal(db(d), 1, rows);
            expectCopy(d, 1, rows);
            // A later open completes the upgrade (with a second safety copy, still at version 1).
            {
                auto store = SqliteWorkspaceStore::open(u8(db(d)));
                QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
            }
            expectOriginal(db(d), kSchemaVersion, rows);
            QCOMPARE(copies(d).size(), 2);
        }
    }

    void newerSchemaRefusedUnchanged() {
        QTemporaryDir d;
        QVERIFY(buildFixture(db(d), kSchemaVersion));
        {
            RawDb raw(db(d), false);
            QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = %1").arg(kSchemaVersion + 1)));
        }
        const QByteArray before = fileHash(db(d));
        QVERIFY(!before.isEmpty());
        for (bool readOnly : {false, true}) {
            SqliteOptions options;
            options.readOnly = readOnly;
            auto store = SqliteWorkspaceStore::open(u8(db(d)), options);
            QVERIFY(!store.ok());
            QCOMPARE(QString::fromStdString(store.error().code), QStringLiteral("ws.schema.newer"));
            QCOMPARE(fileHash(db(d)), before);
        }
        QVERIFY(!QDir(d.filePath(QString::fromLatin1(kMigrationBackupDirectoryName))).exists());
    }

    void readOnlyUpgradeRefusedNoCopy() {
        QTemporaryDir d;
        QVERIFY(buildFixture(db(d), kSchemaVersion - 1));
        const QByteArray before = fileHash(db(d));
        SqliteOptions options;
        options.readOnly = true;
        auto store = SqliteWorkspaceStore::open(u8(db(d)), options);
        QVERIFY(!store.ok());
        QCOMPARE(QString::fromStdString(store.error().code), QStringLiteral("ws.store.read_only"));
        QCOMPARE(fileHash(db(d)), before);
        QVERIFY(!QDir(d.filePath(QString::fromLatin1(kMigrationBackupDirectoryName))).exists());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_migration, TestWorkspaceMigration)
#include "test_workspace_migration.moc"
