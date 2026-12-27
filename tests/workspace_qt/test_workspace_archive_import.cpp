// MG-354: archive import on real SQLite files. A song workspace (versions on main, a draft branch, an asset) is exported
// with MG-353 and imported into a new folder; the import is compared with the source through independent reads
// (summary of versions, heads, blob digest and record counts; events; assets and their licence listing). The archive's
// SHA-256 and the source database's SHA-256 (after its journal is folded) are measured before and after. Refusals:
// existing target, an archive whose snapshot schema is newer than this build (rebuilt with a consistent manifest), and a
// tampered archive; after each nothing is created. Process-level evidence; nothing is sent anywhere.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Import";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 50 + (i + offset) % 30;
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
QByteArray fileHash(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex() : QByteArray();
}
SnapshotSummary summaryOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return {};
    auto s = summarizeSnapshot(*rd.value());
    return s.ok() ? s.value() : SnapshotSummary{};
}
QStringList entriesOf(const QString& dir) {
    return QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name);
}
// The entries of a new song folder. Apple's system SQLite (the one Qt's driver links on macOS) keeps an empty -wal and
// the -shm index beside the song after the last close; other builds remove both. With an empty -wal the song file holds
// everything, so those two are left out there; a -wal with content still shows and fails the comparison.
QStringList songFolderEntriesOf(const QString& dir) {
    QStringList e = entriesOf(dir);
#ifdef Q_OS_MACOS
    const QStringList all = e;
    for (const QString& n : all)
        if (n.endsWith(QLatin1String("-shm")) || (n.endsWith(QLatin1String("-wal")) && QFileInfo(dir + QLatin1Char('/') + n).size() == 0))
            e.removeAll(n);
#endif
    return e;
}

}  // namespace

class TestWorkspaceArchiveImport : public QObject {
    Q_OBJECT

