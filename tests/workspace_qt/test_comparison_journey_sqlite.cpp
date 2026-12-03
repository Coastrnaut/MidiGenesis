// MG-511 comparison journey gate on a real SQLite song file (no window, no provider; scripted candidates are labelled
// mock). Compare (MG-497 browser, MG-498 note diff, MG-502 metrics), listen (MG-500 A/B switch plan: same tick; a plan
// check, no listening claim), prefer (MG-503 annotations, MG-504 choices, a saved view preference), revise (MG-505
// offline revision -> child candidate), rank (MG-506), decide (MG-507 keep as alternative, MG-508 partial acceptance of
// the child, MG-509 rejection, MG-510 export), then close and reopen the file (normal and read-only): the MG-511
// fingerprint (exact candidate bytes, decisions, branches, origin, annotations, choices, revision requests, rejections,
// view preference, zero provider attempts), the browser rows, raw candidate blobs and the export manifest identities are
// identical; main changed exactly once, by the person; read-only writes are refused.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/core/json.h"
#include "midigenesis/export/ab_audition.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_browser.h"
#include "midigenesis/orchestration/candidate_export.h"
#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/compare_metrics.h"
#include "midigenesis/orchestration/comparison_journey.h"
#include "midigenesis/orchestration/preference_feedback.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/orchestration/variant_ranking.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
std::unique_ptr<ws::SqliteWorkspaceStore> openStore(const QString& path, bool readOnly = false) {
    ws::SqliteOptions o;
    o.readOnly = readOnly;
    auto s = ws::SqliteWorkspaceStore::open(path.toStdString(), o);
    if (!s.ok()) qFatal("open failed: %s", s.error().message.c_str());
    return std::move(s).take();
}
std::string browserText(ws::WorkspaceService& song, SessionService& sessions) {
    std::string t;
    for (const auto& r : browseCandidates(song, sessions).take().rows)
        t += r.candidate + "|" + std::string(candidateStatusName(r.status)) + "|" + (r.baseMoved ? "moved" : "head") + ";";
    return t;
}
std::string rawBlobs(ws::WorkspaceStore& store, const std::vector<std::string>& records) {
    std::string out;
    auto rd = store.read().take();
    for (const auto& h : records) out += rd->blobs().get(h, ws::BlobKind::Candidate).take() + "\n";
    return out;
}
const std::vector<std::pair<std::string, std::string>> kViews{{"song", "comparison.layout"}};
}  // namespace

