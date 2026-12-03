// MG-347: backup creation on real SQLite files. Versions are committed while the write-ahead journal still holds them
// (no fold; the store stays open, journal size > 0) and a second reader connection holds an older snapshot; the backup
// is a VACUUM INTO snapshot verified before it is published. Checks: the manifest equals the one recomputed from the
// copy; the folder holds exactly backup.sqlite and manifest.json; the copy, copied to a new folder and opened writable
// there as its own workspace, has every live version (same ids, same verified content) and the same branch heads;
// transcript rows and settings are scrubbed from the copy by default (kept on request) while the live workspace keeps
// them; a corrupted copy and a tampered manifest are rejected; a read-only opener can back up; the live workspace is not
// written (event count and heads equal). Process-level evidence only; no power-cut claim.
#include "mg_test_main.h"
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <string>

#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

mg::Composition scoreWith(int offset) {
    mg::Composition c;
    c.title = "Backup";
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

class TestOnlyCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override {
        std::string out = "TEST";
        for (char c : p) out.push_back(static_cast<char>(static_cast<unsigned char>(c) ^ 0x5a));
        return out;
    }
    mg::Result<std::string> unprotect(std::string_view c) override { return std::string(c.substr(4)); }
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

struct Live {
    std::size_t events = 0;
    std::vector<std::pair<std::string, std::string>> heads;
    std::size_t transcripts = 0;
    bool operator==(const Live&) const = default;
};

Live liveState(WorkspaceStore& store) {
    Live l;
    auto rd = store.read();
    if (!rd.ok()) return l;
    auto ev = rd.value()->events(1000000);
    if (ev.ok()) l.events = ev->size();
    auto br = rd.value()->branches();
    if (br.ok())
        for (const auto& b : br.value()) l.heads.emplace_back(b.name, b.head ? b.head->str() : std::string());
    auto tr = rd.value()->transcriptList();
    if (tr.ok()) l.transcripts = tr->size();
    return l;
}

std::string u8(const QString& s) { return s.toStdString(); }

}  // namespace

class TestWorkspaceBackup : public QObject {
    Q_OBJECT

private slots:
    void backupWithActiveJournalRestoresEqual();
    void corruptionAndTamperingRejected();
    void readOnlyOpenerAndTranscriptOptIn();
};

void TestWorkspaceBackup::backupWithActiveJournalRestoresEqual() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string db = u8(dir.filePath("workspace.sqlite"));
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok());
    QVERIFY(commitVersions(svc.value(), 100, 0));
    // A transcript and its settings (opt-in feature, test-only cipher).
    TranscriptVault vault(*store.value());
    QVERIFY(vault.configure(true, 30).ok());
    TestOnlyCipher cipher;
    const std::int64_t audit = addAudit(*store.value());
    QVERIFY(audit > 0);
    QVERIFY(vault.save(audit, TranscriptText{"request text", "response text"}, cipher).ok());

    // Second connection holding a read snapshot while more versions are committed.
    SqliteOptions ro;
    ro.readOnly = true;
    auto reader = SqliteWorkspaceStore::open(db, ro);
    QVERIFY(reader.ok());
    auto held = reader.value()->read();
    QVERIFY(held.ok());
    QVERIFY(commitVersions(svc.value(), 5, 100));
    auto js = store.value()->journalStatus();
    QVERIFY(js.ok());
    QVERIFY2(js->walBytes > 0, "committed versions must still be in the write-ahead journal");
    const Live before = liveState(*store.value());
    QCOMPARE(before.transcripts, std::size_t(1));

    BackupRequest req;
    req.root = u8(dir.filePath("backups"));
    req.label = "first";
    QElapsedTimer timer;
    timer.start();
    auto info = createBackup(*store.value(), req, sqliteStoreOpener());
    const qint64 ms = timer.elapsed();
    if (!info.ok()) qWarning() << info.error().code.c_str() << info.error().message.c_str();
    QVERIFY(info.ok());
    qInfo("MG-347 backup of %d versions (journal %lld bytes) created and verified in %lld ms", int(info->manifest.snapshot.revisions.size()),
          static_cast<long long>(js->walBytes), static_cast<long long>(ms));
    QVERIFY(ms < 10000);
    QCOMPARE(liveState(*store.value()), before);  // the live workspace was not written
    QCOMPARE(QDir(QString::fromStdString(info->directory)).entryList(QDir::Files | QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot),
             QStringList({QString(kBackupDatabaseFile), QString(kBackupManifestFile)}));
    QCOMPARE(QDir(QString::fromStdString(req.root)).entryList(QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot).size(), 1);

    // Manifest matches snapshot: recomputed from the copy, field by field.
    auto verified = verifyBackupFolder(info->directory, sqliteStoreOpener());
    QVERIFY(verified.ok());
    QVERIFY(verified.value() == info->manifest);
    auto liveSummary = summarizeSnapshot(*store.value()->read().value());
    QVERIFY(liveSummary.ok());
    QCOMPARE(info->manifest.snapshot.revisions, liveSummary->revisions);  // includes journal-only versions
    QCOMPARE(info->manifest.snapshot.branches, liveSummary->branches);
    QCOMPARE(info->manifest.snapshot.revisions.size(), std::size_t(106));  // initial + 105 edits

    // Restore: copy to a new folder and open it writable there as its own workspace.
    const QString restoreDir = dir.filePath("restored");
    QVERIFY(QDir().mkpath(restoreDir));
    const QString restoredDb = restoreDir + "/workspace.sqlite";
    QVERIFY(QFile::copy(QString::fromStdString(info->directory) + "/" + kBackupDatabaseFile, restoredDb));
    {
        auto rs = SqliteWorkspaceStore::open(u8(restoredDb));
        QVERIFY(rs.ok());
        auto rsvc = WorkspaceService::open(*rs.value());
        QVERIFY(rsvc.ok());
        auto liveHist = svc->history("main", kMaxHistoryLimit);
        auto copyHist = rsvc->history("main", kMaxHistoryLimit);
        QVERIFY(liveHist.ok() && copyHist.ok());
        QCOMPARE(copyHist->size(), liveHist->size());
        for (std::size_t i = 0; i < liveHist->size(); ++i) {
            const auto& id = liveHist.value()[i].record.id.str();
            auto a = svc->snapshotAt(id);
            auto b = rsvc->snapshotAt(id);
            QVERIFY(a.ok() && b.ok());
            QCOMPARE(b->revision.envelopeHash, a->revision.envelopeHash);
        }
        QCOMPARE(rsvc->snapshot("main")->revision.id.str(), svc->snapshot("main")->revision.id.str());
        QCOMPARE(liveState(*rs.value()).transcripts, std::size_t(0));  // scrubbed from the copy
        auto settings = rs.value()->read().value()->transcriptSettings();
        QVERIFY(settings.ok() && !settings.value());
        auto problems = rs.value()->integrityProblems();
        QVERIFY(problems.ok() && problems->empty());
    }
    QCOMPARE(liveState(*store.value()).transcripts, std::size_t(1));  // the live workspace keeps its transcript
    held.value().reset();
}

