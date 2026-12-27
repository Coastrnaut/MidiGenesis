// MG-1642 AC-2 (backlog.cap_0230.ac02_restored_copy_labelled): a restored copy and the live original are labelled
// differently and their histories can be compared. Real SQLite files: a song with 3 versions is backed up (MG-347) and
// restored as a new song beside it (MG-349); the original then gains 2 versions. Labels: the original is "Original", the
// copy "Restored copy of backup <id>, made <time>"; the comparison lists every shared version once and exactly the 2
// new versions as only in the original; a never-restored song is "Original"; a song with another id is refused
// (ws.compare.unrelated); labelling and comparing leave both songs' history and events unchanged; a copy restored from a
// backup of the restored copy appends ", from a restored copy". Planted fault (d) (the label ignores the restored event)
// fails this test.
#include "mg_test_main.h"
#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

#include <set>
#include <string>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/song_origin.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Label";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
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

// Highest version sequence and event count of a song.
std::pair<std::uint64_t, std::size_t> stateOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return {0, 0};
    return {rd.value()->maxSequence().value(), rd.value()->events(1000000).value().size()};
}

std::string labelOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return "unreadable";
    auto l = songLabel(*rd.value());
    return l.ok() ? l->text : "error " + l.error().code;
}

}  // namespace

class TestRestoredCopyLabel : public QObject {
    Q_OBJECT
private slots:
    void labelsAndComparison();
};

void TestRestoredCopyLabel::labelsAndComparison() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir().mkpath(dir.filePath("songs/song")));
    auto store = SqliteWorkspaceStore::open(dir.filePath("songs/song/" + QString::fromStdString(std::string(kDatabaseFileName))).toStdString());
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok() && commitVersions(svc.value(), 3, 0));
    BackupRequest req;
    req.root = dir.filePath("backups").toStdString();
    auto backup = createBackup(*store.value(), req, sqliteStoreOpener());
    QVERIFY(backup.ok());
    const QString copyDir = dir.filePath("songs/song-copy");
    auto restored = restoreBackupAsNewWorkspace(backup->directory, copyDir.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    if (!restored.ok()) qWarning() << restored.error().code.c_str() << restored.error().message.c_str();
    QVERIFY(restored.ok());
    QVERIFY(commitVersions(svc.value(), 2, 10));  // later work on the original only

    auto copy = SqliteWorkspaceStore::open((copyDir + "/" + QString::fromStdString(std::string(kDatabaseFileName))).toStdString());
    QVERIFY(copy.ok());
    const auto originalBefore = stateOf(*store.value());
    const auto copyBefore = stateOf(*copy.value());

    // Labels.
    QCOMPARE(QString::fromStdString(labelOf(*store.value())), QStringLiteral("Original"));
    const std::string expected = "Restored copy of backup " + backup->manifest.backupId + ", made " + formatUtc(backup->manifest.createdAt);
    QCOMPARE(QString::fromStdString(labelOf(*copy.value())), QString::fromStdString(expected));
    {
        auto rd = copy.value()->read();
        QVERIFY(rd.ok());
        auto l = songLabel(*rd.value());
        QVERIFY(l.ok());
        QVERIFY(l->origin == SongOrigin::Restored);
        QCOMPARE(QString::fromStdString(l->backupId), QString::fromStdString(backup->manifest.backupId));
        QVERIFY(!l->fromRestoredCopy);
    }

    // Comparison: every shared version once, exactly the 2 later versions only in the original.
    auto cmp = compareHistories(*store.value(), *copy.value());
    if (!cmp.ok()) qWarning() << cmp.error().code.c_str() << cmp.error().message.c_str();
    QVERIFY(cmp.ok());
    QCOMPARE(cmp->onlyFirst.size(), std::size_t{2});
    QVERIFY(cmp->onlySecond.empty());
    const std::set<RevisionId> unique(cmp->shared.begin(), cmp->shared.end());
    QCOMPARE(unique.size(), cmp->shared.size());
    QCOMPARE(cmp->shared.size() + 2, static_cast<std::size_t>(originalBefore.first));  // every version of the original
    auto newest = svc->history("main", 2);
    QVERIFY(newest.ok() && newest->size() == 2);
    const std::set<RevisionId> later{newest.value()[0].record.id, newest.value()[1].record.id};
    QVERIFY(std::set<RevisionId>(cmp->onlyFirst.begin(), cmp->onlyFirst.end()) == later);

    // A never-restored song is "Original"; a song with another id is unrelated.
    QVERIFY(QDir().mkpath(dir.filePath("songs/other")));
    auto other = SqliteWorkspaceStore::open(dir.filePath("songs/other/" + QString::fromStdString(std::string(kDatabaseFileName))).toStdString());
    QVERIFY(other.ok());
    auto otherSvc = WorkspaceService::create(*other.value(), "other");
    QVERIFY(otherSvc.ok() && commitVersions(otherSvc.value(), 1, 20));
    QCOMPARE(QString::fromStdString(labelOf(*other.value())), QStringLiteral("Original"));
    auto unrelated = compareHistories(*store.value(), *other.value());
    QVERIFY(!unrelated.ok());
    QCOMPARE(QString::fromStdString(unrelated.error().code), QStringLiteral("ws.compare.unrelated"));

    // Labelling and comparing wrote nothing.
    QVERIFY(stateOf(*store.value()) == originalBefore);
    QVERIFY(stateOf(*copy.value()) == copyBefore);

    // A copy restored from a backup of the restored copy says so.
    BackupRequest req2;
    req2.root = dir.filePath("backups2").toStdString();
    auto backup2 = createBackup(*copy.value(), req2, sqliteStoreOpener());
    QVERIFY(backup2.ok());
    const QString copy2Dir = dir.filePath("songs/song-copy-2");
    auto restored2 = restoreBackupAsNewWorkspace(backup2->directory, copy2Dir.toStdString(), kDatabaseFileName, sqliteStoreOpener());
    QVERIFY(restored2.ok());
    auto copy2 = SqliteWorkspaceStore::open((copy2Dir + "/" + QString::fromStdString(std::string(kDatabaseFileName))).toStdString());
    QVERIFY(copy2.ok());
    const std::string expected2 =
        "Restored copy of backup " + backup2->manifest.backupId + ", made " + formatUtc(backup2->manifest.createdAt) + ", from a restored copy";
    QCOMPARE(QString::fromStdString(labelOf(*copy2.value())), QString::fromStdString(expected2));
}

MG_QTEST_GUILESS_MAIN(test_restored_copy_label, TestRestoredCopyLabel)
#include "test_restored_copy_label.moc"