class TestComparisonJourneySqlite : public QObject {
    Q_OBJECT
private slots:
    void compareListenReviseDecideAndResume() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("workspace.sqlite"));
        QDir().mkpath(dir.filePath(QStringLiteral("exports")));
        const std::string exportDir = dir.filePath(QStringLiteral("exports")).toStdString();
        ws::TaskId task;
        ws::SessionId sid;
        JourneyFingerprint before;
        std::string browserBefore, blobsBefore, mainAfterJourney, exportedRevision, exportedHash;
        std::vector<std::string> records;
        {
            auto store = openStore(path);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::create(*store, "comparison journey", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            {
                auto tx = store->write().take();  // transcripts disabled: nothing raw is needed to resume
                QVERIFY(tx->putTranscriptSettings(ws::TranscriptSettingsRecord{false, 1, ws::UtcTime{1700000000000}}).ok());
                QVERIFY(tx->commit().ok());
            }
            SessionService sessions(*store, ids, mgtest::StepClock{});
            sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
            auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
            task = a.record.task;
            const std::string mainStart = song.snapshot("main")->token.str();

            qInfo("step: %s", "compare"); // ---- compare ----
            auto browser = browseCandidates(song, sessions).take();
            QCOMPARE(browser.rows.size(), std::size_t(2));
            for (const auto& r : browser.rows) QVERIFY(r.status == CandidateStatus::Undecided && r.mock);
            for (const auto* c : {&a, &b}) {
                auto nd = candidateNoteDiff(song, c->recordHash).take();
                QCOMPARE(nd.diff.added, std::size_t(1));
                QCOMPARE(nd.diff.removed + nd.diff.changed, std::size_t(0));
            }
            auto metrics = compareCandidateMetrics(song, CompareMetricsRequest{{a.recordHash, b.recordHash}, true, {}, std::nullopt, {}}).take();
            QCOMPARE(metrics.columns.size(), std::size_t(3));  // reference + two candidates
            QVERIFY(!metrics.fingerprint.empty());

            qInfo("step: %s", "listen"); // ---- listen (logical A/B plan: the switch lands on the same tick) ----
            const auto baseSong = song.snapshot("main")->envelope.score;
            const auto candSong = song.snapshotAt(a.record.candidateRevision.str())->envelope.score;
            const double pos = baseSong.timeMap.tickToSeconds(2 * mgtest::kModeBar);
            auto sw = exporter::planAbSwitch(baseSong, candSong, pos, true, exporter::AbSide::B);
            QCOMPARE(candSong.timeMap.secondsToTick(sw.toSeconds), baseSong.timeMap.secondsToTick(pos));
            QVERIFY(sw.resume);

            qInfo("step: %s", "the person"); // ---- the person's preferences ----
            QVERIFY(saveCandidateAnnotation(song, ids, a.recordHash, {"Warm.", true, {"keeper"}}, TaskActor::user(), ws::UtcTime{1700000100000}).ok());
            QVERIFY(saveCandidateAnnotation(song, ids, a.recordHash, {"Warm, maybe softer.", true, {"keeper", "soft"}}, TaskActor::user(),
                                            ws::UtcTime{1700000101000}).ok());
            QVERIFY(recordPreference(song, ids, {a.recordHash, b.recordHash, PreferenceChoice::First, "warmer"}, TaskActor::user(),
                                     ws::UtcTime{1700000102000}).ok());
            QVERIFY(song.setViewPreference("song", "comparison.layout", "side-by-side").ok());

            qInfo("step: %s", "revise"); // ---- revise (offline): a softer child of the preferred candidate; the parent is unchanged ----
            RevisionRequestSpec spec;
            spec.parent = a.recordHash;
            spec.text = "softer in bar 1";
            spec.fromBar = 1;
            spec.toBar = 1;
            spec.tracks = {"Bass"};
            spec.typedEdit = NativeCorrection{NativeCorrectionKind::Velocity, -20};
            auto saved = saveRevisionRequest(song, ids, spec, TaskActor::user(), ws::UtcTime{1700000103000});
            QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
            auto applied = applyOfflineRevision(song, ids, saved->id, TaskActor::user(), ws::UtcTime{1700000104000});
            QVERIFY2(applied.ok() && !applied->child.empty(), applied.ok() ? applied->code.c_str() : applied.error().message.c_str());
            const std::string child = applied->child;
            QVERIFY(loadCandidate(song, a.recordHash).ok());  // the parent still verifies

            qInfo("step: %s", "rank"); // ---- rank by the person's own choices ----
            RankingCriteria crit;
            crit.preferenceWeight = 1.0;
            auto ranking = rankTaskVariants(song, task, crit).take();
            QCOMPARE(ranking.order.size(), std::size_t(3));
            QVERIFY(!ranking.inputsHash.empty());

            qInfo("step: %s", "decide"); // ---- decide ----
            QCOMPARE(song.snapshot("main")->token.str(), mainStart);  // nothing above touched the song
            auto kept = keepAsAlternative(song, {a.recordHash, a.record.candidateHash}, "Warm bass", "", "kept after comparison", ws::Actor::user());
            QVERIFY(kept.ok() && kept->mainUnchanged());
            auto childRec = loadCandidate(song, child).take();
            auto preview = previewSelection(song, "main", childRec.record.candidateRevision.str(), childRec.record.candidateHash,
                                            AcceptanceSelection{{}, 1, 1, false, false});
            QVERIFY2(preview.ok() && preview->safe(), preview.ok() ? preview->summary().c_str() : preview.error().message.c_str());
            QVERIFY(acceptSelection(person, preview.value(), preview->previewHash, "take the softer bar 1").ok());
            auto rejected = rejectCandidate(song, ids, {b.recordHash, b.record.candidateHash}, "busy", ws::Actor::user(), ws::UtcTime{1700000105000});
            QVERIFY2(rejected.ok(), rejected.ok() ? "" : (rejected.error().code + ": " + rejected.error().message).c_str());
            const auto alt = song.snapshot("Warm bass").take();
            CandidateExportRequest ex{"Warm bass", alt.revision.envelopeHash, exportDir, "warm bass", {ExportFormat::Midi, ExportFormat::Wav}, {}, {}};
            ex.audio.tailSeconds = 0.1;
            auto exported = exportCandidate(song, ex, ws::UtcTime{1700000106000});
            QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
            exportedRevision = exported->revision.str();
            exportedHash = exported->contentHash;

            qInfo("step: %s", "main changed exactly once"); // main changed exactly once, by the person (the partial acceptance).
            auto hist = song.history("main", 1000).take();
            QCOMPARE(hist.front().record.author, std::string("user"));
            QVERIFY(hist.front().record.parents.size() == 1);
            QCOMPARE(hist.at(1).token.str(), mainStart);
            mainAfterJourney = song.snapshot("main")->token.str();

            // The rejected candidate's base moved with the partial acceptance: marked, still listed, music kept.
            {
                auto rows = browseCandidates(song, sessions).take().rows;
                QCOMPARE(rows.size(), std::size_t(3));
                bool seen = false;
                for (const auto& r : rows)
                    if (r.candidate == b.recordHash) seen = r.baseMoved;
                QVERIFY(seen);
                QVERIFY(song.snapshotAt(b.record.candidateRevision.str()).ok());
            }
            for (const auto& s : listCandidates(song, task).take()) records.push_back(s.recordHash);
            QCOMPARE(records.size(), std::size_t(3));
            auto bf = captureJourney(song, task, sid, kViews);
            QVERIFY2(bf.ok(), bf.ok() ? "" : (bf.error().code + ": " + bf.error().message).c_str());
            before = bf.value();
            QCOMPARE(before.attempts, std::size_t(0));
            QCOMPARE(before.origins.size(), std::size_t(1));
            browserBefore = browserText(song, sessions);
            blobsBefore = rawBlobs(*store, records);
        }  // the song is closed

        qInfo("step: %s", "resume: reopen"); // ---- resume: reopen the file ----
        {
            auto store = openStore(path);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::open(*store, ids).take();
            SessionService sessions(*store, ids, mgtest::StepClock{});
            auto af = captureJourney(song, task, sid, kViews);
            QVERIFY2(af.ok(), af.ok() ? "" : (af.error().code + ": " + af.error().message).c_str());
            const auto after = af.value();
            const auto diffs = journeyDifferences(before, after);
            QVERIFY2(diffs.empty(), diffs.empty() ? "" : diffs.front().c_str());
            QCOMPARE(browserText(song, sessions), browserBefore);
            QCOMPARE(rawBlobs(*store, records), blobsBefore);  // exact candidate bytes
            QCOMPARE(song.snapshot("main")->token.str(), mainAfterJourney);
            for (const auto& r : records) QVERIFY(loadCandidate(song, r).ok());
            // The export still names the same version; verification passes.
            auto v = verifyExport((QString::fromStdString(exportDir) + "/warm bass.manifest.json").toStdString());
            QVERIFY(v.ok && v.revision == exportedRevision && v.contentHash == exportedHash);
            QCOMPARE(song.snapshot("Warm bass")->revision.id.str(), exportedRevision);
            QVERIFY(store->read().take()->attemptsForSession(sid).take().empty());  // nothing sent on reopen
        }
        qInfo("step: %s", "resume read-only"); // ---- resume read-only: same reads, writes refused ----
        {
            auto store = openStore(path, true);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::open(*store, ids).take();
            auto rof = captureJourney(song, task, sid, kViews);
            QVERIFY2(rof.ok(), rof.ok() ? "" : (rof.error().code + ": " + rof.error().message).c_str());
            const auto ro = rof.value();
            QVERIFY(journeyDifferences(before, ro).empty());
            QCOMPARE(rawBlobs(*store, records), blobsBefore);
            QCOMPARE(saveCandidateAnnotation(song, ids, records.front(), {"x", false, {}}, TaskActor::user(), ws::UtcTime{1}).error().code,
                     std::string("ws.service.read_only"));
            QCOMPARE(rejectCandidate(song, ids, {records.front(), loadCandidate(song, records.front()).take().record.candidateHash}, "", ws::Actor::user(),
                                     ws::UtcTime{1})
                         .error()
                         .code,
                     std::string("ws.service.read_only"));
        }
    }
};

MG_QTEST_MAIN(test_comparison_journey_sqlite, TestComparisonJourneySqlite)
#include "test_comparison_journey_sqlite.moc"
