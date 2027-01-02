// MG-4909: `midigenesis_ws health` and `validate` do not call a healthy song of an older format damaged. For every older
// schema a song with several versions is built from the embedded migrations and the rows of a song of this build: both
// commands exit 0, say that it is older, what was not checked and when it is upgraded, and leave the folder byte for byte
// as it was. The same in a protected folder and while another window upgrades the song. A damaged song, of this format and of an older one, still exits 5; a newer one is refused (exit 7).
// In process through the command line's entry. Planted: the older format counted as damage again; its check left out.
#include "mg_test_main.h"
#include "protected_folder.h"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/workspace_qt/write_check.h"
#include "ws_cli.h"
#include "ws_cli_test_hook.h"

using namespace mg;

namespace {

struct Out {
    int code = -1;
    std::string out, err;
    Json json() const {
        auto j = Json::parse(out);
        return j.ok() ? j.value() : Json();
    }
};

Out runWs(const std::vector<std::string>& args) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    return r;
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }
QString songFile(const QString& dir) { return QDir(dir).filePath(QString::fromLatin1(ws::kDatabaseFileName)); }

struct RawDb {
    QString name;
    explicit RawDb(const QString& path) {
        static int n = 0;
        name = QStringLiteral("mg4909_raw_%1").arg(++n);
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
        db.setDatabaseName(path);
        db.open();
    }
    ~RawDb() {
        { QSqlDatabase::database(name, false).close(); }
        QSqlDatabase::removeDatabase(name);
    }
    QSqlDatabase db() const { return QSqlDatabase::database(name, false); }
    bool exec(const QString& sql) {
        QSqlQuery q(db());
        if (q.exec(sql)) return true;
        qWarning() << sql << q.lastError().text();
        return false;
    }
    QStringList column(const QString& sql, int index = 0) {
        QStringList out;
        QSqlQuery q(db());
        if (!q.exec(sql)) return out;
        while (q.next()) out << q.value(index).toString();
        return out;
    }
};

// A song of this build with two versions after the first.
bool makeSong(const QString& dir) {
    if (runWs({"create", u8(dir), "--title", "Older"}).code != 0) return false;
    auto store = ws::sqliteStoreOpener()(u8(songFile(dir)), false);
    if (!store.ok()) return false;
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return false;
    for (int k = 0; k < 2; ++k) {
        Composition c;
        c.title = "Older";
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        for (int b = 0; b < 4 + k; ++b) t.notes.push_back({c.allocateId(), b * 480, 400, 60 + b, 90});
        c.tracks = {t};
        auto head = svc->snapshot("main");
        if (!head.ok()) return false;
        ws::ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = ws::envelopeFromScore(c, head->envelope.constraints).value();
        r.reason = "edit";
        if (!svc->commit(r, ws::Actor::user()).ok()) return false;
    }
    return true;
}

// The song of `source` in the format `version`, as an older program left it: its own tables, every row in the columns
// that this format has.
bool makeOlder(const QString& dir, const QString& source, int version) {
    if (!QDir().mkpath(dir)) return false;
    RawDb raw(songFile(dir));
    if (!raw.exec(QStringLiteral("PRAGMA journal_mode = WAL")) || !raw.exec(QStringLiteral("BEGIN"))) return false;
    for (const auto& m : ws::migrations()) {
        if (m.version > version) break;
        for (const auto& stmt : ws::splitSqlStatements(std::string(m.sql)))
            if (!raw.exec(QString::fromStdString(stmt))) return false;
        QSqlQuery rec(raw.db());
        rec.prepare(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (?, ?, ?, ?)"));
        rec.addBindValue(m.version);
        rec.addBindValue(QString::fromStdString(std::string(m.name)));
        rec.addBindValue(QString::fromStdString(std::string(m.sha256)));
        rec.addBindValue(QStringLiteral("2026-01-01T00:00:00.000Z"));
        if (!rec.exec()) return false;
    }
    if (!raw.exec(QStringLiteral("COMMIT"))) return false;
    if (!raw.exec(QStringLiteral("ATTACH DATABASE '%1' AS src").arg(QString(source).replace(QLatin1Char('\''), QStringLiteral("''"))))) return false;
    if (!raw.exec(QStringLiteral("BEGIN"))) return false;
    const QStringList tables = raw.column(QStringLiteral(
        "SELECT name FROM main.sqlite_master WHERE type = 'table' AND name NOT LIKE 'sqlite_%' AND name <> 'schema_migrations' ORDER BY name"));
    if (tables.isEmpty()) return false;
    for (const QString& t : tables) {
        // A step may have filled a table with its first rows; the song's own rows replace them.
        const QString cols = raw.column(QStringLiteral("PRAGMA main.table_info(%1)").arg(t), 1).join(QStringLiteral(", "));
        if (!raw.exec(QStringLiteral("DELETE FROM main.%1").arg(t))) return false;
        if (!raw.exec(QStringLiteral("INSERT INTO main.%1 (%2) SELECT %2 FROM src.%1").arg(t, cols))) return false;
    }
    if (!raw.exec(QStringLiteral("UPDATE main.workspace SET schema_version = %1").arg(version))) return false;
    return raw.exec(QStringLiteral("COMMIT")) && raw.exec(QStringLiteral("DETACH DATABASE src")) &&
           raw.column(QStringLiteral("PRAGMA user_version")).value(0).toInt() == version;
}

// Every file of the folder with its hash; the two journal helper files, which any reader may make, are left out.
QStringList folderState(const QString& dir) {
    QStringList out;
    QDirIterator it(dir, QDir::Files | QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        if (path.endsWith(QStringLiteral("-wal")) || path.endsWith(QStringLiteral("-shm"))) continue;
        QFile f(path);
        const QByteArray hash = it.fileInfo().isFile() && f.open(QIODevice::ReadOnly)
                                    ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex() : QByteArray("folder");
        out << QDir(dir).relativeFilePath(path) + QLatin1Char(' ') + QString::fromLatin1(hash);
    }
    out.sort();
    return out;
}

bool has(const std::string& text, const char* part) { return text.find(part) != std::string::npos; }
constexpr const char* kNotChecked = "No damage found. Not checked yet: the history and the AI exchange log. Run validate after the upgrade.";

// Sets the command line's test hook for one part of a test.
struct OpenHook {
    explicit OpenHook(std::function<void(ws::SqliteOptions&)> h) { wscli::readOnlyOpenHookForTest() = std::move(h); }
    ~OpenHook() { wscli::readOnlyOpenHookForTest() = nullptr; }
};
// Sends this process's temporary files to `dir` for one part of a test.
struct TempFolder {
    std::vector<std::pair<QByteArray, QByteArray>> was;
    explicit TempFolder(const QString& dir) {
        for (const char* name : {"TMP", "TEMP", "TMPDIR"}) {
            was.emplace_back(name, qgetenv(name));
            qputenv(name, QDir::toNativeSeparators(dir).toUtf8());
        }
    }
    ~TempFolder() {
        for (const auto& [name, value] : was) {
            if (value.isNull()) qunsetenv(name.constData());
            else qputenv(name.constData(), value);
        }
    }
};
QByteArray bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
// The song in `dir` as a killed program leaves it: `sql` stands only in the journal (-wal) beside the song file in `to`.
bool leaveJournal(const QString& dir, const QString& to, const QString& sql) {
    RawDb raw(songFile(dir));
    const QString wal = QStringLiteral("-wal");
    return raw.exec(sql) && QDir().mkpath(to) && QFile::copy(songFile(dir), songFile(to)) && QFile::copy(songFile(dir) + wal, songFile(to) + wal) &&
           QFileInfo(songFile(to) + wal).size() > 0;
}
bool upgrade(const QString& dir) { return ws::SqliteWorkspaceStore::open(u8(songFile(dir))).ok(); }

}  // namespace

