// MG-3850 (MG-1616 part 3): a real song workspace past 4 GiB exports and imports with the default settings. Versions on
// two branches and five licensed assets made from one 0.9 GiB source file (each asset under the 1 GiB per-asset limit)
// give an archive of about 4.5 GiB. The archive's directory reports the true size and position of every entry, and the
// raw 32-bit fields of every entry whose size or position reaches 4 GiB hold the ZIP64 marker. The import is compared
// with the source: version ids, the whole version history (every revision's envelope and score hash) and its digest,
// branches, blob digest, workspace id and every asset's SHA-256.
// Disk guard: the free space of the temporary folder is measured before anything is written; under 14 GiB the test
// writes nothing and skips, saying how much is free and how much is needed. Every file is removed at the end (also after
// a failure), and the folder must be gone. Labelled `full`; nothing is sent anywhere.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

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
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kNeeded = 14ull << 30;
constexpr std::uint64_t kAssetBytes = 900ull << 20;  // 0.9 GiB, under the 1 GiB per-asset limit
constexpr int kAssets = 5;
constexpr std::uint32_t kMarker = 0xFFFFFFFFu;

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Large";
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
double gib(std::uint64_t bytes) { return static_cast<double>(bytes) / static_cast<double>(1ull << 30); }
std::uint64_t freeBytes(const QString& dir) {
    std::error_code ec;
    const auto s = fs::space(mg::pathFromUtf8(u8(dir)), ec);
    return ec ? 0 : s.available;
}
QByteArray fileHash(const QString& p) {
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!h.addData(&f)) return {};
    return h.result().toHex();
}
std::uint32_t get32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) | (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

}  // namespace

class TestWorkspaceArchiveLarge : public QObject {
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> dir_;
    QString root_;
    std::uint64_t freeBefore_ = 0;

private slots:
    void initTestCase() {
        const QString temp = QDir::tempPath();
        freeBefore_ = freeBytes(temp);
        std::printf("free space in %s before: %.2f GiB\n", qPrintable(temp), gib(freeBefore_));
        if (freeBefore_ < kNeeded) {
            const std::string why = "skipped: " + std::to_string(gib(freeBefore_)) + " GiB free in " + u8(temp) + ", needs " +
                                    std::to_string(gib(kNeeded)) + " GiB";
            QSKIP(why.c_str());
        }
        dir_ = std::make_unique<QTemporaryDir>(temp + QStringLiteral("/mg-archive-large-XXXXXX"));
        QVERIFY(dir_->isValid());
        root_ = dir_->path();
    }

