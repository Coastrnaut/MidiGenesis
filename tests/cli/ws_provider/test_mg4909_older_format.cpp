// MG-4909: `midigenesis_ws health` and `validate` do not call a healthy song of an older format damaged. For every older
// schema a song with several versions is built from the embedded migrations and the rows of a song of this build: both
// commands exit 0, say that it is older, not damaged and when it is upgraded, and leave the folder byte for byte as it
// was. A damaged song, of this format and of an older one, still exits 5; a newer one is refused (exit 7).
// In process through the command line's entry. Planted: the older format counted as damage again; its check left out.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "ws_cli.h"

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
            QVERIFY(has(said, "the history is checked after the upgrade"));  // the limit of this check, where the person reads it
            QVERIFY(has(said, "not damaged; it is upgraded when you next open it, and a safety copy is made first"));
            for (const char* never : {"integrity check (", "restore", "recover", "do not keep editing", "problem:"}) QVERIFY2(!has(said, never), never);
            for (const char* verb : {"health", "validate"}) {
                const Json j = runWs({verb, u8(dir), "--json"}).json();
                QVERIFY(j["ok"].asBool());
                QVERIFY(has(j["olderFormat"]["message"].asString(), "the history is checked after the upgrade"));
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

    // MG-4911: the upgrade and its safety copy are named once, on the error stream, and a command that only reads says
    // what upgrades the song.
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
        QVERIFY2(has(first.err, "upgraded from format 3 to ") && first.err.find(u8(copies.front())) != std::string::npos, first.err.c_str());
        const Out second = runWs({"backup", u8(dir)});
        QCOMPARE(second.code, wscli::kExitOk);
        QVERIFY(!has(second.err, "upgraded"));
        // The command that the note names works.
        const QString back = tmp_.filePath(QStringLiteral("named-back"));
        const Out restored = runWs({"restore", u8(dir + QStringLiteral("/migration-backups/") + copies.front()), "--into", u8(back)});
        QVERIFY2(restored.code == wscli::kExitOk, restored.err.c_str());
        // A studio command names it too.
        const QString studio = tmp_.filePath(QStringLiteral("named-studio"));
        QVERIFY(makeOlder(studio, source_, 3));
        const Out s = runWs({"studio", "lock", "add", "--project", u8(studio), "--track", "1"});
        QVERIFY2(has(s.err, "upgraded from format 3 to "), (s.out + s.err).c_str());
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
            QVERIFY(has(said, "upgrade steps"));
        }
        // An older file cut off in the middle.
        const QString cut = tmp_.filePath(QStringLiteral("damaged-cut"));
        QVERIFY(makeOlder(cut, source_, 3));
        QFile f(songFile(cut));
        QVERIFY(f.resize(f.size() / 2 / 4096 * 4096));
        QVERIFY(allExit(cut, wscli::kExitValidation));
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