class TestMg4909OlderFormat : public QObject {
    Q_OBJECT

    QTemporaryDir tmp_;
    QString source_;

    // health and validate, plain and --json, each exit with `code`; the folder stays as it was.
    static bool allExit(const QString& dir, int code, std::string* said = nullptr) {
        const QStringList before = folderState(dir);
        bool good = !before.isEmpty();
        for (const char* verb : {"health", "validate"})
            for (const bool json : {false, true}) {
                std::vector<std::string> args{verb, u8(dir)};
                if (json) args.push_back("--json");
                const Out r = runWs(args);
                if (said) *said += r.out + r.err;
                if (r.code != code) {
                    qWarning() << verb << json << "exit" << r.code << r.out.c_str() << r.err.c_str();
                    good = false;
                }
            }
        if (folderState(dir) != before) {
            qWarning() << "changed" << before << folderState(dir);
            good = false;
        }
        return good;
    }

private slots:
    void initTestCase() {
        QVERIFY(tmp_.isValid());
        const QString dir = tmp_.filePath(QStringLiteral("current"));
        QVERIFY(makeSong(dir));
        source_ = songFile(dir);
    }

    void olderFormatIsNotDamaged() {
        for (int version = 1; version < ws::kSchemaVersion; ++version) {
            const QString dir = tmp_.filePath(QStringLiteral("older-%1").arg(version));
            QVERIFY2(makeOlder(dir, source_, version), qPrintable(dir));
            std::string said;
            QVERIFY2(allExit(dir, wscli::kExitOk, &said), qPrintable(dir));
            QVERIFY(has(said, "older format ("));
            QVERIFY(has(said, kNotChecked));  // the limit of this check, where the person reads it
            QVERIFY(has(said, "it is upgraded when you open it in the studio or change it, and a safety copy is made first"));
            for (const char* never : {"not damaged", "integrity check (", "restore", "recover", "do not keep editing", "problem:"}) QVERIFY2(!has(said, never), never);
            for (const char* verb : {"health", "validate"}) {
                const Json j = runWs({verb, u8(dir), "--json"}).json();
                QVERIFY(j["ok"].asBool());
                QVERIFY(has(j["olderFormat"]["message"].asString(), kNotChecked));
                QCOMPARE(j["problems"].size(), std::size_t{0});
                QCOMPARE(static_cast<int>(j["olderFormat"]["schema"].asInt()), version);
                QCOMPARE(static_cast<int>(j["olderFormat"]["current"].asInt()), ws::kSchemaVersion);
            }
        }
    }

    // The words are true: the next command that opens the song for writing upgrades it, after a safety copy.
    void upgradedWhenOpened() {
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            const QString dir = tmp_.filePath(QStringLiteral("opened-%1").arg(version));
            QVERIFY(makeOlder(dir, source_, version));
            QCOMPARE(runWs({"backup", u8(dir)}).code, wscli::kExitOk);
            QCOMPARE(QDir(dir + QStringLiteral("/migration-backups")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);
            const Out r = runWs({"validate", u8(dir)});
            QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
            QVERIFY(has(r.out, "no problems found"));
            const Json j = runWs({"health", u8(dir), "--json"}).json();
            QVERIFY(j["ok"].asBool() && !j.contains("olderFormat"));
        }
    }