    void exportAndImportPast4GiB() {
        QVERIFY(QDir(root_).mkpath(QStringLiteral("song")));
        QVERIFY(QDir(root_).mkpath(QStringLiteral("in")));
        const QString source = root_ + QStringLiteral("/source.bin");
        {
            std::ofstream o(mg::pathFromUtf8(u8(source)), std::ios::binary | std::ios::trunc);
            std::vector<char> chunk(1u << 20);
            for (std::uint64_t k = 0; k < kAssetBytes / chunk.size(); ++k) {
                for (std::size_t i = 0; i < chunk.size(); i += 4096) chunk[i] = static_cast<char>(k + i / 4096);
                o.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
            }
            QVERIFY(static_cast<bool>(o));
        }
        const QByteArray sourceHash = fileHash(source);
        QVERIFY(!sourceHash.isEmpty());

        const QString archive = root_ + QStringLiteral("/song.mgarchive");
        HistoryManifest historyBefore;
        SnapshotSummary before;
        {
            auto store = SqliteWorkspaceStore::open(u8(root_ + QStringLiteral("/song/song.db")));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Large song");
            QVERIFY(svc.ok());
            QVERIFY(commitVersions(svc.value(), "main", 6, 0));
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            QVERIFY(svc->createBranch("idea", BranchKind::Draft, head->revision.id.str(), Actor::user()).ok());
            QVERIFY(commitVersions(svc.value(), "idea", 3, 40));
            ArchiveRequest req;
            req.target = u8(archive);
            for (int i = 0; i < kAssets; ++i)
                req.assets.push_back({"render" + std::to_string(i + 1) + ".bin", "Made for this test.", u8(source)});
            auto r = exportArchive(*store.value(), req, sqliteStoreOpener());  // default settings
            QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
            QVERIFY(r->bytes > (4ull << 30));
            auto rd = store.value()->read();
            QVERIFY(rd.ok());
            auto s = summarizeSnapshot(*rd.value());
            QVERIFY(s.ok());
            before = s.value();
            auto h = buildHistoryManifest(*rd.value());
            QVERIFY(h.ok());
            historyBefore = h.value();
        }
        QVERIFY(QFile::remove(source));  // frees 0.9 GiB before the import
        std::printf("archive: %.2f GiB\n", gib(QFileInfo(archive).size()));

        // The directory reports true sizes and positions; every field that reaches 4 GiB holds the marker.
        auto dir = readContainerDirectory(u8(archive));
        QVERIFY2(dir.ok(), dir.ok() ? "" : dir.error().message.c_str());
        {
            std::ifstream in(mg::pathFromUtf8(u8(archive)), std::ios::binary);
            int past = 0;
            for (const auto& e : dir.value()) {
                if (e.localHeaderOffset < kMarker) continue;
                ++past;
                // Find this entry's central record by name and read its raw 32-bit position.
                QVERIFY(e.localMatchesCentral);
                unsigned char lh[30];
                in.seekg(static_cast<std::streamoff>(e.localHeaderOffset));
                in.read(reinterpret_cast<char*>(lh), 30);
                QCOMPARE(get32(lh), 0x04034b50u);
            }
            QVERIFY2(past >= 1, "at least one entry starts past 4 GiB");
            // Raw central records: walk the directory from its end record pointer.
            const auto size = static_cast<std::uint64_t>(QFileInfo(archive).size());
            std::vector<unsigned char> tail(22);
            in.seekg(static_cast<std::streamoff>(size - 22));
            in.read(reinterpret_cast<char*>(tail.data()), 22);
            QCOMPARE(get32(tail.data()), 0x06054b50u);
            QCOMPARE(get32(tail.data() + 16), kMarker);  // the directory itself starts past 4 GiB
            std::uint64_t cdStart = dir.value().back().dataOffset + dir.value().back().compressedSize;
            for (const auto& e : dir.value()) cdStart = std::max(cdStart, e.dataOffset + e.compressedSize);
            in.seekg(static_cast<std::streamoff>(cdStart));
            for (const auto& e : dir.value()) {
                unsigned char c[46];
                in.read(reinterpret_cast<char*>(c), 46);
                QCOMPARE(get32(c), 0x02014b50u);
                const std::size_t skip = static_cast<std::size_t>(c[28] | (c[29] << 8)) + (c[30] | (c[31] << 8)) + (c[32] | (c[33] << 8));
                in.seekg(static_cast<std::streamoff>(skip), std::ios::cur);
                if (e.localHeaderOffset >= kMarker) QCOMPARE(get32(c + 42), kMarker);
                else QCOMPARE(static_cast<std::uint64_t>(get32(c + 42)), e.localHeaderOffset);
                if (e.uncompressedSize >= kMarker) QCOMPARE(get32(c + 24), kMarker);
            }
        }

        const QString target = root_ + QStringLiteral("/in/received");
        auto imported = importArchiveAsNewWorkspace(u8(archive), u8(target), "song.db", sqliteStoreOpener());  // default limits
        QVERIFY2(imported.ok(), imported.ok() ? "" : (imported.error().code + ": " + imported.error().message).c_str());
        QCOMPARE(imported->assets, std::size_t(kAssets));
        QVERIFY(QFile::remove(archive));
        for (int i = 0; i < kAssets; ++i)
            QCOMPARE(fileHash(target + QStringLiteral("/assets/render%1.bin").arg(i + 1)), sourceHash);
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

    void cleanupTestCase() {
        if (!dir_) return;
        const QString path = root_;
        dir_.reset();  // removes the folder and everything in it
        QVERIFY2(!QDir(path).exists(), "the test folder is removed");
        std::printf("free space after: %.2f GiB (before %.2f GiB)\n", gib(freeBytes(QDir::tempPath())), gib(freeBefore_));
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_archive_large, TestWorkspaceArchiveLarge)
#include "test_workspace_archive_large.moc"
