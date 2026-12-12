// MG-353: portable archive export on real SQLite files. The live workspace has 40 versions on main, a draft branch and
// a named checkpoint, a stored transcript (test-only cipher) and its last versions only in the write-ahead journal (a
// second read connection holds an older snapshot so nothing is folded). Oracles are independent of exportArchive: the
// test reads the container directory itself, recomputes every entry's SHA-256, extracts the snapshot alone into an empty
// folder, reads its header bytes (18/19 = 1: rollback journal) and opens it there, and compares the version list, heads
// and record counts with the live workspace; it searches the raw archive bytes for forbidden content. Refusals must leave
// no file behind. Process-level evidence; nothing is sent anywhere.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Archive";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 12; ++i) {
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

// Test-only reversible transform, clearly not a cipher; marks its output so the archive search can find it.
class TestOnlyCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override {
        std::string out = "TESTCIPHERTEXT";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x5a));
        return out;
    }
    mg::Result<std::string> unprotect(std::string_view c) override { return std::string(c.substr(14)); }
};

std::int64_t addAudit(WorkspaceStore& store) {
    ProviderAuditRecord e;
    e.sessionLabel = "song";
    e.role = "melody";
    e.providerProfile = "prof";
    e.providerName = "mock";
    e.providerKind = "offline";
    e.model = "m";
    e.schemaHash = e.requestHash = std::string(64, 'a');
    e.responseHash = std::string(64, 'b');
    e.outcome = AuditOutcome::Completed;
    e.createdAt = utcNow();
    auto s = ProviderAuditLog(store).append(e);
    return s.ok() ? s.value() : -1;
}

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

QByteArray fileBytes(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

SnapshotSummary summaryOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return {};
    auto s = summarizeSnapshot(*rd.value());
    return s.ok() ? s.value() : SnapshotSummary{};
}

QStringList folderEntries(const QString& dir) {
    return QDir(dir).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::Name);
}

}  // namespace

class TestWorkspaceArchive : public QObject {
    Q_OBJECT

