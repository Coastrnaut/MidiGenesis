// MG-390 portable history on real SQLite files: a workspace with versions on main, an alternative with its own edits, an
// assistant candidate promoted to an alternative with a version name, a candidate staged and accepted into main, a
// recorded cleanup of an unwanted candidate and a stored transcript (private marker text; a key-shaped fake string is
// refused by the vault before storage) is exported as an
// .mgarchive and imported as a new workspace. The archive's backup manifest carries the history description; the
// imported workspace's description equals the source's exactly; every version decodes there with the same content hash;
// the graph check is clean; neither the marker nor the fake key appears in the archive file or the imported workspace, which holds
// no transcript. A backup whose manifest history was altered is refused; a manifest without history still verifies.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <map>
#include <string>

#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/history_manifest.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {
constexpr const char* kFakeKey = "sk-ant-fake-history-portability-key-0000";
// Private transcript content (transcripts may hold unreleased musical ideas); a key-shaped string is refused by the vault.
constexpr const char* kPrivateMarker = "private-transcript-marker-7f3a19";

// Test-only transform that keeps the text readable, so a leak of the planted string would be visible in any file.
class PlainTestCipher : public TranscriptCipher {
public:
    std::string scheme() const override { return "test-only-v1"; }
    mg::Result<std::string> protect(std::string_view p) override { return std::string(p); }
    mg::Result<std::string> unprotect(std::string_view c) override { return std::string(c); }
};

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

mg::Composition song() {
    mg::Composition c;
    c.title = "Portable";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return false;
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.reason = "edit";
    return s.commit(r, Actor::user()).ok();
}

SavedCandidate candidate(WorkspaceService& s, int note) {
    auto head = s.snapshot("main").value();
    mg::Composition c = head.envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += 5;
    return saveCandidate(s, head, "candidate/lead", envelopeFromScore(c).value(), "melody", "idea", "", std::nullopt).value();
}

HistoryManifest historyOf(WorkspaceStore& store) {
    auto rd = store.read();
    return buildHistoryManifest(*rd.value()).value();
}

bool fileContains(const QString& path, const std::string& needle) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    return f.readAll().contains(QByteArray::fromStdString(needle));
}
}  // namespace

class TestHistoryPortability : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;

private slots:
    void roundtripPreservesHistory();
    void alteredHistoryRefused();
};

void TestHistoryPortability::roundtripPreservesHistory() {
    QVERIFY(dir_.isValid());
    QVERIFY(QDir(dir_.path()).mkpath("song"));
    QVERIFY(QDir(dir_.path()).mkpath("in"));
    auto store = SqliteWorkspaceStore::open(u8(dir_.filePath("song/song.db")));
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "Portable song");
    QVERIFY(svc.ok());
    auto& s = svc.value();
    QVERIFY(edit(s, "main", [](mg::Composition& c) { c = song(); }));
    QVERIFY(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 1; }));
    QVERIFY(s.createBranch("Alt idea", BranchKind::Alternative, "main", Actor::user()).ok());
    QVERIFY(edit(s, "Alt idea", [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 3; }));
    const auto keep = candidate(s, 2);
    const auto merged = candidate(s, 3);
    const auto removed = candidate(s, 4);
    QVERIFY(s.promoteCandidate(PromotionRequest{keep.revision.str(), keep.hash, "Kept melody", "Melody take", "", std::nullopt}, Actor::user()).ok());
    {
        auto staged = stagePromotion(s, "main", merged.revision.str(), merged.hash);
        QVERIFY(staged.ok());
        auto person = DocumentBridge::attach(s, "main");
        QVERIFY(person.ok());
        QVERIFY(commitPromotion(person.value(), staged.value(), "take").ok());
    }
    QVERIFY(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[7].pitch += 1; }));
    {
        std::string code;
        {
            auto rd = store.value()->read();  // released before the write below (one open transaction per adapter)
            auto plan = previewCleanup(*rd.value(), {removed.revision});
            QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
            code = plan->code;
        }
        QVERIFY(s.cleanupCandidates({removed.revision}, code, Actor::user()).ok());
    }
    // A stored transcript holding a key-shaped fake string (export-excluded by default).
    {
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
        auto seq = ProviderAuditLog(*store.value()).append(e);
        QVERIFY(seq.ok());
        TranscriptVault vault(*store.value());
        QVERIFY(vault.configure(true, 30).ok());
        PlainTestCipher cipher;
        auto refused = vault.save(seq.value(), TranscriptText{std::string("request ") + kFakeKey, "response"}, cipher);
        QVERIFY(!refused.ok());  // keys never reach the workspace at all (ws.transcript.unredacted)
        QVERIFY(vault.save(seq.value(), TranscriptText{std::string("request ") + kPrivateMarker, "response"}, cipher).ok());
        // Positive control: the marker really is in the live database (so its absence below is meaningful).
        QVERIFY(store.value()->checkpointJournal(JournalCheckpointMode::Truncate).ok());
        QVERIFY(fileContains(dir_.filePath("song/song.db"), kPrivateMarker));
    }
    const HistoryManifest source = historyOf(*store.value());
    QVERIFY(source.removedSequences.size() == 1);
    std::map<std::string, std::string> hashes;
    for (const auto& r : source.revisions) hashes[r.id] = r.envelope;

    const QString archive = dir_.filePath("song.mgarchive");
    ArchiveRequest req;
    req.target = u8(archive);
    auto exported = exportArchive(*store.value(), req, sqliteStoreOpener());
    QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
    QVERIFY(exported->snapshot.snapshot.history.has_value());
    QVERIFY(*exported->snapshot.snapshot.history == source);  // the archive's manifest carries the whole history
    QVERIFY(!fileContains(archive, kFakeKey) && !fileContains(archive, kPrivateMarker));  // no transcript text travels

    const QString target = dir_.filePath("in/received");
    auto imported = importArchiveAsNewWorkspace(u8(archive), u8(target), "song.db", sqliteStoreOpener());
    QVERIFY2(imported.ok(), imported.ok() ? "" : (imported.error().code + ": " + imported.error().message).c_str());
    QVERIFY(!fileContains(target + "/song.db", kFakeKey) && !fileContains(target + "/song.db", kPrivateMarker));
    auto copy = SqliteWorkspaceStore::open(u8(target + "/song.db"));
    QVERIFY(copy.ok());
    QVERIFY(historyOf(*copy.value()) == source);  // every revision, branch head, name, removed sequence and object
    auto opened = WorkspaceService::open(*copy.value());
    QVERIFY(opened.ok());
    for (const auto& [id, hash] : hashes) {
        auto snap = opened->snapshotAt(id);
        QVERIFY2(snap.ok(), id.c_str());
        QCOMPARE(QString::fromStdString(snap->token.contentHash), QString::fromStdString(hash));
    }
    QVERIFY(opened->verifyGraph(true).value().ok());
    QVERIFY(opened->snapshot("Kept melody").ok() && opened->snapshot("Alt idea").ok());
    QCOMPARE(QString::fromStdString(opened->findVersionName("Melody take")->revision.str()), QString::fromStdString(keep.revision.str()));
    TranscriptVault importedVault(*copy.value());
    auto list = importedVault.list();
    QVERIFY(list.ok() && list->empty());
    auto rd = copy.value()->read();
    QVERIFY(verifyHistoryObjects(*rd.value(), source).ok());
}