    QTemporaryDir dir_;
    QString archive_;
    SnapshotSummary source_;

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("song")));
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("in")));
        const QString asset = dir_.filePath(QStringLiteral("render.wav"));
        {
            QFile f(asset);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(5000, 'r'));
        }
        archive_ = dir_.filePath(QStringLiteral("song.mgarchive"));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "Import song");
        QVERIFY(svc.ok());
        QVERIFY(commitVersions(svc.value(), "main", 12, 0));
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        QVERIFY(svc->createBranch("idea", BranchKind::Draft, head->revision.id.str(), Actor::user()).ok());
        QVERIFY(commitVersions(svc.value(), "idea", 2, 50));
        ArchiveRequest req;
        req.target = u8(archive_);
        req.assets = {{"render.wav", "Rendered by me from this song.", u8(asset)}};
        auto r = exportArchive(*store.value(), req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        source_ = summaryOf(*store.value());
        QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
    }

    void importEqualsSourceAndLeavesSourcesUnchanged() {
        const QByteArray archiveBefore = fileHash(archive_);
        const QByteArray dbBefore = fileHash(dir_.filePath(QStringLiteral("song/song.db")));
        const QString target = dir_.filePath(QStringLiteral("in/received"));
        auto r = importArchiveAsNewWorkspace(u8(archive_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        QCOMPARE(r.value().assets, std::size_t(1));
        QCOMPARE(fileHash(archive_), archiveBefore);
        QCOMPARE(fileHash(dir_.filePath(QStringLiteral("song/song.db"))), dbBefore);
        // Only the new folder in the parent; no staging left.
        QCOMPARE(entriesOf(dir_.filePath(QStringLiteral("in"))), QStringList{QStringLiteral("received")});
        QCOMPARE(songFolderEntriesOf(target), (QStringList{QStringLiteral("assets"), QStringLiteral("song.db")}));
        QCOMPARE(fileHash(target + QStringLiteral("/assets/render.wav")), fileHash(dir_.filePath(QStringLiteral("render.wav"))));
        QFile lic(target + QStringLiteral("/assets/LICENCES.json"));
        QVERIFY(lic.open(QIODevice::ReadOnly));
        auto licences = mg::Json::parse(lic.readAll().toStdString());
        QVERIFY(licences.ok() && licences.value().isArray());
        QCOMPARE(QString::fromStdString(licences.value().asArray().front()["licence"].asString()), QStringLiteral("Rendered by me from this song."));
        SqliteOptions ro;
        ro.readOnly = true;
        auto copy = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")), ro);
        QVERIFY(copy.ok());
        const SnapshotSummary got = summaryOf(*copy.value());
        QCOMPARE(got.revisions, source_.revisions);
        QVERIFY(got.branches == source_.branches);
        QCOMPARE(got.blobDigest, source_.blobDigest);
        QCOMPARE(got.workspaceId, source_.workspaceId);
        auto rd = copy.value()->read();
        QVERIFY(rd.ok());
        {  // Research mismatch item 8: the engine version of every revision travels with the portable archive.
            auto history = buildHistoryManifest(*rd.value());
            QVERIFY(history.ok());
            QCOMPARE(history->revisions.size(), source_.revisions.size());
            for (const auto& e : history->revisions) {
                QCOMPARE(e.engine, std::string(kEngineVersion));
                auto rev = rd.value()->revision(RevisionId::parse(e.id).value());
                QVERIFY(rev.ok() && rev.value() && rev.value()->engineVersion == std::optional<std::string>(std::string(kEngineVersion)));
            }
        }
        auto events = rd.value()->events(100000);
        QVERIFY(events.ok());
        bool restored = false, imported = false;
        for (const auto& e : events.value()) {
            if (e.kind == "workspace.restored") restored = true;
            if (e.kind == kArchiveImportedEventKind) {
                imported = true;
                auto p = mg::Json::parse(e.payload);
                QVERIFY(p.ok());
                QCOMPARE(QString::fromStdString(p.value()["archiveId"].asString()), QString::fromStdString(r.value().manifest.archiveId));
            }
        }
        QVERIFY(restored && imported);
    }

    void existingTargetRefused() {
        const QString target = dir_.filePath(QStringLiteral("in/empty"));
        QVERIFY(QDir().mkpath(target));
        auto r = importArchiveAsNewWorkspace(u8(archive_), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QStringLiteral("ws.import.exists"));
        QCOMPARE(entriesOf(target), QStringList());
    }

    void tamperedArchiveRefusedNothingCreated() {
        QFile f(archive_);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray bytes = f.readAll();
        f.close();
        auto d = readContainerDirectory(u8(archive_));
        QVERIFY(d.ok());
        const auto at = static_cast<qsizetype>(d.value()[2].dataOffset + 2000);  // inside the snapshot entry
        bytes[at] = static_cast<char>(bytes[at] ^ 0x20);
        const QString bad = dir_.filePath(QStringLiteral("tampered.mgarchive"));
        QFile o(bad);
        QVERIFY(o.open(QIODevice::WriteOnly));
        o.write(bytes);
        o.close();
        const QStringList before = entriesOf(dir_.filePath(QStringLiteral("in")));
        auto r = importArchiveAsNewWorkspace(u8(bad), u8(dir_.filePath(QStringLiteral("in/tampered"))), "song.db", sqliteStoreOpener());
        QVERIFY(!r.ok());
        QVERIFY2(r.error().code == "ws.archive.crc" || r.error().code == "ws.archive.hash", r.error().code.c_str());
        QCOMPARE(entriesOf(dir_.filePath(QStringLiteral("in"))), before);
    }

    // A consistent archive whose snapshot says it was written by a newer MidiGenesis: refused by the restore checks.
    void newerSchemaRefused() {
        QTemporaryDir x;
        auto d = readContainerDirectory(u8(archive_));
        QVERIFY(d.ok());
        const auto& e = d.value();
        auto bm = readContainerEntry(u8(archive_), e[1], 64u * 1024u * 1024u);
        QVERIFY(bm.ok());
        auto parsed = manifestFromJson(bm.value());
        QVERIFY(parsed.ok());
        BackupManifest newer = parsed.value();
        newer.snapshot.schemaVersion = kSchemaVersion + 1;
        const std::string newerText = manifestToJson(newer);
        QVERIFY(extractContainerEntry(u8(archive_), e[2], u8(x.filePath(QStringLiteral("db")))).ok());
        auto top = readContainerEntry(u8(archive_), e[0], kMaxArchiveManifestBytes);
        QVERIFY(top.ok());
        auto m = archiveManifestFromJson(top.value());
        QVERIFY(m.ok());
        ArchiveManifest am = m.value();
        am.schemaVersion = kSchemaVersion + 1;
        for (auto& rec : am.entries)
            if (rec.name == kArchiveBackupManifestEntry) {
                rec.sha256 = mg::sha256Hex(newerText);
                rec.bytes = newerText.size();
            }
        std::vector<ContainerSource> src = {{kArchiveManifestEntry, {}, archiveManifestToJson(am)},
                                            {kArchiveBackupManifestEntry, {}, newerText},
                                            {kArchiveDatabaseEntry, u8(x.filePath(QStringLiteral("db"))), {}}};
        for (std::size_t i = 3; i < e.size(); ++i) {
            const QString out = x.filePath(QString::number(i));
            QVERIFY(extractContainerEntry(u8(archive_), e[i], u8(out)).ok());
            src.push_back({e[i].name, u8(out), {}});
        }
        const QString path = dir_.filePath(QStringLiteral("newer.mgarchive"));
        QVERIFY(writeContainer(u8(path), src).ok());
        const QStringList before = entriesOf(dir_.filePath(QStringLiteral("in")));
        auto r = importArchiveAsNewWorkspace(u8(path), u8(dir_.filePath(QStringLiteral("in/newer"))), "song.db", sqliteStoreOpener());
        QVERIFY(!r.ok());
        QCOMPARE(QString::fromStdString(r.error().code), QStringLiteral("ws.restore.schema"));
        QCOMPARE(entriesOf(dir_.filePath(QStringLiteral("in"))), before);
    }

    // MG-1832 (workspace.archive_cross_machine_roundtrip): the archive alone, copied to a second "machine" (a new folder;
    // the source song folder is deleted first), restores every branch head with the source head's score hash, and the
    // restored song has the manifest's schema version. Only the archive and SQLite modules run: no network object.
    void crossMachineRoundtrip() {
        QTemporaryDir machineA, machineB;
        QVERIFY(machineA.isValid() && machineB.isValid());
        const QString songDir = machineA.filePath(QStringLiteral("song"));
        QVERIFY(QDir().mkpath(songDir));
        const QString archiveA = machineA.filePath(QStringLiteral("song.mgarchive"));
        std::map<std::string, std::string> headHash;  // branch name -> score hash of its head
        {
            auto store = SqliteWorkspaceStore::open(u8(songDir + QStringLiteral("/song.db")));
            QVERIFY(store.ok());
            auto svc = WorkspaceService::create(*store.value(), "Second machine");
            QVERIFY(svc.ok());
            QVERIFY(commitVersions(svc.value(), "main", 3, 0));
            auto head = svc->snapshot("main");
            QVERIFY(head.ok());
            QVERIFY(svc->createBranch("alternative", BranchKind::Draft, head->revision.id.str(), Actor::user()).ok());
            QVERIFY(commitVersions(svc.value(), "alternative", 1, 70));
            for (const char* b : {"main", "alternative"}) {
                auto h = svc->snapshot(b);
                QVERIFY(h.ok());
                QVERIFY(!h->revision.scoreHash.empty());
                headHash[b] = h->revision.scoreHash;
            }
            QVERIFY(headHash["main"] != headHash["alternative"]);
            ArchiveRequest req;  // no assets: assets are MG-1639's check
            req.target = u8(archiveA);
            auto r = exportArchive(*store.value(), req, sqliteStoreOpener());
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
        }
        const QString archiveB = machineB.filePath(QStringLiteral("received.mgarchive"));
        QVERIFY(QFile::copy(archiveA, archiveB));
        QVERIFY(QDir(songDir).removeRecursively());  // the second machine has no access to the source song
        QVERIFY(!QFileInfo::exists(songDir));
        const QByteArray archiveBefore = fileHash(archiveB);
        const QString target = machineB.filePath(QStringLiteral("song"));
        auto r = importArchiveAsNewWorkspace(u8(archiveB), u8(target), "song.db", sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        QCOMPARE(fileHash(archiveB), archiveBefore);  // SC-003
        auto copy = SqliteWorkspaceStore::open(u8(target + QStringLiteral("/song.db")));
        QVERIFY(copy.ok());
        QCOMPARE(summaryOf(*copy.value()).schemaVersion, r.value().manifest.schemaVersion);  // FR-003
        QVERIFY(r.value().manifest.schemaVersion >= 1);
        auto svc = WorkspaceService::open(*copy.value());
        QVERIFY(svc.ok());
        int equal = 0;
        for (const auto& [branch, hash] : headHash) {
            auto h = svc->snapshot(branch);
            QVERIFY2(h.ok(), branch.c_str());
            QCOMPARE(QString::fromStdString(h->revision.scoreHash), QString::fromStdString(hash));
            ++equal;
        }
        QCOMPARE(equal, 2);  // SC-001
    }

    // MG-1832: a top manifest without schemaVersion, or with 0, is refused as ws.archive.manifest and creates nothing.
    void missingSchemaVersionRefused() {
        auto d = readContainerDirectory(u8(archive_));
        QVERIFY(d.ok());
        const auto& e = d.value();
        auto top = readContainerEntry(u8(archive_), e[0], kMaxArchiveManifestBytes);
        QVERIFY(top.ok());
        const std::string text = top.value();
        const auto at = text.find("\"schemaVersion\"");
        QVERIFY(at != std::string::npos);
        const auto lineStart = text.rfind('\n', at) + 1;
        const auto lineEnd = text.find('\n', at) + 1;
        const auto valueStart = text.find(':', at) + 1;
        const auto valueEnd = text.find(',', valueStart);
        QVERIFY(valueEnd != std::string::npos && valueEnd < lineEnd);
        const std::string missing = text.substr(0, lineStart) + text.substr(lineEnd);
        const std::string zero = text.substr(0, valueStart) + " 0" + text.substr(valueEnd);
        QVERIFY(missing.find("schemaVersion") == std::string::npos);
        QVERIFY(zero.find("\"schemaVersion\": 0,") != std::string::npos);
        int refused = 0;
        for (const auto& [name, manifestText] : std::vector<std::pair<QString, std::string>>{{QStringLiteral("missing"), missing},
                                                                                             {QStringLiteral("zero"), zero}}) {
            QTemporaryDir x;
            std::vector<ContainerSource> src = {{kArchiveManifestEntry, {}, manifestText}};
            for (std::size_t i = 1; i < e.size(); ++i) {
                const QString out = x.filePath(QString::number(i));
                QVERIFY(extractContainerEntry(u8(archive_), e[i], u8(out)).ok());
                src.push_back({e[i].name, u8(out), {}});
            }
            const QString path = dir_.filePath(name + QStringLiteral("-schema.mgarchive"));
            QVERIFY(writeContainer(u8(path), src).ok());
            const QStringList before = entriesOf(dir_.filePath(QStringLiteral("in")));
            const QString target = dir_.filePath(QStringLiteral("in/") + name + QStringLiteral("-schema"));
            auto r = importArchiveAsNewWorkspace(u8(path), u8(target), "song.db", sqliteStoreOpener());
            QVERIFY2(!r.ok(), qPrintable(name));
            QCOMPARE(QString::fromStdString(r.error().code), QStringLiteral("ws.archive.manifest"));
            // Three refusals have this code; the version check itself must speak, not the later comparison with the stored song.
            const char* says = name == QStringLiteral("missing") ? "the archive manifest is incomplete" : "the archive manifest has an invalid schema version";
            QVERIFY2(r.error().message.find(says) != std::string::npos, r.error().message.c_str());
            QVERIFY(!QFileInfo::exists(target));
            QCOMPARE(entriesOf(dir_.filePath(QStringLiteral("in"))), before);
            ++refused;
        }
        QCOMPARE(refused, 2);  // SC-002
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_archive_import, TestWorkspaceArchiveImport)
#include "test_workspace_archive_import.moc"
