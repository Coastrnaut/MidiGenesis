// MG-349: restore verification on real SQLite files. A backup (MG-347) of a workspace with 30 versions is verified
// (every version decoded with all content it refers to) and restored into a new folder while the original stays open:
// the restored workspace has every version id with the same content hash, the same head and a workspace.restored event;
// the original's database file (journal folded before each measurement), history, heads and event count are unchanged,
// and so are the backup folder's files. Injected damage is refused before any workspace appears: flipped bytes
// (ws.backup.hash), a truncated copy, an altered manifest (ws.backup.mismatch), a version's score content removed on a
// raw connection with the manifest rewritten to match (refused by the integrity or content check), a newer schema
// (ws.restore.schema) and an existing target (ws.restore.exists); no target or staging folder remains. Corruptions are
// test-injected; no media fault is claimed.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Restore";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 16; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 48 + (i + offset) % 36;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitVersions(WorkspaceService& svc, int count, int from) {
    for (int i = 0; i < count; ++i) {
        auto head = svc.snapshot("main");
        if (!head.ok()) return false;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(scoreWith(from + i)).value();
        r.reason = "edit " + std::to_string(from + i);
        if (!svc.commit(r, Actor::user()).ok()) return false;
    }
    return true;
}

QByteArray fileHash(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex();
}

struct History {
    std::vector<std::pair<std::string, std::string>> versions;  // id, envelope hash
    std::string head;
    std::size_t events = 0;
    bool operator==(const History&) const = default;
};

History historyOf(WorkspaceService& svc, WorkspaceStore& store) {
    History h;
    auto list = svc.history("main", kMaxHistoryLimit);
    if (list.ok())
        for (const auto& v : list.value()) h.versions.emplace_back(v.record.id.str(), v.record.envelopeHash);
    auto head = svc.snapshot("main");
    if (head.ok()) h.head = head->revision.id.str();
    auto rd = store.read();
    if (rd.ok()) {
        auto ev = rd.value()->events(1000000);
        if (ev.ok()) h.events = ev->size();
    }
    return h;
}

void rewriteManifest(const std::string& dir, const BackupManifest& m) {
    const QString p = QString::fromStdString(dir) + "/" + kBackupManifestFile;
    QFile::remove(p);
    QFile f(p);
    if (f.open(QIODevice::WriteOnly)) f.write(QByteArray::fromStdString(manifestToJson(m)));
}

QStringList entries(const QString& dir) { return QDir(dir).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot); }

}  // namespace

class TestWorkspaceRestore : public QObject {
    Q_OBJECT
private slots:
    void restoreIntoNewWorkspace();
    void damagedBackupsRefused();
};

