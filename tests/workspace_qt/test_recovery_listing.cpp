// MG-1643 AC-1 (backlog.cap_0231.ac01_recovery_listing): recovery lists the last verified version, a restored backup
// beside its original (labelled with the backup id, openable) and the later work missing from it. Real SQLite files:
// songs/song gets 3 versions, a backup (MG-347), then 3 more versions; the backup is restored as songs/song-restored
// (MG-349). Checks: 1 copy entry beside the original, labelled with the backup id, openable, exactly the 3 later versions
// missing; the last verified version is the original's head; both database files are byte-identical before and after
// (SHA-256); a song with another id beside it is not listed; a damaged song folder beside it is listed as not opening
// with its error code; after the original's newest score content is damaged, the last verified version is the one
// before. Planted faults (a) the listing skips the missing versions and (b) the copy listed in place of the original
// (its head as the last verified version) each fail this test.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

#include <set>
#include <string>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/recovery_listing.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Recovery";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 40 + (i * 3 + offset) % 48;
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

QString dbIn(const QString& folder) { return folder + "/" + QString::fromLatin1(kDatabaseFileName); }

}  // namespace

class TestRecoveryListing : public QObject {
    Q_OBJECT
private slots:
    void listsCopyAndMissingWork();
};

void TestRecoveryListing::listsCopyAndMissingWork() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString songDir = dir.filePath("songs/song");
    QVERIFY(QDir().mkpath(songDir));
    std::set<RevisionId> later;
    RevisionId head, beforeHead;
    std::string headScoreHash;
    std::string backupId;
    {
        auto store = SqliteWorkspaceStore::open(dbIn(songDir).toStdString());
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "song");
        QVERIFY(svc.ok() && commitVersions(svc.value(), 3, 0));
        BackupRequest req;
        req.root = dir.filePath("backups").toStdString();
        auto backup = createBackup(*store.value(), req, sqliteStoreOpener());
        QVERIFY(backup.ok());
        backupId = backup->manifest.backupId;
        QVERIFY(commitVersions(svc.value(), 3, 10));  // the later work the copy lacks
        auto newest = svc->history("main", 3);
        QVERIFY(newest.ok() && newest->size() == 3);
        for (const auto& v : newest.value()) later.insert(v.record.id);
        head = newest.value()[0].record.id;
        beforeHead = newest.value()[1].record.id;
        auto snap = svc->snapshot("main");
        QVERIFY(snap.ok());
        headScoreHash = snap->revision.scoreHash;
        auto restored = restoreBackupAsNewWorkspace(backup->directory, dir.filePath("songs/song-restored").toStdString(), kDatabaseFileName,
                                                    sqliteStoreOpener());
        if (!restored.ok()) qWarning() << restored.error().code.c_str() << restored.error().message.c_str();
        QVERIFY(restored.ok());
        QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
    }  // every store closed

    const QByteArray originalHash = fileHash(dbIn(songDir));
    const QByteArray copyHash = fileHash(dbIn(dir.filePath("songs/song-restored")));
    QVERIFY(!originalHash.isEmpty() && !copyHash.isEmpty());

    // 1. The original and its restored copy.
    auto listing = recoveryListing(songDir.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    if (!listing.ok()) qWarning() << listing.error().code.c_str() << listing.error().message.c_str();
    QVERIFY(listing.ok());
    QVERIFY(listing->lastVerified == head);
    QCOMPARE(listing->copies.size(), std::size_t{1});
    const CopyEntry& copy = listing->copies.front();
    QCOMPARE(QString::fromStdString(copy.folderName), QStringLiteral("song-restored"));
    QVERIFY(copy.openable);
    QVERIFY(copy.errorCode.empty());
    QCOMPARE(QString::fromStdString(copy.label.backupId), QString::fromStdString(backupId));
    QVERIFY(copy.label.text.find(backupId) != std::string::npos);
    QCOMPARE(copy.missing.size(), std::size_t{3});
    QVERIFY(std::set<RevisionId>(copy.missing.begin(), copy.missing.end()) == later);
    // Nothing was written, moved or replaced.
    QCOMPARE(fileHash(dbIn(songDir)), originalHash);
    QCOMPARE(fileHash(dbIn(dir.filePath("songs/song-restored"))), copyHash);

    // 2. Another song beside it is not listed; a damaged song folder is listed as not opening.
    {
        const QString otherDir = dir.filePath("songs/other");
        QVERIFY(QDir().mkpath(otherDir));
        auto other = SqliteWorkspaceStore::open(dbIn(otherDir).toStdString());
        QVERIFY(other.ok());
        auto osvc = WorkspaceService::create(*other.value(), "other");
        QVERIFY(osvc.ok() && commitVersions(osvc.value(), 1, 30));
    }
    {
        const QString brokenDir = dir.filePath("songs/broken");
        QVERIFY(QDir().mkpath(brokenDir));
        QFile f(dbIn(brokenDir));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray(4096, 'x'));
    }
    auto wider = recoveryListing(songDir.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    QVERIFY(wider.ok());
    QCOMPARE(wider->copies.size(), std::size_t{2});  // broken, song-restored (by name); other is another song
    QCOMPARE(QString::fromStdString(wider->copies[0].folderName), QStringLiteral("broken"));
    QVERIFY(!wider->copies[0].openable);
    QVERIFY(!wider->copies[0].errorCode.empty());
    QCOMPARE(QString::fromStdString(wider->copies[1].folderName), QStringLiteral("song-restored"));
    QVERIFY(wider->copies[1].openable);

    // 3. The original's newest score content damaged: the last verified version is the one before.
    {
        QSqlDatabase raw = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg1643_damage"));
        raw.setDatabaseName(dbIn(songDir));
        QVERIFY(raw.open());
        QSqlQuery q(raw);
        QVERIFY(q.exec(QStringLiteral("UPDATE blobs SET data = zeroblob(size) WHERE hash = '%1'").arg(QString::fromStdString(headScoreHash))));
        q.finish();
        raw.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg1643_damage"));
    auto damaged = recoveryListing(songDir.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    if (!damaged.ok()) qWarning() << damaged.error().code.c_str() << damaged.error().message.c_str();
    QVERIFY(damaged.ok());
    QVERIFY(damaged->lastVerified == beforeHead);
}

MG_QTEST_GUILESS_MAIN(test_recovery_listing, TestRecoveryListing)
#include "test_recovery_listing.moc"