    // A song in a folder without write rights and without journal files: the first read-only open fails there, and the
    // answer is still the format. Once with that fault given by the test, once in a real protected folder.
    void protectedFolder() {
        const QString dir = tmp_.filePath(QStringLiteral("protected"));
        QVERIFY(makeOlder(dir, source_, 3));
        const QString newer = tmp_.filePath(QStringLiteral("protected-newer"));
        QVERIFY(makeSong(newer));
        { RawDb raw(songFile(newer)); QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = %1").arg(ws::kSchemaVersion + 1))); }
        for (const QString& d : {dir, newer})
            for (const char* helper : {"-wal", "-shm"}) QVERIFY(!QFile::exists(songFile(d) + QString::fromLatin1(helper)));
        const auto answers = [&] {
            std::string said;
            QVERIFY(allExit(dir, wscli::kExitOk, &said));
            QVERIFY(has(said, "older format (3") && has(said, kNotChecked));
            const Out info = runWs({"info", u8(dir)});
            QCOMPARE(info.code, wscli::kExitRefused);
            QVERIFY2(has(info.err, "older format (3"), info.err.c_str());
            said.clear();
            QVERIFY(allExit(newer, wscli::kExitRefused, &said));
            QVERIFY(has(said, "ws.schema.newer"));
        };
        {
            const OpenHook fault([](ws::SqliteOptions& o) { o.simulatedReadOnlyOpenFailureForTest = "ws.store.permission"; });
            answers();
            if (QTest::currentTestFailed()) return;
        }
        const mg_test::ProtectedFolder a(dir), b(newer);
        if (!a.applied() || !b.applied()) QSKIP("this user may write into every folder: the real protected folder was not tested");
        answers();
    }

    // Another window upgrades the song between the two opens, or while it is checked.
    void upgradedMeanwhile() {
        for (const char* verb : {"validate", "health"}) {
            const QString dir = tmp_.filePath(QStringLiteral("between-") + QString::fromLatin1(verb));
            QVERIFY(makeOlder(dir, source_, 3));
            int opens = 0;
            const OpenHook hook([&](ws::SqliteOptions&) { if (++opens == 2) QVERIFY(upgrade(dir)); });
            const Out r = runWs({verb, u8(dir)});
            QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
            QVERIFY2(!has(r.out, "problem:") && !has(r.out, "older format"), r.out.c_str());
            QCOMPARE(opens, 3);
        }
        const QString during = tmp_.filePath(QStringLiteral("during"));
        QVERIFY(makeOlder(during, source_, 3));
        bool upgraded = false;
        const OpenHook hook([&](ws::SqliteOptions& o) { o.duringOlderCheckForTest = [&] { upgraded = upgrade(during); }; });
        const Out r = runWs({"validate", u8(during)});
        QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
        QVERIFY(upgraded);
        QVERIFY2(!has(r.out, "problem:") && has(r.out, "older format (3"), r.out.c_str());  // the state it began with
        QVERIFY(has(runWs({"validate", u8(during)}).out, "no problems found"));
    }

    // A file that is busy or cannot be read may be healthy: "could not be checked", never "damaged".
    void couldNotBeChecked() {
        const QString dir = tmp_.filePath(QStringLiteral("busy"));
        QVERIFY(makeOlder(dir, source_, 3));
        // The second open fails with the fault. The first one leaves its journal helper files beside the song; an I/O fault
        // is read as unchangeable instead only when they are gone.
        const QString wal = songFile(dir) + QStringLiteral("-wal"), shm = songFile(dir) + QStringLiteral("-shm");
        for (const auto& [fault, answered] : {std::pair{"ws.store.busy", false}, {"ws.store.io", false}, {"ws.store.io", true}}) {
            const OpenHook hook([&wal, &shm, fault = fault, answered = answered](ws::SqliteOptions& o) {
                if (!o.integrityCheckOnly) return;
                o.simulatedReadOnlyOpenFailureForTest = fault;
                if (answered) {
                    QCOMPARE(QFileInfo(wal).size(), qint64(0));  // nothing of the song lies in it
                    QVERIFY((!QFile::exists(wal) || QFile::remove(wal)) && (!QFile::exists(shm) || QFile::remove(shm)));
                } else if (!QFile::exists(wal)) {
                    QFile f(wal);
                    QVERIFY(f.open(QIODevice::WriteOnly));
                }
            });
            const Out v = runWs({"validate", u8(dir)});
            const Json h = runWs({"health", u8(dir), "--json"}).json();
            QCOMPARE(v.code, answered ? wscli::kExitOk : wscli::kExitValidation);
            QVERIFY2(has(v.out, "could not be checked") != answered, v.out.c_str());
            for (const char* never : {"restore", "recover", "damaged"}) QVERIFY2(!has(v.out, never), v.out.c_str());
            QCOMPARE(QString::fromStdString(h["integrity"].asString()), answered ? QStringLiteral("ok") : QStringLiteral("unknown"));
        }
    }

    // The song is open elsewhere: it is older, and saving is refused for that reason only.
    void openElsewhere() {
        const QString dir = tmp_.filePath(QStringLiteral("elsewhere"));
        QVERIFY(makeOlder(dir, source_, 3));
        auto lock = ws::ProjectLock::tryAcquire(u8(dir), "test");
        QVERIFY(lock.ok() && lock.value().lock);
        const Out r = runWs({"health", u8(dir), "--json"});
        QCOMPARE(r.code, wscli::kExitRefused);
        QCOMPARE(static_cast<int>(r.json()["olderFormat"]["schema"].asInt()), 3);
        QCOMPARE(QString::fromStdString(r.json()["readOnly"].asString()), QStringLiteral("held_by_other_session"));
    }

    // What an older file can show is checked, and what is left out is said and found after the upgrade.
    void recordsAreChecked() {
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            const QString date = tmp_.filePath(QStringLiteral("date-%1").arg(version));
            QVERIFY(makeOlder(date, source_, version));
            { RawDb raw(songFile(date)); QVERIFY(raw.exec(QStringLiteral("UPDATE branches SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx'"))); }
            std::string said;
            QVERIFY(allExit(date, wscli::kExitValidation, &said));
            QVERIFY2(has(said, "branches.created_at"), said.c_str());
            // A damaged older song: the restore and the export are named (MG-4961), and nothing that would upgrade it.
            QVERIFY(has(said, "the song file is damaged") && has(said, "restore"));
            QVERIFY(has(said, "midigenesis_ws export DIR --out FILE.mid") && !has(said, "do not open or change"));
            for (const char* never : {"No damage found", "export an intact", "could not be opened", "midigenesis_ws backup"})
                QVERIFY2(!has(said, never), never);
            const QString record = tmp_.filePath(QStringLiteral("record-%1").arg(version));
            QVERIFY(makeOlder(record, source_, version));
            { RawDb raw(songFile(record)); QVERIFY(raw.exec(QStringLiteral("DELETE FROM events WHERE kind = 'revision.committed'"))); }
            said.clear();
            QVERIFY(allExit(record, wscli::kExitOk, &said));
            QVERIFY(has(said, kNotChecked) && !has(said, "not damaged"));
            QVERIFY(upgrade(record));
            QCOMPARE(runWs({"validate", u8(record)}).code, wscli::kExitValidation);
        }
    }