void TestWorkspaceRestore::restoreIntoNewWorkspace() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString db = dir.filePath("song/workspace.sqlite");
    QVERIFY(QDir().mkpath(dir.filePath("song")));
    auto store = SqliteWorkspaceStore::open(db.toStdString());
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok() && commitVersions(svc.value(), 30, 0));
    BackupRequest req;
    req.root = dir.filePath("backups").toStdString();
    auto backup = createBackup(*store.value(), req, sqliteStoreOpener());
    QVERIFY(backup.ok());

    const History before = historyOf(svc.value(), *store.value());
    QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
    const QByteArray originalHash = fileHash(db);
    const QByteArray backupDbHash = fileHash(QString::fromStdString(backup->directory) + "/" + kBackupDatabaseFile);
    const QByteArray backupManifestHash = fileHash(QString::fromStdString(backup->directory) + "/" + kBackupManifestFile);

    auto check = verifyBackupForRestore(backup->directory, sqliteStoreOpener());
    QVERIFY(check.ok());
    QCOMPARE(check->versionsChecked, before.versions.size());
    const QString target = dir.filePath("restored/song-copy");
    auto restored = restoreBackupAsNewWorkspace(backup->directory, target.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    if (!restored.ok()) qWarning() << restored.error().code.c_str() << restored.error().message.c_str();
    QVERIFY(restored.ok());
    QCOMPARE(entries(dir.filePath("restored")), QStringList({"song-copy"}));  // no staging folder left

    // The restored workspace: every version with the same content, same head, the restore event.
    {
        auto rs = SqliteWorkspaceStore::open(((target + "/" + kDatabaseFileName)).toStdString());
        QVERIFY(rs.ok());
        auto rsvc = WorkspaceService::open(*rs.value());
        QVERIFY(rsvc.ok());
        const History copy = historyOf(rsvc.value(), *rs.value());
        QCOMPARE(copy.versions, before.versions);
        QCOMPARE(copy.head, before.head);
        QCOMPARE(QString::fromStdString(restored->head), QString::fromStdString(before.head));
        auto ev = rs.value()->read().value()->events(5);
        QVERIFY(ev.ok() && !ev->empty() && ev->front().kind == "workspace.restored");
        QVERIFY(ev->front().payload.find(backup->manifest.backupId) != std::string::npos);
    }
    // The original and the backup are unchanged.
    QVERIFY(historyOf(svc.value(), *store.value()) == before);
    QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
    QCOMPARE(fileHash(db), originalHash);
    QCOMPARE(fileHash(QString::fromStdString(backup->directory) + "/" + kBackupDatabaseFile), backupDbHash);
    QCOMPARE(fileHash(QString::fromStdString(backup->directory) + "/" + kBackupManifestFile), backupManifestHash);
    // An existing target is refused.
    auto again = restoreBackupAsNewWorkspace(backup->directory, target.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    QVERIFY(!again.ok());
    QCOMPARE(QString::fromStdString(again.error().code), QStringLiteral("ws.restore.exists"));
}

void TestWorkspaceRestore::damagedBackupsRefused() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir().mkpath(dir.filePath("song")));
    const QString db = dir.filePath("song/workspace.sqlite");
    auto store = SqliteWorkspaceStore::open(db.toStdString());
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok() && commitVersions(svc.value(), 8, 0));
    const History before = historyOf(svc.value(), *store.value());
    int n = 0;
    auto freshBackup = [&]() {
        BackupRequest req;
        req.root = dir.filePath("backups").toStdString();
        req.now = UtcTime{utcNow().ms + 1000 * (++n)};
        return createBackup(*store.value(), req, sqliteStoreOpener());
    };
    auto refused = [&](const std::string& backupDir, const QString& code) {
        const QString target = dir.filePath(QStringLiteral("restored-%1").arg(n));
        auto r = restoreBackupAsNewWorkspace(backupDir, target.toStdString(), kDatabaseFileName, sqliteStoreOpener());
        if (r.ok()) return QStringLiteral("restore succeeded");
        qInfo("MG-349 damaged backup %d refused: %s", n, r.error().code.c_str());
        if (!code.isEmpty() && QString::fromStdString(r.error().code) != code) return QString::fromStdString(r.error().code + ": " + r.error().message);
        if (QDir(target).exists()) return QStringLiteral("target left behind");
        for (const auto& e : entries(dir.path()))
            if (e.startsWith(".restoring-")) return QStringLiteral("staging left behind");
        return QString();
    };
    const QString dbName = kBackupDatabaseFile;

    // 1. Flipped bytes.
    auto b1 = freshBackup();
    QVERIFY(b1.ok());
    {
        QFile f(QString::fromStdString(b1->directory) + "/" + dbName);
        QVERIFY(f.open(QIODevice::ReadWrite));
        QByteArray all = f.readAll();
        for (qsizetype i = all.size() / 2; i < all.size() / 2 + 32; ++i) all[i] = static_cast<char>(all[i] ^ 0x5a);
        f.seek(0);
        f.write(all);
    }
    QCOMPARE(refused(b1->directory, "ws.backup.hash"), QString());
    // 2. Truncated copy.
    auto b2 = freshBackup();
    QVERIFY(b2.ok());
    {
        QFile f(QString::fromStdString(b2->directory) + "/" + dbName);
        QVERIFY(f.open(QIODevice::ReadWrite));
        QVERIFY(f.resize(f.size() / 2));
    }
    QCOMPARE(refused(b2->directory, "ws.backup.hash"), QString());
    // 3. Altered manifest (one version dropped).
    auto b3 = freshBackup();
    QVERIFY(b3.ok());
    {
        BackupManifest m = b3->manifest;
        m.snapshot.revisions.erase(m.snapshot.revisions.begin());
        rewriteManifest(b3->directory, m);
    }
    QCOMPARE(refused(b3->directory, "ws.backup.mismatch"), QString());
    // 4. A version's score content removed on a raw connection; the manifest is rewritten to match the damaged copy.
    auto b4 = freshBackup();
    QVERIFY(b4.ok());
    {
        const QString copy = QString::fromStdString(b4->directory) + "/" + dbName;
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg_restore_damage"));
            raw.setDatabaseName(copy);
            QVERIFY(raw.open());
            QSqlQuery q(raw);
            QVERIFY(q.exec(QStringLiteral("PRAGMA foreign_keys=OFF")));
            QVERIFY(q.exec(QStringLiteral("DELETE FROM blobs WHERE rowid = (SELECT rowid FROM blobs WHERE kind = 'score' LIMIT 1)")));
            QCOMPARE(q.numRowsAffected(), 1);
            raw.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("mg_restore_damage"));
        BackupManifest m = b4->manifest;
        auto hash = mg::sha256File(copy.toStdString());
        QVERIFY(hash.ok());
        m.fileSha256 = hash->first;
        m.fileBytes = hash->second;
        SqliteOptions ro;
        ro.readOnly = true;
        auto damaged = SqliteWorkspaceStore::open(copy.toStdString(), ro);
        QVERIFY(damaged.ok());
        auto summary = summarizeSnapshot(*damaged.value()->read().value());
        QVERIFY(summary.ok());
        m.snapshot = summary.value();
        damaged.value().reset();
        rewriteManifest(b4->directory, m);
    }
    QCOMPARE(refused(b4->directory, QString()), QString());  // integrity (foreign keys) or content: refused either way
    // 5. Newer schema.
    auto b5 = freshBackup();
    QVERIFY(b5.ok());
    {
        BackupManifest m = b5->manifest;
        m.snapshot.schemaVersion = kSchemaVersion + 1;
        rewriteManifest(b5->directory, m);
    }
    QCOMPARE(refused(b5->directory, "ws.restore.schema"), QString());
    // The original was never touched.
    QVERIFY(historyOf(svc.value(), *store.value()) == before);
}

MG_QTEST_GUILESS_MAIN(test_workspace_restore, TestWorkspaceRestore)
#include "test_workspace_restore.moc"
