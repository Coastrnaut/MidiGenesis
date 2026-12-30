// MG-624: refused plan texts are local-only drafts. On real SQLite files: a refused MG-593 attempt (scripted mock
// provider, nothing sent anywhere) keeps its MGL text; a default portable archive leaves it out (the snapshot manifest
// lists the "local_only_drafts" exclusion and the copy no longer holds the blob, while the refusal reasons stay and the
// imported attempt reports the text missing); an explicit request keeps it; a local backup keeps it like other drafts;
// a draft blob that a checkpoint also references is never removed; an accepted (person-repaired) plan stays.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>
#include <string>

#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::ws;

namespace {

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}

const char* kBad1 = "MGL 1\nSECTION\n";
const char* kBad2 = "MGL 1\nCOMPOSITION \"Kept\"\nTEMPO 100\nSECTION A EIGHT BARS\n";

bool hasBlob(WorkspaceStore& s, const std::string& hash) {
    auto rd = s.read();
    if (!rd.ok()) return false;
    return rd.value()->blobs().get(hash, BlobKind::Draft).ok();
}

}  // namespace

class TestRefusedPlanArchive : public QObject {
    Q_OBJECT

    QTemporaryDir dir_;
    std::unique_ptr<SqliteWorkspaceStore> store_;
    std::string refusedHash_, attempt_, sharedHash_;

