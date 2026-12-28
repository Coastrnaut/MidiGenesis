// MG-5245: a virus scanner is still reading the fresh copy when a backup, the copy before an upgrade or a restore gets its final name.
// A second handle holds the copy in the unfinished folder; the holds of 0.5 s and 2 s pass, a longer one is told with the file's name.
#include "mg_test_main.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <thread>

#include "held_file.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;
namespace fs = std::filesystem;
using mg::test::HeldFile;
using mg::test::kHoldsBlock;
using mg::test::Shares;
using Clock = std::chrono::steady_clock;

namespace {

// Opens `file` in the first folder of `root` whose name begins with `prefix`, as soon as it is there.
class Scanner {
public:
    Scanner(fs::path root, std::string prefix, std::string file, std::chrono::milliseconds howLong)
        : thread_([this, root = std::move(root), prefix = std::move(prefix), file = std::move(file), howLong] {
              while (!over_) {
                  std::error_code ec;
                  for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                      if (it->path().filename().string().rfind(prefix, 0) != 0 || !fs::exists(it->path() / file, ec)) continue;
                      held_ = std::make_unique<HeldFile>(it->path() / file, Shares::Everything, howLong);
                      return;
                  }
                  std::this_thread::sleep_for(std::chrono::milliseconds(1));
              }
          }) {}
    ~Scanner() { end(); }
    // Called when the work is done: was the file held, and did the work outlast the hold?
    bool wasInTheWay() {
        const auto now = Clock::now();
        end();
        return held_ && held_->held() && (!kHoldsBlock || now >= held_->until());
    }
    bool held() const { return held_ && held_->held(); }
    void end() {
        over_ = true;
        if (thread_.joinable()) thread_.join();
        if (held_) held_->wait();
    }

private:
    std::atomic<bool> over_{false};
    std::unique_ptr<HeldFile> held_;
    std::thread thread_;
};

QStringList foldersIn(const QString& path) {
    return QDir(path).entryList(QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name);
}
std::string u8(const QString& s) { return s.toStdString(); }

}  // namespace