    QTemporaryDir dir_;
    std::unique_ptr<SqliteWorkspaceStore> store_;
    std::unique_ptr<SqliteWorkspaceStore> reader_;
    std::unique_ptr<StoreReader> held_;
    TaskId task_ = processIdGenerator().next<IdKind::Task>().take();

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("song")));
        QVERIFY(QDir(dir_.path()).mkpath(QStringLiteral("out")));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))));
        QVERIFY(store.ok());
        store_ = std::move(store).take();
        auto svc = WorkspaceService::create(*store_, "Archive song");
        QVERIFY(svc.ok());
        QVERIFY(commitVersions(svc.value(), "main", 30, 0));
        auto head = svc->snapshot("main");
        QVERIFY(head.ok());
        QVERIFY(svc->createBranch("idea", BranchKind::Draft, head->revision.id.str(), Actor::user()).ok());
        QVERIFY(commitVersions(svc.value(), "idea", 3, 100));
        QVERIFY(svc->checkpoint("main", CheckpointReason::Manual, std::string("draft text"), Actor::user()).ok());
        // A stored (not yet approved) role candidate with its provenance.
        {
            const auto base = svc->snapshot("main").take();
            mg::orch::NotePatch p;
            p.add = {mg::orch::NoteAdd{"Lead", 67, 960, 240, 90}};
            const auto ingest = mg::orch::checkNotePatch(base.envelope.score, mg::orch::IngestScope::bars("melody", 1, 2, {"Lead"}), p);
            QVERIFY(ingest.outcome == mg::orch::IngestOutcome::Accepted);
            auto c = mg::orch::storeIngestedCandidate(svc.value(), processIdGenerator(), task_,
                                                      mg::orch::CandidateProvenance{"melody", "pp_0123456789abcdef", "offline-test", true},
                                                      base, ingest, UtcTime{1700000000000});
            QVERIFY2(c.ok(), c.ok() ? "" : c.error().message.c_str());
        }
        TranscriptVault vault(*store_);
        QVERIFY(vault.configure(true, 30).ok());
        TestOnlyCipher cipher;
        const std::int64_t audit = addAudit(*store_);
        QVERIFY(audit > 0);
        QVERIFY(vault.save(audit, TranscriptText{"request words", "response words"}, cipher).ok());
        // Hold an older read snapshot so the next versions stay in the write-ahead journal.
        SqliteOptions ro;
        ro.readOnly = true;
        auto reader = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))), ro);
        QVERIFY(reader.ok());
        reader_ = std::move(reader).take();
        auto held = reader_->read();
        QVERIFY(held.ok());
        held_ = std::move(held).take();
        QVERIFY(commitVersions(svc.value(), "main", 10, 30));
        auto js = store_->journalStatus();
        QVERIFY(js.ok());
        QVERIFY(js.value().walBytes > 0);
    }

    void exportContainsEverything() {
        const SnapshotSummary before = summaryOf(*store_);
        // Initial version, 30 + 10 on main, 3 on the draft branch, and the stored candidate's own version object.
        QCOMPARE(before.revisions.size(), static_cast<std::size_t>(1 + 30 + 3 + 10 + 1));
        const QString target = dir_.filePath(QStringLiteral("out/song.mgarchive"));
        ArchiveRequest req;
        req.target = u8(target);
        req.renders = false;  // MG-676 FR-007: renders off is the MG-353 layout this test holds
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        QCOMPARE(QString::fromStdString(r.value().path), QString::fromStdString(req.target));
        // Only the archive in the output folder; no staging or partial leftovers.
        QCOMPARE(folderEntries(dir_.filePath(QStringLiteral("out"))), QStringList{QStringLiteral("song.mgarchive")});
        // Independent read of the container.
        auto d = readContainerDirectory(req.target);
        QVERIFY(d.ok());
        const auto entries = d.value();
        QCOMPARE(entries.size(), std::size_t(3));
        QCOMPARE(QString::fromStdString(entries[0].name), QStringLiteral("mgarchive.json"));
        QCOMPARE(QString::fromStdString(entries[1].name), QStringLiteral("backup/manifest.json"));
        QCOMPARE(QString::fromStdString(entries[2].name), QStringLiteral("backup/backup.sqlite"));
        for (const auto& e : entries) {
            QVERIFY(!QString::fromStdString(e.name).endsWith(QStringLiteral("-wal")));
            QVERIFY(!QString::fromStdString(e.name).endsWith(QStringLiteral("-shm")));
        }
        auto mtext = readContainerEntry(req.target, entries[0], kMaxArchiveManifestBytes);
        QVERIFY(mtext.ok());
        auto m = archiveManifestFromJson(mtext.value());
        QVERIFY(m.ok());
        QCOMPARE(m.value().transcripts, ArchiveTranscripts::Excluded);
        QCOMPARE(QString::fromStdString(m.value().workspaceId), QString::fromStdString(before.workspaceId));
        QCOMPARE(m.value().schemaVersion, kSchemaVersion);
        QCOMPARE(m.value().entries.size(), std::size_t(2));
        // Recompute each SHA-256 by extracting into an empty folder.
        QTemporaryDir x;
        for (std::size_t i = 1; i < entries.size(); ++i) {
            const QString out = x.filePath(QString::number(i));
            QVERIFY(extractContainerEntry(req.target, entries[i], u8(out)).ok());
            const QByteArray hash = QCryptographicHash::hash(fileBytes(out), QCryptographicHash::Sha256).toHex();
            bool listed = false;
            for (const auto& rec : m.value().entries)
                if (rec.name == entries[i].name) {
                    listed = true;
                    QCOMPARE(hash, QByteArray::fromStdString(rec.sha256));
                    QCOMPARE(static_cast<std::uint64_t>(fileBytes(out).size()), rec.bytes);
                }
            QVERIFY(listed);
        }
        // The snapshot alone: rollback journal in its header, opens on its own, same history as the live song.
        const QString alone = x.filePath(QStringLiteral("alone"));
        QVERIFY(QDir().mkpath(alone));
        QVERIFY(QFile::copy(x.filePath(QStringLiteral("2")), alone + QStringLiteral("/song.db")));
        const QByteArray header = fileBytes(alone + QStringLiteral("/song.db")).left(100);
        QCOMPARE(static_cast<int>(header[18]), 1);
        QCOMPARE(static_cast<int>(header[19]), 1);
        {
            SqliteOptions ro;
            ro.readOnly = true;
            auto copy = SqliteWorkspaceStore::open(u8(alone + QStringLiteral("/song.db")), ro);
            QVERIFY2(copy.ok(), copy.ok() ? "" : copy.error().message.c_str());
            const SnapshotSummary after = summaryOf(*copy.value());
            QCOMPARE(after.revisions, before.revisions);
            QVERIFY(after.branches == before.branches);
            QCOMPARE(after.blobDigest, before.blobDigest);
            QCOMPARE(after.sessions, before.sessions);
            QCOMPARE(after.tasks, before.tasks);
            QCOMPARE(after.candidates, before.candidates);
            QCOMPARE(after.decisions, before.decisions);
            QVERIFY(r.value().snapshot.snapshot == after);
            {
                auto rd = copy.value()->read();
                QVERIFY(rd.ok());
                auto tl = rd.value()->transcriptList();
                QVERIFY(tl.ok());
                QCOMPARE(tl.value().size(), std::size_t(0));
            }
            // The stored role candidate travels with the song.
            auto copySvc = WorkspaceService::open(*copy.value());
            QVERIFY(copySvc.ok());
            auto cands = mg::orch::listCandidates(copySvc.value(), task_);
            QVERIFY2(cands.ok(), cands.ok() ? "" : cands.error().message.c_str());
            QCOMPARE(cands.value().size(), std::size_t(1));
        }
        QCOMPARE(folderEntries(alone), QStringList{QStringLiteral("song.db")});
        // The live workspace still has its transcript and history.
        const SnapshotSummary live = summaryOf(*store_);
        QCOMPARE(live.revisions, before.revisions);
        TranscriptVault vault(*store_);
        auto list = vault.list();
        QVERIFY(list.ok());
        QCOMPARE(list.value().size(), std::size_t(1));
    }

    void noSecretsOrPaths() {
        const QString target = dir_.filePath(QStringLiteral("out/song.mgarchive"));
        const QByteArray bytes = fileBytes(target);
        QVERIFY(!bytes.isEmpty());
        QVERIFY(!bytes.contains("sk-ant-"));
        QVERIFY(!bytes.contains("TESTCIPHERTEXT"));
        QVERIFY(!bytes.contains("request words"));
        QVERIFY(!bytes.contains("C:\\Users"));
        QVERIFY(!bytes.contains("C:/Users"));
        QVERIFY(!bytes.contains(QDir::toNativeSeparators(dir_.path()).toUtf8()));
        QVERIFY(!bytes.contains(dir_.path().toUtf8()));
    }

    void inspectAndByteFlip() {
        const QString target = dir_.filePath(QStringLiteral("out/song.mgarchive"));
        QTemporaryDir scratchParent;
        const QString scratch = scratchParent.filePath(QStringLiteral("inspect"));
        auto ok = inspectArchive(u8(target), u8(scratch), sqliteStoreOpener());
        QVERIFY2(ok.ok(), ok.ok() ? "" : ok.error().message.c_str());
        QCOMPARE(ok.value().manifest.entries.size(), std::size_t(2));
        // Flip one byte inside the snapshot entry: refused.
        QByteArray bytes = fileBytes(target);
        auto d = readContainerDirectory(u8(target));
        QVERIFY(d.ok());
        const auto at = static_cast<qsizetype>(d.value()[2].dataOffset + 5000);
        bytes[at] = static_cast<char>(bytes[at] ^ 0x10);
        const QString flipped = dir_.filePath(QStringLiteral("flipped.mgarchive"));
        {
            QFile f(flipped);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(bytes);
        }
        const QString scratch2 = scratchParent.filePath(QStringLiteral("inspect2"));
        auto bad = inspectArchive(u8(flipped), u8(scratch2), sqliteStoreOpener());
        QVERIFY(!bad.ok());
        QVERIFY(bad.error().code == "ws.archive.crc" || bad.error().code == "ws.archive.hash");
    }

    void assetsListedWithLicences() {
        const QString a = dir_.filePath(QStringLiteral("render.wav"));
        const QString b = dir_.filePath(QStringLiteral("notes.txt"));
        {
            QFile f(a);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(70000, 'w'));
            QFile g(b);
            QVERIFY(g.open(QIODevice::WriteOnly));
            g.write("my own notes");
        }
        ArchiveRequest req;
        req.target = u8(dir_.filePath(QStringLiteral("out/with-assets.mgarchive")));
        req.renders = false;  // MG-676 FR-007: the MG-353 layout plus assets
        req.assets = {{"render.wav", "Rendered by me from this song; all rights held by me.", u8(a)},
                      {"notes.txt", "Written by me.", u8(b)}};
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
        QCOMPARE(r.value().manifest.assets.size(), std::size_t(2));
        QCOMPARE(QString::fromStdString(r.value().manifest.assets[0].first), QStringLiteral("notes.txt"));
        auto d = readContainerDirectory(req.target);
        QVERIFY(d.ok());
        QCOMPARE(d.value().size(), std::size_t(5));
        bool found = false;
        for (const auto& rec : r.value().manifest.entries)
            if (rec.name == "assets/render.wav") {
                found = true;
                QCOMPARE(QByteArray::fromStdString(rec.sha256), QCryptographicHash::hash(fileBytes(a), QCryptographicHash::Sha256).toHex());
            }
        QVERIFY(found);
    }

    void refusalsLeaveNothing() {
        const QString out = dir_.filePath(QStringLiteral("out"));
        const QStringList before = folderEntries(out);
        const QString a = dir_.filePath(QStringLiteral("render.wav"));
        const auto refuse = [&](ArchiveRequest req, const char* code) {
            auto r = exportArchive(*store_, req, sqliteStoreOpener());
            QVERIFY(!r.ok());
            QCOMPARE(QString::fromStdString(r.error().code), QString::fromLatin1(code));
            QVERIFY(r.error().message.find(u8(dir_.path())) == std::string::npos);
            QVERIFY(r.error().message.find(u8(QDir::toNativeSeparators(dir_.path()))) == std::string::npos);
            QCOMPARE(folderEntries(out), before);
        };
        ArchiveRequest base;
        base.target = u8(out + QStringLiteral("/new.mgarchive"));
        ArchiveRequest r1 = base;
        r1.target = u8(out + QStringLiteral("/song.mgarchive"));
        refuse(r1, "ws.archive.exists");
        ArchiveRequest r2 = base;
        r2.target = u8(out + QStringLiteral("/new.zip"));
        refuse(r2, "ws.archive.target");
        ArchiveRequest r3 = base;
        r3.target = u8(out + QStringLiteral("/missing/new.mgarchive"));
        refuse(r3, "ws.archive.target");
        ArchiveRequest r4 = base;
        r4.assets = {{"render.wav", "", u8(a)}};
        refuse(r4, "ws.archive.asset");
        ArchiveRequest r5 = base;
        r5.assets = {{"../render.wav", "mine", u8(a)}};
        refuse(r5, "ws.archive.asset");
        ArchiveRequest r6 = base;
        r6.assets = {{"render.wav", "mine", u8(a)}, {"RENDER.WAV", "mine", u8(a)}};
        refuse(r6, "ws.archive.asset");
        ArchiveRequest r7 = base;
        r7.assets = {{"folder", "mine", u8(dir_.filePath(QStringLiteral("song")))}};
        refuse(r7, "ws.archive.asset");
        ArchiveRequest r8 = base;
        r8.assets = {{".hidden", "mine", u8(a)}};
        refuse(r8, "ws.archive.asset");
        ArchiveRequest r9 = base;
        r9.assets = {{"render.wav", "line\nbreak", u8(a)}};
        refuse(r9, "ws.archive.asset");
        // No staging folder next to the song or the output.
        for (const auto& n : folderEntries(dir_.path())) QVERIFY(!n.startsWith(QStringLiteral(".mgarchive-staging-")));
    }

    // MG-1139: an export (renders and an asset) into a folder of 200+ characters succeeds and reads back; no staging
    // folder is left beside the target or in the system temporary folder. Before MG-1139 the read-back step failed
    // with ws.archive.io on Windows once the folder passed about 155 characters.
    void longFolderExport() {
        QString deep = dir_.filePath(QStringLiteral("long"));
        int i = 0;
        while (QDir::cleanPath(QDir(deep).absolutePath()).size() < 205)
            deep += QStringLiteral("/segment-%1-of-a-deep-project-folder").arg(++i);
        QVERIFY(QDir().mkpath(deep));
        const int length = static_cast<int>(QDir(deep).absolutePath().size());
        qInfo("longFolderExport: folder length %d", length);
        QVERIFY(length >= 200);
        const QString asset = dir_.filePath(QStringLiteral("long-asset.txt"));
        {
            QFile f(asset);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("an asset with a long name");
        }
        const QString temp = QDir::tempPath();
        const auto stagingIn = [](const QString& d) {
            QStringList out;
            for (const auto& n : folderEntries(d))
                if (n.startsWith(QStringLiteral(".mgarchive-staging-"))) out << n;
            return out;
        };
        const QStringList tempBefore = stagingIn(temp);
        ArchiveRequest req;
        req.target = u8(deep + QStringLiteral("/song.mgarchive"));
        req.renders = true;
        req.assets = {{std::string(60, 'a') + ".txt", "Written by me.", u8(asset)}};
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        QVERIFY(r.value().renderedHeads > 0);
        QCOMPARE(folderEntries(deep), QStringList{QStringLiteral("song.mgarchive")});
        QCOMPARE(stagingIn(temp), tempBefore);
        QTemporaryDir scratchParent;
        QVERIFY(scratchParent.isValid());
        auto back = inspectArchive(req.target, u8(scratchParent.filePath(QStringLiteral("x"))), sqliteStoreOpener());
        QVERIFY2(back.ok(), back.ok() ? "" : (back.error().code + ": " + back.error().message).c_str());
        QVERIFY(back.value().manifest == r.value().manifest);
    }

    void cleanupTestCase() {
        held_.reset();
        reader_.reset();
        store_.reset();
    }
};

MG_QTEST_GUILESS_MAIN(test_workspace_archive, TestWorkspaceArchive)
#include "test_workspace_archive.moc"