    // The upgrade and its safety copy are named once, on the error stream (MG-5235's line), and a command that only reads
    // says what upgrades the song (MG-4911).
    void upgradeIsNamed() {
        const QString dir = tmp_.filePath(QStringLiteral("named"));
        QVERIFY(makeOlder(dir, source_, 3));
        const Out reading = runWs({"info", u8(dir)});
        QCOMPARE(reading.code, wscli::kExitRefused);
        QVERIFY2(has(reading.err, "older format (3") && has(reading.err, "Open it once in the studio"), reading.err.c_str());
        const Out first = runWs({"backup", u8(dir), "--json"});
        QCOMPARE(first.code, wscli::kExitOk);
        QVERIFY(first.json()["ok"].asBool());  // standard output is still one JSON document
        const QStringList copies = QDir(dir + QStringLiteral("/migration-backups")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        QCOMPARE(copies.size(), 1);
        QVERIFY2(has(first.err, "upgraded from version 3 to ") && first.err.find(u8(copies.front())) != std::string::npos, first.err.c_str());
        const Out second = runWs({"backup", u8(dir)});
        QCOMPARE(second.code, wscli::kExitOk);
        QVERIFY(!has(second.err, "upgraded"));
        // The copy that the line names can be restored.
        const QString back = tmp_.filePath(QStringLiteral("named-back"));
        const Out restored = runWs({"restore", u8(dir + QStringLiteral("/migration-backups/") + copies.front()), "--into", u8(back)});
        QVERIFY2(restored.code == wscli::kExitOk, restored.err.c_str());
        // A studio command names it too.
        const QString studio = tmp_.filePath(QStringLiteral("named-studio"));
        QVERIFY(makeOlder(studio, source_, 3));
        const QString head = [&] { RawDb raw(songFile(studio)); return raw.column(QStringLiteral("SELECT head_revision FROM branches")).value(0); }();
        QVERIFY(!head.isEmpty());
        const Out s = runWs({"studio", "lock", "add", "--project", u8(studio), "--kind", "track", "--track", "1", "--base-revision", u8(head)});
        QVERIFY2(has(s.err, "upgraded from version 3 to "), (s.out + s.err).c_str());
    }

    // MG-4947: a song whose recorded upgrade steps were altered is refused before the first step: no byte changes, no
    // safety copy is made, and with the record put right it opens and is upgraded.
    void alteredStepsChangeNothing() {
        const QString hash = QStringLiteral("(SELECT sha256 FROM schema_migrations WHERE version = 1)");
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            const QString dir = tmp_.filePath(QStringLiteral("altered-%1").arg(version));
            QVERIFY(makeOlder(dir, source_, version));
            QString was;
            {
                RawDb raw(songFile(dir));
                was = raw.column(QStringLiteral("SELECT ") + hash).value(0);
                QVERIFY(raw.exec(QStringLiteral("UPDATE schema_migrations SET sha256 = '%1' WHERE version = 1").arg(QString(64, QLatin1Char('0')))));
            }
            const auto songOnly = [&dir] { return folderState(dir).filter(QStringLiteral("workspace.sqlite ")); };
            const QStringList before = songOnly();
            QCOMPARE(before.size(), 1);
            const Out r = runWs({"backup", u8(dir)});
            QVERIFY(r.code != wscli::kExitOk);
            QVERIFY2(has(r.err, "ws.schema.pin") && has(r.err, "was not upgraded; nothing was changed"), r.err.c_str());
            QCOMPARE(songOnly(), before);
            QVERIFY(!QFileInfo::exists(dir + QStringLiteral("/migration-backups")));
            { RawDb raw(songFile(dir)); QVERIFY(raw.exec(QStringLiteral("UPDATE schema_migrations SET sha256 = '%1' WHERE version = 1").arg(was))); }
            QCOMPARE(runWs({"backup", u8(dir)}).code, wscli::kExitOk);
            QCOMPARE(runWs({"validate", u8(dir)}).code, wscli::kExitOk);
        }
    }

    // MG-4961: a writing command refuses a damaged older song before the safety copy and the first step: no byte changes,
    // the damage and the restore are named. A healthy one is upgraded (upgradedWhenOpened).
    void damagedIsNotUpgraded() {
        const QString headScore = QStringLiteral("SELECT score_hash FROM revisions ORDER BY sequence DESC LIMIT 1");
        const struct { const char* name; const char* sql; const char* said; } damages[] = {
            {"object", "UPDATE blobs SET data = zeroblob(length(data)) WHERE hash = (SELECT score_hash FROM revisions ORDER BY sequence LIMIT 1)", "ws.blob."},
            {"date", "UPDATE branches SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx'", "branches.created_at"}};
        for (const int version : {1, ws::kSchemaVersion - 1})
            for (const auto& damage : damages) {
                const QString dir = tmp_.filePath(QStringLiteral("refused-%1-%2").arg(QString::fromLatin1(damage.name)).arg(version));
                QVERIFY(makeOlder(dir, source_, version));
                { RawDb raw(songFile(dir)); QVERIFY(raw.exec(QString::fromLatin1(damage.sql))); }
                const auto songOnly = [&dir] { return folderState(dir).filter(QStringLiteral("workspace.sqlite ")); };
                const QStringList before = songOnly();
                QCOMPARE(before.size(), 1);
                const std::vector<std::vector<std::string>> writers{
                    {"backup", u8(dir)}, {"compose", u8(dir)}, {"studio", "lock", "add", "--project", u8(dir), "--kind", "track", "--track", "1"}};
                for (const auto& args : writers) {
                    const Out r = runWs(args);
                    const std::string all = r.out + r.err;
                    QVERIFY2(r.code == wscli::kExitValidation, all.c_str());
                    QVERIFY2(has(all, damage.said) && has(all, "neither upgraded nor changed") && has(all, "midigenesis_ws restore"), all.c_str());
                    QCOMPARE(songOnly(), before);
                    QVERIFY(!QFileInfo::exists(dir + QStringLiteral("/migration-backups")));
                }
                QVERIFY(allExit(dir, wscli::kExitValidation));  // the checks answer as before
                if (std::string(damage.name) != "object") continue;
                // Only the first version is damaged: the current one still goes out, the same as from the healthy song.
                const QString mid = tmp_.filePath(QStringLiteral("rescued-%1.mid").arg(version));
                const Out e = runWs({"export", u8(dir), "--out", u8(mid), "--json"});
                QVERIFY2(e.code == wscli::kExitOk, (e.out + e.err).c_str());
                QCOMPARE(QString::fromStdString(e.json()["scoreHash"].asString()), RawDb(source_).column(headScore).value(0));
                QVERIFY(QFileInfo(mid).size() > 0);
                // The damaged version itself is refused, and no file is written.
                const QString first = RawDb(source_).column(QStringLiteral("SELECT id FROM revisions ORDER BY sequence LIMIT 1")).value(0);
                const QString none = tmp_.filePath(QStringLiteral("damaged-%1.mid").arg(version));
                QCOMPARE(runWs({"export", u8(dir), "--revision", u8(first), "--out", u8(none)}).code, wscli::kExitValidation);
                QVERIFY(!QFileInfo::exists(none));
                QCOMPARE(songOnly(), before);
            }
    }