class TestHeldFolder : public QObject {
    Q_OBJECT

private:
    // A song with a backup of it; `backupError` "" when the backup came about. `caught`, when given, says whether the scanner
    // held the copy at all.
    struct Song {
        QTemporaryDir dir;
        std::string db = u8(dir.filePath("workspace.sqlite"));
        std::string backups = u8(dir.filePath("backups"));
        std::string backup, backupError;
        Song(std::chrono::milliseconds held, bool& inTheWay, bool* caught = nullptr) {
            auto store = SqliteWorkspaceStore::open(db);
            if (!store.ok() || !WorkspaceService::create(*store.value(), "song").ok()) return;
            std::unique_ptr<Scanner> scanner;
            if (held.count() > 0) scanner = std::make_unique<Scanner>(fs::path(backups), ".staging-", "backup.sqlite", held);
            BackupRequest request;
            request.root = backups;
            const auto made = createBackup(*store.value(), request, sqliteStoreOpener());
            inTheWay = !scanner || scanner->wasInTheWay();
            if (caught) *caught = scanner && scanner->held();
            if (made.ok()) backup = made->directory;
            else backupError = made.error().message;
        }
    };

private slots:
    void shortHolds_data() {
        QTest::addColumn<int>("ms");
        QTest::newRow("0.5 s") << 500;
        QTest::newRow("2 s") << 2000;
    }
    void shortHolds() {
        QFETCH(int, ms);
        const std::chrono::milliseconds held(ms);
        // As in upgradeCopy: the scanner thread looks every millisecond, but a busy machine can let it sleep longer than the small
        // copy takes, and then it holds nothing. That says nothing about the product, so each part tries again with a fresh copy,
        // at most 10 times; a copy that was held and still finished before the hold ended fails at once.
        std::unique_ptr<Song> song;
        bool caught = false;
        for (int attempt = 0; attempt < 10 && !caught; ++attempt) {
            bool inTheWay = false;
            song = std::make_unique<Song>(held, inTheWay, &caught);
            QVERIFY2(!song->backup.empty(), song->backupError.c_str());
            if (caught) QVERIFY2(inTheWay, "the hold was not in the way of the backup");
        }
        QVERIFY2(caught, "the scanner never caught the backup in its unfinished folder in 10 tries");

        caught = false;
        for (int attempt = 0; attempt < 10 && !caught; ++attempt) {
            const QString parent = song->dir.filePath(QStringLiteral("restored%1").arg(attempt));
            QDir().mkpath(parent);
            Scanner scanner(fs::path(u8(parent)), ".restoring-", kDatabaseFileName, held);
            const auto restored =
                restoreBackupAsNewWorkspace(song->backup, u8(QDir(parent).filePath("copy")), kDatabaseFileName, sqliteStoreOpener());
            const bool inTheWay = scanner.wasInTheWay();  // the time is taken before the scanner is ended
            QVERIFY2(restored.ok(), restored.ok() ? "" : restored.error().message.c_str());
            if (!scanner.held()) continue;  // the scanner came too late: not a finding
            caught = true;
            QVERIFY2(inTheWay, "the hold was not in the way of the restore");
        }
        QVERIFY2(caught, "the scanner never caught the restore in its unfinished folder in 10 tries");
    }
    void upgradeCopy_data() { shortHolds_data(); }
    void upgradeCopy() {
        QFETCH(int, ms);
        // The scanner thread looks for the unfinished folder every millisecond, but a busy machine can let it sleep longer than
        // the small copy takes, and then it never holds anything. That says nothing about the product, so the case tries again
        // with a fresh song, at most 10 times; a copy that was held and still finished before the hold ended fails at once.
        std::unique_ptr<QTemporaryDir> dir;
        std::optional<decltype(SqliteWorkspaceStore::open(std::string()))> store;
        bool caught = false;
        for (int attempt = 0; attempt < 10 && !caught; ++attempt) {
            store.reset();  // the earlier try's store is closed before its folder goes
            dir = std::make_unique<QTemporaryDir>();
            const std::string db = u8(dir->filePath("workspace.sqlite"));
            QVERIFY(oldSong(QString::fromStdString(db)));
            Scanner scanner(fs::path(u8(dir->filePath(QString::fromLatin1(kMigrationBackupDirectoryName)))), ".staging-", "backup.sqlite",
                            std::chrono::milliseconds(ms));
            store.emplace(SqliteWorkspaceStore::open(db));
            QVERIFY2(store->ok(), store->ok() ? "" : store->error().message.c_str());
            QVERIFY(store->value()->migrationBackup().has_value());
            const bool inTheWay = scanner.wasInTheWay();  // the time is taken before the scanner is ended
            if (!scanner.held()) continue;                 // the scanner came too late: not a finding
            caught = true;
            QVERIFY2(inTheWay, "the hold was not in the way of the copy");
        }
        QVERIFY2(caught, "the scanner never caught the copy in its unfinished folder in 10 tries");
        // The finished copy is read back: a program that lets nobody read it for a moment doesn't make a good copy a bad one.
        for (const auto* part : {kMigrationBackupDatabaseFile, kMigrationBackupManifestFile}) {
            const std::string copy = store->value()->migrationBackup()->directory;
            HeldFile held(mg::pathFromUtf8(copy) / part, Shares::Nothing, std::chrono::milliseconds(ms));
            const auto checked = verifyMigrationBackupFolder(copy);
            QVERIFY2(held.held() && checked.ok(), checked.ok() ? part : checked.error().message.c_str());
        }
    }
    void longHoldNamesTheFile() {
        if (!kHoldsBlock) QSKIP("an open file stops no rename here");
        bool inTheWay = false;
        Song song(std::chrono::milliseconds(6000), inTheWay);
        QVERIFY(song.backup.empty());
        QVERIFY2(song.backupError.find("another program has backup.sqlite open") != std::string::npos, song.backupError.c_str());
        for (const QString& name : foldersIn(QString::fromStdString(song.backups)))
            QVERIFY2(name.startsWith(QLatin1Char('.')), "an unfinished backup has a final name");
    }

private:
    // A song as the version before this one left it.
    static bool oldSong(const QString& path) {
        const QString conn = QStringLiteral("mg5245_old");
        bool ok = false;
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), conn);
            db.setDatabaseName(path);
            ok = db.open();
            QSqlQuery q(db);
            const auto run = [&](const QString& sql) { ok = ok && q.exec(sql); };
            for (const auto& m : migrations()) {
                if (m.version >= kSchemaVersion) break;
                for (const auto& sql : splitSqlStatements(std::string(m.sql))) run(QString::fromStdString(sql));
                run(QStringLiteral("INSERT INTO schema_migrations (version, name, sha256, applied_at) VALUES (%1, '%2', '%3', '2026-01-01T00:00:00.000Z')")
                        .arg(m.version)
                        .arg(QString::fromStdString(std::string(m.name)), QString::fromStdString(std::string(m.sha256))));
            }
            run(QStringLiteral("INSERT INTO workspace (singleton, uuid, schema_version, title, created_at, app_version) VALUES "
                               "(1, 'wsp_0123456789abcdef0123456789abcdef0123', %1, 'Old song', '2026-01-01T00:00:00.000Z', '0.9.0')")
                    .arg(kSchemaVersion - 1));
        }
        QSqlDatabase::removeDatabase(conn);
        return ok;
    }
};

MG_QTEST_GUILESS_MAIN(test_held_folder, TestHeldFolder)
#include "test_held_folder.moc"