void TestHistoryPortability::alteredHistoryRefused() {
    QTemporaryDir dir;
    auto store = SqliteWorkspaceStore::open(u8(dir.filePath("song.db")));
    QVERIFY(store.ok());
    auto svc = WorkspaceService::create(*store.value(), "Tamper");
    QVERIFY(svc.ok());
    QVERIFY(edit(svc.value(), "main", [](mg::Composition& c) { c = song(); }));
    BackupRequest req;
    req.root = u8(dir.filePath("backups"));
    auto made = createBackup(*store.value(), req, sqliteStoreOpener());
    QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
    QVERIFY(verifyBackupFolder(made->directory, sqliteStoreOpener()).ok());
    const std::string manifestPath = made->directory + "/" + kBackupManifestFile;
    auto writeManifest = [&](const std::string& bytes) {
        QFile f(QString::fromStdString(manifestPath));
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(QByteArray::fromStdString(bytes)) == static_cast<qint64>(bytes.size());
    };
    std::string text;
    {
        QFile f(QString::fromStdString(manifestPath));
        QVERIFY(f.open(QIODevice::ReadOnly));
        text = f.readAll().toStdString();
    }
    auto j = mg::Json::parse(text).value();
    // Older manifest (no history section): still verifies.
    {
        mg::Json old = j;
        mg::Json snap = old["snapshot"];
        mg::Json stripped = mg::Json::object();
        for (const auto& [k, v] : snap.asObject())
            if (k != "history") stripped[k] = v;
        old["snapshot"] = stripped;
        QVERIFY(writeManifest(old.dump()));
        QVERIFY(verifyBackupFolder(made->directory, sqliteStoreOpener()).ok());
    }
    // Altered history (a version renamed in the description, digest recomputed): refused.
    {
        auto parsed = manifestFromJson(text).value();
        QVERIFY(parsed.snapshot.history.has_value());
        HistoryManifest h = *parsed.snapshot.history;
        h.names.push_back({"Invented", h.revisions.back().id});
        auto rehashed = historyManifestFromJson(historyManifestToJson(h));  // digest no longer matches: refused here
        QVERIFY(!rehashed.ok());
        mg::Json alt = j;
        mg::Json snap = alt["snapshot"];
        mg::Json hist = snap["history"];
        hist["removed_sequences"] = mg::Json::array();
        mg::Json seqs = mg::Json::array();
        seqs.push(mg::Json(static_cast<std::int64_t>(99)));
        hist["removed_sequences"] = seqs;
        snap["history"] = hist;
        alt["snapshot"] = snap;
        QVERIFY(writeManifest(alt.dump()));
        auto v = verifyBackupFolder(made->directory, sqliteStoreOpener());
        QVERIFY(!v.ok());
        QVERIFY2(v.error().code == "ws.backup.manifest" || v.error().code == "ws.backup.mismatch", v.error().code.c_str());
    }
}

MG_QTEST_MAIN(test_history_portability, TestHistoryPortability)
#include "test_history_portability.moc"
