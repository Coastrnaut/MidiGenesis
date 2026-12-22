// MG-3851 (MG-1616 part 4, AC-1): a compact portable archive of a long history. 200 versions on two branches (150 on
// main, 50 on the draft "idea") are exported twice with default settings, once stored and once compact (in-house
// DEFLATE, ArchiveRequest::compact). The compact archive is smaller than the snapshot database it carries and than the
// stored archive; it imports with identical version ids, envelope and score hashes, history digest, branches, blob
// digest and workspace id. A compact archive with one damaged byte in its database entry is refused and creates nothing.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdio>
#include <fstream>
#include <string>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Compact";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 48 + (i + offset) % 30;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitVersions(WorkspaceService& svc, const std::string& branch, int count, int from) {
    for (int i = 0; i < count; ++i) {
        auto head = svc.snapshot(branch);
        if (!head.ok()) return false;
        ChangeRequest r;
        r.branch = branch;
        r.baseToken = head->token.str();
        r.proposed = envelopeFromScore(scoreWith(from + i)).value();
        r.reason = "edit " + std::to_string(from + i);
        if (!svc.commit(r, Actor::user()).ok()) return false;
    }
    return true;
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

}  // namespace

class TestWorkspaceArchiveCompact : public QObject {
    Q_OBJECT

private slots:
    void compactLongHistory() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString root = dir.path();
        QVERIFY(QDir(root).mkpath(QStringLiteral("song")));
        QVERIFY(QDir(root).mkpath(QStringLiteral("in")));
        const QString stored = root + QStringLiteral("/stored.mgarchive"), compact = root + QStringLiteral("/compact.mgarchive");
        HistoryManifest historyBefore;
        SnapshotSummary before;
        {
            auto store = SqliteWorkspaceStore::open(u8(root + QStringLiteral("/song/song.db")));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Compact song");
            QVERIFY(svc.ok());
            QVERIFY(commitVersions(svc.value(), "main", 150, 0));
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            QVERIFY(svc->createBranch("idea", BranchKind::Draft, head->revision.id.str(), Actor::user()).ok());
            QVERIFY(commitVersions(svc.value(), "idea", 50, 500));
            ArchiveRequest plain;
            plain.target = u8(stored);
            auto a = exportArchive(*store.value(), plain, sqliteStoreOpener());
            QVERIFY2(a.ok(), a.ok() ? "" : (a.error().code + ": " + a.error().message).c_str());
            ArchiveRequest small;
            small.target = u8(compact);
            small.compact = true;
            auto b = exportArchive(*store.value(), small, sqliteStoreOpener());
            QVERIFY2(b.ok(), b.ok() ? "" : (b.error().code + ": " + b.error().message).c_str());
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto s = summarizeSnapshot(*rd.value());
            QVERIFY(s.ok());
            before = s.value();
            auto h = buildHistoryManifest(*rd.value());
            QVERIFY(h.ok());
            historyBefore = h.value();
            QVERIFY(before.revisions.size() >= 200);  // 200 edits on two branches
        }
        auto storedDir = readContainerDirectory(u8(stored));
        auto compactDir = readContainerDirectory(u8(compact));
        QVERIFY(storedDir.ok() && compactDir.ok());
        std::uint64_t snapshotBytes = 0;
        const ContainerEntry* db = nullptr;
        for (const auto& e : storedDir.value()) QCOMPARE(e.method, std::uint16_t(0));
        for (const auto& e : compactDir.value())
            if (e.name == kArchiveDatabaseEntry) {
                db = &e;
                snapshotBytes = e.uncompressedSize;
            }
        QVERIFY(db != nullptr);
        QCOMPARE(db->method, std::uint16_t(8));
        const auto storedSize = static_cast<std::uint64_t>(QFileInfo(stored).size());
        const auto compactSize = static_cast<std::uint64_t>(QFileInfo(compact).size());
        std::printf("snapshot database %llu bytes; stored archive %llu bytes; compact archive %llu bytes (database entry %llu)\n",
                    static_cast<unsigned long long>(snapshotBytes), static_cast<unsigned long long>(storedSize),
                    static_cast<unsigned long long>(compactSize), static_cast<unsigned long long>(db->compressedSize));
        QVERIFY2(compactSize < snapshotBytes, "the compact archive is smaller than the snapshot");
        QVERIFY(compactSize < storedSize);

        const QString target = root + QStringLiteral("/in/received");
        auto imported = importArchiveAsNewWorkspace(u8(compact), u8(target), "song.db", sqliteStoreOpener());  // default limits
        QVERIFY2(imported.ok(), imported.ok() ? "" : (imported.error().code + ": " + imported.error().message).c_str());
        {
            SqliteOptions ro;
            ro.readOnly = true;
            auto copy = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")), ro);
            QVERIFY(copy.ok());
            auto rd = copy.value()->read();
            QVERIFY(rd.ok());
            auto after = summarizeSnapshot(*rd.value());
            QVERIFY(after.ok());
            QCOMPARE(after->revisions, before.revisions);
            QVERIFY(after->branches == before.branches);
            QCOMPARE(after->blobDigest, before.blobDigest);
            QCOMPARE(after->workspaceId, before.workspaceId);
            auto historyAfter = buildHistoryManifest(*rd.value());
            QVERIFY(historyAfter.ok());
            QCOMPARE(historyAfter->revisions.size(), historyBefore.revisions.size());
            for (std::size_t i = 0; i < historyBefore.revisions.size(); ++i) {
                QCOMPARE(historyAfter->revisions[i].id, historyBefore.revisions[i].id);
                QCOMPARE(historyAfter->revisions[i].envelope, historyBefore.revisions[i].envelope);
                QCOMPARE(historyAfter->revisions[i].score, historyBefore.revisions[i].score);
            }
            QCOMPARE(historyAfter->digest, historyBefore.digest);
        }

        // One damaged byte in the middle of the compressed database: refused, nothing created.
        {
            std::fstream f(mg::pathFromUtf8(u8(compact)), std::ios::binary | std::ios::in | std::ios::out);
            const auto at = static_cast<std::streamoff>(db->dataOffset + db->compressedSize / 2);
            f.seekg(at);
            char c = 0;
            f.read(&c, 1);
            c = static_cast<char>(c ^ 0x5A);
            f.seekp(at);
            f.write(&c, 1);
            QVERIFY(static_cast<bool>(f));
        }
        const QString target2 = root + QStringLiteral("/in/damaged");
        auto refused = importArchiveAsNewWorkspace(u8(compact), u8(target2), "song.db", sqliteStoreOpener());
        QVERIFY(!refused.ok());
        std::printf("damaged compact archive refused: %s: %s\n", refused.error().code.c_str(), refused.error().message.c_str());
        QVERIFY(refused.error().code == "ws.archive.deflate" || refused.error().code == "ws.archive.crc");
        QVERIFY(!QDir(target2).exists());
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_archive_compact, TestWorkspaceArchiveCompact)
#include "test_workspace_archive_compact.moc"