void TestWorkspaceBackup::corruptionAndTamperingRejected() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string db = u8(dir.filePath("workspace.sqlite"));
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok() && commitVersions(svc.value(), 10, 0));
    BackupRequest req;
    req.root = u8(dir.filePath("backups"));
    auto info = createBackup(*store.value(), req, sqliteStoreOpener());
    QVERIFY(info.ok());
    const QString copy = QString::fromStdString(info->directory) + "/" + kBackupDatabaseFile;
    // Flip bytes in the middle of the copy.
    {
        QFile f(copy);
        QVERIFY(f.open(QIODevice::ReadWrite));
        QByteArray all = f.readAll();
        for (qsizetype i = all.size() / 2; i < all.size() / 2 + 64; ++i) all[i] = static_cast<char>(all[i] ^ 0x5a);
        QVERIFY(f.seek(0));
        QCOMPARE(f.write(all), all.size());
    }
    auto bad = verifyBackupFolder(info->directory, sqliteStoreOpener());
    QVERIFY(!bad.ok());
    QCOMPARE(QString::fromStdString(bad.error().code), QStringLiteral("ws.backup.hash"));
    // A second backup whose manifest is rewritten to claim another head.
    req.now = UtcTime{utcNow().ms + 1000};
    auto second = createBackup(*store.value(), req, sqliteStoreOpener());
    QVERIFY(second.ok());
    BackupManifest m = second->manifest;
    m.snapshot.revisions.pop_back();
    const QString manifestPath = QString::fromStdString(second->directory) + "/" + kBackupManifestFile;
    QVERIFY(QFile::remove(manifestPath));
    {
        QFile f(manifestPath);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray::fromStdString(manifestToJson(m)));
    }
    auto tampered = verifyBackupFolder(second->directory, sqliteStoreOpener());
    QVERIFY(!tampered.ok());
    QCOMPARE(QString::fromStdString(tampered.error().code), QStringLiteral("ws.backup.mismatch"));
    // A backup cannot be taken while a write transaction is open on the same connection.
    {
        auto tx = store.value()->write();
        QVERIFY(tx.ok());
        req.now = UtcTime{utcNow().ms + 2000};
        auto busy = createBackup(*store.value(), req, sqliteStoreOpener());
        QVERIFY(!busy.ok());
        QCOMPARE(QString::fromStdString(busy.error().code), QStringLiteral("ws.store.busy"));
    }
    auto list = listBackups(req.root);
    QVERIFY(list.ok());
    QCOMPARE(list->size(), std::size_t(2));  // the refused attempt left nothing
}

void TestWorkspaceBackup::readOnlyOpenerAndTranscriptOptIn() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const std::string db = u8(dir.filePath("workspace.sqlite"));
    auto store = SqliteWorkspaceStore::open(db);
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "song");
    QVERIFY(svc.ok() && commitVersions(svc.value(), 3, 0));
    TranscriptVault vault(*store.value());
    QVERIFY(vault.configure(true, 30).ok());
    TestOnlyCipher cipher;
    const std::int64_t audit = addAudit(*store.value());
    QVERIFY(vault.save(audit, TranscriptText{"q", "a"}, cipher).ok());

    SqliteOptions ro;
    ro.readOnly = true;
    auto second = SqliteWorkspaceStore::open(db, ro);
    QVERIFY(second.ok());
    const Live before = liveState(*store.value());
    BackupRequest req;
    req.root = u8(dir.filePath("backups"));
    req.includeTranscripts = true;
    auto info = createBackup(*second.value(), req, sqliteStoreOpener());
    if (!info.ok()) qWarning() << info.error().code.c_str() << info.error().message.c_str();
    QVERIFY(info.ok());
    QVERIFY(info->manifest.excluded.empty());
    QCOMPARE(liveState(*store.value()), before);
    QVERIFY(verifyBackupFolder(info->directory, sqliteStoreOpener()).ok());
    auto copy = SqliteWorkspaceStore::open(info->directory + "/" + kBackupDatabaseFile, ro);
    QVERIFY(copy.ok());
    QCOMPARE(liveState(*copy.value()).transcripts, std::size_t(1));  // kept on request
}

MG_QTEST_GUILESS_MAIN(test_workspace_backup, TestWorkspaceBackup)
#include "test_workspace_backup.moc"