    // MG-4961, MG-4947: the program that last wrote the song was killed, so its journal still lies beside the song file. A
    // refused command changes neither. Without the damage the same song is upgraded, with what stands in the journal.
    void refusedWithJournal(const QString& name, const QString& sql, const char* code) {
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            const QString from = tmp_.filePath(QStringLiteral("%1-from-%2").arg(name).arg(version));
            const QString dir = tmp_.filePath(QStringLiteral("%1-left-%2").arg(name).arg(version));
            QVERIFY(makeOlder(from, source_, version) && leaveJournal(from, dir, sql));
            const QString wal = songFile(dir) + QStringLiteral("-wal");
            const QByteArray song = bytesOf(songFile(dir)), journal = bytesOf(wal);
            QVERIFY(!song.isEmpty() && !journal.isEmpty());
            for (const auto& args : std::vector<std::vector<std::string>>{{"backup", u8(dir)}, {"compose", u8(dir)}}) {
                const Out r = runWs(args);
                QVERIFY2(r.code != wscli::kExitOk && has(r.out + r.err, code), (r.out + r.err).c_str());
                QVERIFY2(bytesOf(songFile(dir)) == song, "the song file changed");
                QVERIFY2(bytesOf(wal) == journal, "the journal changed");
                QVERIFY(!QFileInfo::exists(dir + QStringLiteral("/migration-backups")));
            }
            const QString good = tmp_.filePath(QStringLiteral("%1-good-%2").arg(name).arg(version));
            QVERIFY(makeOlder(from + QStringLiteral("-2"), source_, version) &&
                    leaveJournal(from + QStringLiteral("-2"), good, QStringLiteral("UPDATE workspace SET title = 'From the journal'")));
            const Out r = runWs({"backup", u8(good)});
            QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
            QCOMPARE(RawDb(songFile(good)).column(QStringLiteral("SELECT title FROM workspace")).value(0), QStringLiteral("From the journal"));
        }
    }
    void damagedKeepsJournal() {
        refusedWithJournal(QStringLiteral("damaged"), QStringLiteral("UPDATE branches SET created_at = 'xxxxxxxxxxxxxxxxxxxxxxxx'"), "ws.health.corrupt");
    }
    void alteredKeepsJournal() {
        refusedWithJournal(QStringLiteral("steps"), QStringLiteral("DELETE FROM schema_migrations WHERE version = 1"), "ws.schema.pin");
    }

    // MG-4961: a program stopped while it wrote with a rollback journal. No reading open can read the song then; a command
    // that writes still heals it, checks it and upgrades it.
    void leftRollbackJournalIsHealed() {
        const QString from = tmp_.filePath(QStringLiteral("rollback-from")), dir = tmp_.filePath(QStringLiteral("rollback"));
        QVERIFY(makeOlder(from, source_, 3) && QDir().mkpath(dir));
        {
            RawDb raw(songFile(from));
            QVERIFY(raw.exec(QStringLiteral("PRAGMA journal_mode = DELETE")) && raw.exec(QStringLiteral("PRAGMA cache_size = 5")));
            QVERIFY(raw.exec(QStringLiteral("BEGIN")) && raw.exec(QStringLiteral("CREATE TABLE filler (x BLOB)")));
            QVERIFY(raw.exec(QStringLiteral("INSERT INTO filler WITH RECURSIVE n(i) AS (SELECT 1 UNION ALL SELECT i + 1 FROM n WHERE i < 400) "
                                            "SELECT randomblob(3000) FROM n")));
            QVERIFY(QFile::copy(songFile(from), songFile(dir)));
            QVERIFY(QFile::copy(songFile(from) + QStringLiteral("-journal"), songFile(dir) + QStringLiteral("-journal")));
            QVERIFY(raw.exec(QStringLiteral("ROLLBACK")));
        }
        QVERIFY(QFileInfo(songFile(dir)).size() > QFileInfo(songFile(from)).size());  // the stopped change is half in the file
        QVERIFY(!ws::SqliteWorkspaceStore::open(u8(songFile(dir)), [] { ws::SqliteOptions o; o.readOnly = o.integrityCheckOnly = true; return o; }()).ok());
        const Out r = runWs({"backup", u8(dir)});
        QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
        QCOMPARE(runWs({"validate", u8(dir)}).code, wscli::kExitOk);
    }

    // MG-5015: a song of this program's format whose damage stops a check. health and validate name the damage; backup and
    // the check before a write refuse exactly as before: with the error of the check.
    void damageThatStopsACheck() {
        for (const bool page : {true, false}) {
            const QString dir = tmp_.filePath(page ? QStringLiteral("stops-page") : QStringLiteral("stops-table"));
            QVERIFY(makeSong(dir));
            if (page) {  // the first page of a table with links is destroyed
                int root = 0, size = 0;
                {
                    RawDb raw(songFile(dir));
                    QVERIFY(raw.exec(QStringLiteral("PRAGMA journal_mode = DELETE")));
                    root = raw.column(QStringLiteral("SELECT rootpage FROM sqlite_master WHERE type = 'table' AND name = 'proposals'")).value(0).toInt();
                    size = raw.column(QStringLiteral("PRAGMA page_size")).value(0).toInt();
                }
                QVERIFY(root > 1 && size > 0);
                QFile f(songFile(dir));
                QVERIFY(f.open(QIODevice::ReadWrite) && f.seek(qint64(root - 1) * size));
                QCOMPARE(f.write(QByteArray(size, '\0')), qint64(size));
            } else {  // a table is gone
                RawDb raw(songFile(dir));
                QVERIFY(raw.exec(QStringLiteral("DROP TABLE prompt_history")));
            }
            std::string said;
            QVERIFY(allExit(dir, wscli::kExitValidation, &said));
            const std::vector<const char*> named = page ? std::vector<const char*>{"integrity_check: ", "foreign_key_check: could not be finished (ws.store.corrupt)"}
                                                        : std::vector<const char*>{"record_check: could not read prompt_history.created_at (ws.store.sql)"};
            for (const char* part : named) QVERIFY2(has(said, part), (std::string(part) + " | " + said).c_str());
            for (const char* never : {"could not be checked", "lose other programs", "integrity_unknown"})
                QVERIFY2(!has(said, never), (std::string(never) + " | " + said).c_str());
            QCOMPARE(QString::fromStdString(runWs({"health", u8(dir), "--json"}).json()["integrity"].asString()), QStringLiteral("problems"));

            // Unchanged: the check that backup, restore and a write rely on is an error, and each of them refuses.
            {
                ws::SqliteOptions o;
                o.readOnly = true;
                auto store = ws::SqliteWorkspaceStore::open(u8(songFile(dir)), o);
                QVERIFY(store.ok());
                const auto strict = store.value()->integrityProblems();
                QVERIFY(!strict.ok());
                QCOMPARE(QString::fromStdString(strict.error().code), page ? QStringLiteral("ws.store.corrupt") : QStringLiteral("ws.store.sql"));
                ws::HealthGuardedStore guard(*store.value(), [] { return std::optional<std::uint64_t>(1ull << 40); });
                const Status write = ws::recheckBeforeWrite(guard, *store.value());
                QVERIFY(!write.ok());
                QCOMPARE(QString::fromStdString(write.error().code), QStringLiteral("ws.health.integrity_unknown"));
            }
            const Out backup = runWs({"backup", u8(dir)});
            QVERIFY2(backup.code != wscli::kExitOk, backup.out.c_str());
            QDirIterator left(dir, {QStringLiteral("backup.sqlite"), QStringLiteral("manifest.json")}, QDir::Files, QDirIterator::Subdirectories);
            QVERIFY(!left.hasNext());
        }
    }

    // MG-4961: a destroyed page in an old stored object, or a link to an object that is gone: the song is refused, and the
    // export that the refusal names gives the current version, the same as from the healthy song.
    void exportReadsAroundDamage() {
        const QString headScore = RawDb(source_).column(QStringLiteral("SELECT score_hash FROM revisions ORDER BY sequence DESC LIMIT 1")).value(0);
        QVERIFY(!headScore.isEmpty());
        for (const int version : {1, ws::kSchemaVersion - 1})
            for (const bool page : {true, false}) {
                const QString name = QStringLiteral("%1-%2").arg(page ? QStringLiteral("page") : QStringLiteral("link")).arg(version);
                const QString dir = tmp_.filePath(QStringLiteral("around-") + name);
                QVERIFY(makeOlder(dir, source_, version));
                {
                    RawDb raw(songFile(dir));
                    // An old object of 60,000 letters Q fills pages of its own; or the first version's score goes.
                    QVERIFY(raw.exec(page ? QStringLiteral("INSERT INTO blobs (hash, kind, size, data, created_at) SELECT '%1', 'draft', 60000, "
                                                           "CAST(replace(hex(zeroblob(30000)), '0', 'Q') AS BLOB), '2026-01-01T00:00:00.000Z'")
                                                .arg(QString(64, QLatin1Char('a')))
                                          : QStringLiteral("DELETE FROM blobs WHERE hash = (SELECT score_hash FROM revisions ORDER BY sequence LIMIT 1)")));
                }
                if (page) {
                    QByteArray all = bytesOf(songFile(dir));
                    const qsizetype size = 4096, at = all.indexOf(QByteArray(int(size) - 4, 'Q'));
                    QVERIFY(at > size && all.size() % size == 0);
                    // The first whole page of the letters: four bytes name the next page, the rest is content.
                    qsizetype start = ((at + size - 1) / size) * size;
                    while (start < all.size() && all.mid(start + 4, size - 4) != QByteArray(int(size) - 4, 'Q')) start += size;
                    QVERIFY(start < all.size());
                    QFile f(songFile(dir));
                    QVERIFY(f.open(QIODevice::ReadWrite) && f.seek(start));
                    QCOMPARE(f.write(QByteArray(size, '\0')), qint64(size));
                }
                const QStringList before = folderState(dir);
                const Out refused = runWs({"backup", u8(dir)});
                QVERIFY2(refused.code == wscli::kExitValidation && has(refused.out + refused.err, "midigenesis_ws export"), (refused.out + refused.err).c_str());
                std::string said;
                QVERIFY(allExit(dir, wscli::kExitValidation, &said));
                QVERIFY2(has(said, "Without a backup, midigenesis_ws export DIR --out FILE.mid"), said.c_str());
                const QString mid = tmp_.filePath(name + QStringLiteral(".mid"));
                const Out e = runWs({"export", u8(dir), "--out", u8(mid), "--json"});
                QVERIFY2(e.code == wscli::kExitOk, (e.out + e.err).c_str());
                QCOMPARE(QString::fromStdString(e.json()["scoreHash"].asString()), headScore);
                QVERIFY(QFileInfo(mid).size() > 0);
                const auto songOnly = [](const QStringList& all) { return all.filter(QStringLiteral("workspace.sqlite ")); };
                QCOMPARE(songOnly(folderState(dir)), songOnly(before));
            }
    }

    // MG-4961: a write-protected older song is exported too: its temporary copy may be changed, the song may not.
    void writeProtectedIsExported() {
        const QString dir = tmp_.filePath(QStringLiteral("protected-song")), mid = tmp_.filePath(QStringLiteral("protected-song.mid"));
        QVERIFY(makeOlder(dir, source_, 3));
        const QStringList before = folderState(dir);
        const auto all = QFile::permissions(songFile(dir));
        QVERIFY(QFile::setPermissions(songFile(dir), QFileDevice::ReadOwner | QFileDevice::ReadUser));
        const Out e = runWs({"export", u8(dir), "--out", u8(mid), "--json"});
        const bool still = !(QFile::permissions(songFile(dir)) & QFileDevice::WriteOwner);
        QVERIFY(QFile::setPermissions(songFile(dir), all));
        QVERIFY2(e.code == wscli::kExitOk, (e.out + e.err).c_str());
        QVERIFY(still && QFileInfo(mid).size() > 0);
        QCOMPARE(folderState(dir), before);
    }

    // MG-4947: a record of the upgrades that can't be read to its end is damage; nobody is told that it was changed.
    void unreadableStepsAreDamage() {
        const QString dir = tmp_.filePath(QStringLiteral("steps-unreadable"));
        QVERIFY(makeOlder(dir, source_, ws::kSchemaVersion - 1));
        int root = 0;
        {
            RawDb raw(songFile(dir));
            root = raw.column(QStringLiteral("SELECT rootpage FROM sqlite_master WHERE name = 'schema_migrations'")).value(0).toInt();
        }
        QVERIFY(root > 1);
        // The second row of the table's one page: its header now claims to be longer than the row.
        const QByteArray all = bytesOf(songFile(dir));
        const auto at = [&all](qsizetype i) { return static_cast<unsigned char>(all.at(i)); };
        const qsizetype page = qsizetype(root - 1) * 4096;
        QCOMPARE(int(at(page)), 0x0d);  // a leaf of a table
        qsizetype cell = page + at(page + 10) * 256 + at(page + 11);
        for (int k = 0; k < 2; ++k) {  // past the row's length and number
            while (at(cell) & 0x80) ++cell;
            ++cell;
        }
        {
            QFile f(songFile(dir));
            QVERIFY(f.open(QIODevice::ReadWrite) && f.seek(cell));
            QCOMPARE(f.write("\xff\x7f", 2), qint64(2));
        }
        const QByteArray before = bytesOf(songFile(dir));
        std::string said;
        QVERIFY(allExit(dir, wscli::kExitValidation, &said));
        // Unreadable, not altered: neither sentence about an altered record ("nothing was changed" is said, and is right).
        const auto altered = [](const std::string& text) { return has(text, "earlier upgrades was changed") || has(text, "ws.schema.pin"); };
        QVERIFY2(has(said, "upgrade steps: ws.store.corrupt") && !altered(said), said.c_str());
        const Out r = runWs({"backup", u8(dir)});
        const std::string all2 = r.out + r.err;
        QVERIFY2(r.code == wscli::kExitValidation && has(all2, "ws.health.corrupt") && !altered(all2), all2.c_str());
        QCOMPARE(bytesOf(songFile(dir)), before);
    }

    // MG-4961: the upgraded copy that an export of an older song reads lies in the temporary folder, never in the song's own,
    // and is gone afterwards, also when the export fails after the copy was made.
    void exportCopyIsRemoved() {
        const QString song = tmp_.filePath(QStringLiteral("copied")), altered = tmp_.filePath(QStringLiteral("copied-altered"));
        const QString temp = tmp_.filePath(QStringLiteral("temp")), noFolder = tmp_.filePath(QStringLiteral("no-folder"));
        const QString asFolder = tmp_.filePath(QStringLiteral("folder.mid"));
        QVERIFY(makeOlder(song, source_, 3) && makeOlder(altered, source_, 3));
        { RawDb raw(songFile(song)); QVERIFY(raw.exec(QStringLiteral("UPDATE blobs SET data = zeroblob(length(data)) WHERE hash = (SELECT score_hash FROM revisions ORDER BY sequence LIMIT 1)"))); }
        { RawDb raw(songFile(altered)); QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version = 1"))); }
        const QString first = RawDb(source_).column(QStringLiteral("SELECT id FROM revisions ORDER BY sequence LIMIT 1")).value(0);
        QVERIFY(QDir().mkpath(temp) && QDir().mkpath(asFolder));
        { QFile f(noFolder); QVERIFY(f.open(QIODevice::WriteOnly)); }
        const QStringList before = folderState(song), beforeAltered = folderState(altered);
        const QString out = tmp_.filePath(QStringLiteral("copied.mid")), none = tmp_.filePath(QStringLiteral("copied-none.mid"));
        {
            const TempFolder here(temp);
            const struct { std::vector<std::string> args; int code; } exports[] = {
                {{"export", u8(song), "--out", u8(out)}, wscli::kExitOk},
                {{"export", u8(song), "--revision", u8(first), "--out", u8(none)}, wscli::kExitValidation},  // damaged itself
                {{"export", u8(song), "--out", u8(asFolder), "--overwrite"}, wscli::kExitIo},                // cannot be written
                {{"export", u8(altered), "--out", u8(none)}, -1}};                                            // the copy cannot be upgraded
            for (const auto& e : exports) {
                const Out r = runWs(e.args);
                const std::string said = r.out + r.err;
                QVERIFY2(e.code < 0 ? r.code != wscli::kExitOk : r.code == e.code, said.c_str());
                const QStringList left = QDir(temp).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot);
                QVERIFY2(left.isEmpty(), qPrintable(left.join(QLatin1Char(' '))));
            }
        }
        QVERIFY(QFileInfo(out).size() > 0 && !QFileInfo::exists(none));
        {
            // Without a temporary folder there is no copy, and none is made beside the song instead.
            const TempFolder nowhere(noFolder);
            const Out r = runWs({"export", u8(song), "--out", u8(none)});
            QVERIFY2(r.code != wscli::kExitOk && has(r.err, "studio.io.scratch"), (r.out + r.err).c_str());
            QVERIFY(!QFileInfo::exists(none));
        }
        QCOMPARE(folderState(song), before);
        QCOMPARE(folderState(altered), beforeAltered);
    }

    // MG-4946: the library finds an older song where it remembers it, also when a copy that this program can read lies in
    // another folder, and lists it with its title and versions. No song is upgraded.
    void libraryFindsOlderSong() {
        const QString root = tmp_.filePath(QStringLiteral("library"));
        const QString song = root + QStringLiteral("/song"), copy = root + QStringLiteral("/copy");
        const std::string index = u8(tmp_.filePath(QStringLiteral("library.json")));
        const auto entry = [&index] {
            const Json entries = runWs({"library", "list", "--index", index, "--json"}).json()["entries"];
            return entries.size() == 1 ? entries.asArray().front() : Json();
        };
        const std::vector<std::string> rebuild{"library", "rebuild", "--index", index, "--root", u8(root), "--json"};
        QVERIFY(QDir().mkpath(song) && QFile::copy(source_, songFile(song)));
        QCOMPARE(runWs(rebuild).code, wscli::kExitOk);
        const Json now = entry();
        const std::string id = now["id"].asString();
        QVERIFY(!id.empty() && now["versions"].asInt() == 3);
        const std::vector<std::string> resolve{"library", "resolve", id, "--index", index, "--root", u8(root), "--json"};
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            QVERIFY(QDir(song).removeRecursively() && makeOlder(song, source_, version));
            const QStringList before = folderState(song);
            Out r = runWs(resolve);  // alone: found, not "missing"
            QVERIFY2(r.code == wscli::kExitOk, (r.out + r.err).c_str());
            QCOMPARE(QString::fromStdString(r.json()["kind"].asString()), QStringLiteral("found"));
            QVERIFY(QDir().mkpath(copy) && QFile::copy(source_, songFile(copy)));
            r = runWs(resolve);  // a copy that this program can read: listed, not chosen
            QCOMPARE(QString::fromStdString(r.json()["kind"].asString()), QStringLiteral("found"));
            QVERIFY(QString::fromStdString(r.json()["path"].asString()).endsWith(QStringLiteral("song")));
            QCOMPARE(r.json()["candidates"].size(), std::size_t{1});
            QVERIFY(QDir(copy).removeRecursively());
            QCOMPARE(runWs(rebuild).code, wscli::kExitOk);  // a new library: listed, not unreadable or missing
            const Json older = entry();
            for (const char* fact : {"state", "title", "versions", "branches", "headSequence", "lastCommit"})
                QVERIFY2(older[fact].dump() == now[fact].dump(), fact);
            QCOMPARE(folderState(song), before);
            std::string other = id;  // another older song at that place is never taken for the one asked for
            other.back() = other.back() == '0' ? '1' : '0';
            { RawDb raw(songFile(song)); QVERIFY(raw.exec(QStringLiteral("UPDATE workspace SET uuid = '%1'").arg(QString::fromStdString(other)))); }
            r = runWs(resolve);
            QCOMPARE(r.code, wscli::kExitRefused);
            QVERIFY(r.json()["kind"].asString() == "missing" && r.json()["oldPathRejected"].asBool());
        }
    }

    void damagedStillExitsFive() {
        const QString wrongBytes = QStringLiteral("UPDATE blobs SET data = zeroblob(length(data)) WHERE hash = (SELECT min(hash) FROM blobs)");
        // This format.
        const QString now = tmp_.filePath(QStringLiteral("damaged-now"));
        QVERIFY(makeSong(now));
        { RawDb raw(songFile(now)); QVERIFY(raw.exec(wrongBytes)); }
        QVERIFY(allExit(now, wscli::kExitValidation));
        for (const int version : {1, 5, ws::kSchemaVersion - 1}) {
            // An older format with a stored object that lost its bytes.
            const QString object = tmp_.filePath(QStringLiteral("damaged-object-%1").arg(version));
            QVERIFY(makeOlder(object, source_, version));
            { RawDb raw(songFile(object)); QVERIFY(raw.exec(wrongBytes)); }
            std::string said;
            QVERIFY(allExit(object, wscli::kExitValidation, &said));
            QVERIFY(!has(said, "not damaged"));
            QVERIFY(has(said, "ws.blob."));
            // An older format whose recorded upgrade steps were altered: the upgrade would refuse it.
            const QString steps = tmp_.filePath(QStringLiteral("damaged-steps-%1").arg(version));
            QVERIFY(makeOlder(steps, source_, version));
            { RawDb raw(songFile(steps)); QVERIFY(raw.exec(QStringLiteral("DELETE FROM schema_migrations WHERE version = 1"))); }
            said.clear();
            QVERIFY(allExit(steps, wscli::kExitValidation, &said));
            QVERIFY(has(said, "upgrade steps") && !has(said, "midigenesis_ws export"));  // that export is refused
        }
        // An older file with a destroyed page: the check of the links stops at it. What was found is still named, with the
        // older format.
        for (const int version : {1, ws::kSchemaVersion - 1}) {
            const QString page = tmp_.filePath(QStringLiteral("damaged-page-%1").arg(version));
            QVERIFY(makeOlder(page, source_, version));
            int root = 0, size = 0;
            {
                RawDb raw(songFile(page));
                root = raw.column(QStringLiteral("SELECT rootpage FROM sqlite_master WHERE type = 'table' AND name = 'revisions'")).value(0).toInt();
                size = raw.column(QStringLiteral("PRAGMA page_size")).value(0).toInt();
            }
            QVERIFY(root > 1 && size > 0);
            {
                QFile f(songFile(page));
                QVERIFY(f.open(QIODevice::ReadWrite) && f.seek(qint64(root - 1) * size));
                QCOMPARE(f.write(QByteArray(size, '\0')), qint64(size));
            }
            std::string said;
            QVERIFY(allExit(page, wscli::kExitValidation, &said));
            for (const char* part : {"integrity_check: ", "could not be finished (ws.store.corrupt)", "older format", "the song file is damaged", "restore"})
                QVERIFY2(has(said, part), (std::string(part) + " | " + said).c_str());
            for (const char* never : {"No damage found", "export an intact", "could not be opened", "could not be checked"})
                QVERIFY2(!has(said, never), (std::string(never) + " | " + said).c_str());
        }
        // An older file cut off in the middle.
        const QString cut = tmp_.filePath(QStringLiteral("damaged-cut"));
        QVERIFY(makeOlder(cut, source_, 3));
        QFile f(songFile(cut));
        QVERIFY(f.resize(f.size() / 2 / 4096 * 4096));
        for (const char* helper : {"-wal", "-shm"}) QFile::remove(songFile(cut) + QString::fromLatin1(helper));
        std::string said;
        QVERIFY(allExit(cut, wscli::kExitValidation, &said));
        QVERIFY(!has(said, "No damage found") && has(said, "restore"));
    }

    void newerFormatIsRefused() {
        const QString dir = tmp_.filePath(QStringLiteral("newer"));
        QVERIFY(makeSong(dir));
        { RawDb raw(songFile(dir)); QVERIFY(raw.exec(QStringLiteral("PRAGMA user_version = %1").arg(ws::kSchemaVersion + 1))); }
        std::string said;
        QVERIFY(allExit(dir, wscli::kExitRefused, &said));
        QVERIFY(has(said, "ws.schema.newer"));
        QVERIFY(!has(said, "restore"));
    }
};

MG_QTEST_GUILESS_MAIN(mg4909_older_format, TestMg4909OlderFormat)
#include "test_mg4909_older_format.moc"