    // Extracts the archive's snapshot and opens it read-only.
    std::unique_ptr<WorkspaceStore> openArchived(const QString& archive, const QString& scratch, BackupManifest* manifest) {
        auto in = inspectArchive(u8(archive), u8(scratch), sqliteStoreOpener());
        if (!in.ok()) return nullptr;
        if (manifest) *manifest = in.value().snapshot;
        auto copy = sqliteStoreOpener()(in.value().backupDirectory + "/" + kBackupDatabaseFile, true);
        if (!copy.ok()) return nullptr;
        return std::move(copy).take();
    }

private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        QVERIFY(QDir().mkpath(dir_.filePath(QStringLiteral("song"))));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("song/song.db"))));
        QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
        store_ = std::move(store).take();
        auto svc = WorkspaceService::create(*store_, "Refused plan song");
        QVERIFY(svc.ok());
        orch::SongSessionPlanner planner(svc.value());
        ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {reply(kBad1), reply(kBad2)});
        auto out = planner.run(p, orch::defaultPlanDraft(), "brief");
        QVERIFY(out.ok());
        QCOMPARE(out.value().status, orch::LlmPlanStatus::Refused);
        QCOMPARE(QString::fromStdString(out.value().refusedMgl), QString::fromUtf8(kBad2));
        attempt_ = out.value().attempt;
        refusedHash_ = contentHash(BlobKind::Draft, kBad2);
        QVERIFY(hasBlob(*store_, refusedHash_));
        // A checkpoint draft that an event also marks local-only must survive every copy (it is a checkpoint's draft).
        auto cp = saveDraft(svc.value(), "main", "mgl.source", "MGL 1\n");
        QVERIFY(cp.ok() && cp.value().draftHash);
        sharedHash_ = *cp.value().draftHash;
        auto tx = store_->write();
        QVERIFY(tx.ok());
        Json payload = Json::object();
        payload[orch::kLocalOnlyDraftField] = Json(sharedHash_);
        QVERIFY(tx.value()->appendEvent(EventRecord{processIdGenerator().next<IdKind::Event>().take(), "test.local_only", std::nullopt,
                                                    payload.dump(), utcNow()}).ok());
        QVERIFY(tx.value()->commit().ok());
    }

    void defaultArchiveLeavesRefusedTextOut() {
        const QString target = dir_.filePath(QStringLiteral("out/default.mgarchive"));
        QVERIFY(QDir().mkpath(dir_.filePath(QStringLiteral("out"))));
        ArchiveRequest req;
        req.target = u8(target);
        QCOMPARE(req.localDrafts, ArchiveLocalDrafts::Excluded);
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        bool listed = false;
        for (const auto& e : r.value().snapshot.excluded) listed = listed || e == kLocalOnlyDraftsExclusion;
        QVERIFY(listed);
        // The refused text is not in the archive file at all.
        QFile f(target);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(!f.readAll().contains("COMPOSITION \"Kept\""));
        BackupManifest m;
        auto copy = openArchived(target, dir_.filePath(QStringLiteral("x1")), &m);
        QVERIFY(copy);
        QVERIFY(!hasBlob(*copy, refusedHash_));
        QVERIFY(hasBlob(*copy, sharedHash_));  // checkpoint draft kept
        auto svc = WorkspaceService::open(*copy);
        QVERIFY(svc.ok());
        orch::SongSessionPlanner planner(svc.value());
        auto v = planner.attempt(attempt_);
        QVERIFY(v.ok() && v.value());
        QCOMPARE(v.value()->status, orch::LlmPlanStatus::Refused);
        QVERIFY(!v.value()->reasons.empty());  // the reasons travel
        QVERIFY(v.value()->refusedMglMissing);
        QVERIFY(v.value()->refusedMgl.empty());
        QCOMPARE(QString::fromStdString(v.value()->refusedMglHash), QString::fromStdString(refusedHash_));
    }

    // MG-5293: the text of a failed plan request stays out too, and the flow's note says so in the copy.
    void failedAttemptTextStaysLocal() {
        QVERIFY(QDir().mkpath(dir_.filePath(QStringLiteral("failed"))));
        auto store = SqliteWorkspaceStore::open(u8(dir_.filePath(QStringLiteral("failed/song.db"))));
        QVERIFY(store.ok());
        auto svc = WorkspaceService::create(*store.value(), "Failed plan song");
        QVERIFY(svc.ok());
        orch::SongSessionPlanner planner(svc.value());
        planner.setKeepUnusedText(true);
        auto cut = reply(kBad2);
        cut.stopReason = ai::StopReason::MaxTokens;
        ai::ScriptedModelProvider p("scripted-planner", ai::claudeCapabilities(), {cut});
        const auto out = planner.run(p, orch::defaultPlanDraft(), "brief");
        QVERIFY(out.ok());
        QCOMPARE(out.value().status, orch::LlmPlanStatus::ProviderFailed);
        const auto here = composer::flowSnapshot(svc.value(), "main");
        QVERIFY(here.ok());
        QVERIFY2(QString::fromStdString(here.value().note).contains(QStringLiteral(" Its text is kept in this song:")), here.value().note.c_str());

        const QString target = dir_.filePath(QStringLiteral("failed/copy.mgarchive"));
        ArchiveRequest req;
        req.target = u8(target);
        const auto r = exportArchive(*store.value(), req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        auto copy = openArchived(target, dir_.filePath(QStringLiteral("x5")), nullptr);
        QVERIFY(copy);
        QVERIFY(!hasBlob(*copy, contentHash(BlobKind::Draft, kBad2)));
        auto there = WorkspaceService::open(*copy);
        QVERIFY(there.ok());
        const auto note = composer::flowSnapshot(there.value(), "main");
        QVERIFY(note.ok());
        QCOMPARE(QString::fromStdString(note.value().note),
                 QStringLiteral("The last plan request failed (incomplete). Its text is not in this copy (archives leave refused plans out). Ask again or continue offline."));
    }

    void explicitIncludeKeepsIt() {
        const QString target = dir_.filePath(QStringLiteral("out/included.mgarchive"));
        ArchiveRequest req;
        req.target = u8(target);
        req.localDrafts = ArchiveLocalDrafts::Included;
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        for (const auto& e : r.value().snapshot.excluded) QVERIFY(e != kLocalOnlyDraftsExclusion);
        auto copy = openArchived(target, dir_.filePath(QStringLiteral("x2")), nullptr);
        QVERIFY(copy);
        QVERIFY(hasBlob(*copy, refusedHash_));
    }

    void localBackupKeepsIt() {
        BackupRequest br;
        br.root = u8(dir_.filePath(QStringLiteral("backups")));
        QVERIFY(br.includeLocalOnlyDrafts);
        auto b = createBackup(*store_, br, sqliteStoreOpener());
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        for (const auto& e : b.value().manifest.excluded) QVERIFY(e != kLocalOnlyDraftsExclusion);
        auto copy = sqliteStoreOpener()(b.value().directory + "/" + kBackupDatabaseFile, true);
        QVERIFY(copy.ok());
        QVERIFY(hasBlob(*copy.value(), refusedHash_));
        QVERIFY(verifyBackupFolder(b.value().directory, sqliteStoreOpener()).ok());
    }

    // MG-1980: the rejected repair turn (reply 1) travels as codes and hash; its text stays local (backups keep it).
    void repairTurnTextStaysLocal() {
        auto svc = WorkspaceService::open(*store_);
        QVERIFY(svc.ok());
        orch::SongSessionPlanner planner(svc.value());
        auto local = planner.attempt(attempt_);
        QVERIFY(local.ok() && local.value());
        QCOMPARE(int(local.value()->rejectedTurns.size()), 2);
        const auto turn1 = local.value()->rejectedTurns[0];
        QCOMPARE(turn1.turn, 1);
        QCOMPARE(QString::fromStdString(turn1.availability), QStringLiteral("present"));
        QVERIFY(!turn1.codes.empty() && !turn1.textHash.empty());
        QVERIFY(hasBlob(*store_, turn1.textHash));
        const QString target = dir_.filePath(QStringLiteral("out/repair-turn.mgarchive"));
        ArchiveRequest req;
        req.target = u8(target);
        auto r = exportArchive(*store_, req, sqliteStoreOpener());
        QVERIFY2(r.ok(), r.ok() ? "" : (r.error().code + ": " + r.error().message).c_str());
        auto copy = openArchived(target, dir_.filePath(QStringLiteral("x4")), nullptr);
        QVERIFY(copy);
        QVERIFY(!hasBlob(*copy, turn1.textHash));  // no rejected text blob in the archive
        auto csvc = WorkspaceService::open(*copy);
        QVERIFY(csvc.ok());
        orch::SongSessionPlanner cp(csvc.value());
        auto v = cp.attempt(attempt_);
        QVERIFY(v.ok() && v.value());
        QCOMPARE(int(v.value()->rejectedTurns.size()), 2);
        const auto& t = v.value()->rejectedTurns[0];
        QCOMPARE(t.turn, 1);
        QVERIFY(t.codes == turn1.codes);
        QCOMPARE(QString::fromStdString(t.textHash), QString::fromStdString(turn1.textHash));
        QCOMPARE(QString::fromStdString(t.availability), QStringLiteral("not_in_copy"));
        QVERIFY(t.text.empty());
        BackupRequest br;
        br.root = u8(dir_.filePath(QStringLiteral("backups-turn")));
        auto b = createBackup(*store_, br, sqliteStoreOpener());
        QVERIFY2(b.ok(), b.ok() ? "" : b.error().message.c_str());
        auto kept = sqliteStoreOpener()(b.value().directory + "/" + kBackupDatabaseFile, true);
        QVERIFY(kept.ok());
        QVERIFY(hasBlob(*kept.value(), turn1.textHash));  // a local backup keeps the text
    }

    void acceptedRepairStays() {
        auto svc = WorkspaceService::open(*store_);
        QVERIFY(svc.ok());
        orch::SongSessionPlanner planner(svc.value());
        const std::string good = "MGL 1\nCOMPOSITION \"Fixed\"\nTEMPO 100\nSECTION A 8 BARS\n";
        auto rep = planner.repairRefused(attempt_, good, orch::defaultPlanDraft(), orch::TaskActor::user());
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QCOMPARE(rep.value().status, orch::LlmPlanStatus::Proposed);
        const QString target = dir_.filePath(QStringLiteral("out/repaired.mgarchive"));
        ArchiveRequest req;
        req.target = u8(target);
        QVERIFY(exportArchive(*store_, req, sqliteStoreOpener()).ok());
        auto copy = openArchived(target, dir_.filePath(QStringLiteral("x3")), nullptr);
        QVERIFY(copy);
        auto csvc = WorkspaceService::open(*copy);
        QVERIFY(csvc.ok());
        orch::SongSessionPlanner cp(csvc.value());
        auto v = cp.attempt(attempt_);
        QVERIFY(v.ok() && v.value());
        QCOMPARE(v.value()->status, orch::LlmPlanStatus::Proposed);
        QVERIFY(v.value()->draft.has_value());
        QCOMPARE(QString::fromStdString(v.value()->mgl), QString::fromStdString(good));
        QVERIFY(v.value()->provenance.personRepaired);
        QVERIFY(!hasBlob(*copy, contentHash(BlobKind::Draft, good)));  // the edit text itself stays local
    }
};

MG_QTEST_GUILESS_MAIN(test_refused_plan_archive, TestRefusedPlanArchive)
#include "test_refused_plan_archive.moc"
