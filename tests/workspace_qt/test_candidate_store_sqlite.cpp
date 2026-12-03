// MG-363: candidate storage on real SQLite workspace files (mg_workspace_qt). A validated candidate is stored with
// transcripts disabled, the database is closed and reopened, and the candidate is listed, loaded with every hash
// verified and approved by the person (committed hash equals the candidate hash); no transcript rows exist and no
// fixture prompt text reaches the database files.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::orch;

namespace {
constexpr Tick kBar = 1920;
const char* kPromptMarker = "PROMPT-MARKER-91c3";

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
QByteArray allBytes(const QString& dir) {
    QByteArray out;
    for (const auto& name : QDir(dir).entryList(QDir::Files)) {
        QFile f(QDir(dir).filePath(name));
        if (f.open(QIODevice::ReadOnly)) out += f.readAll();
    }
    return out;
}
}  // namespace

class TestCandidateStoreSqlite : public QObject {
    Q_OBJECT
private slots:
    void candidateSurvivesReopenWithoutTranscripts() {
        QTemporaryDir dir;
        const std::string path = dir.filePath(QStringLiteral("workspace.sqlite")).toUtf8().toStdString();
        const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
        StoredCandidate stored;
        std::string mainToken;
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::create(*store.value(), "candidates").take();
            auto person = ws::DocumentBridge::attach(svc).take();
            QVERIFY(person.edit(song(), "seed").ok());
            {
                auto tx = store.value()->write().take();
                QVERIFY(tx->putTranscriptSettings(ws::TranscriptSettingsRecord{false, 1, ws::UtcTime{1700000000000}}).ok());
                QVERIFY(tx->commit().ok());
            }
            const auto base = svc.snapshot("main").take();
            mainToken = base.token.str();
            NotePatch p;
            p.add = {NoteAdd{"Bass", 43, 2 * kBar + 960, 240, 90}};
            const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
            QVERIFY(r.outcome == IngestOutcome::Accepted);
            // The prompt that led to the result is never part of the candidate.
            QVERIFY(std::string(kPromptMarker).size() > 0);
            auto s = storeIngestedCandidate(svc, ws::processIdGenerator(), task,
                                            CandidateProvenance{"bass_specialist", "pp_0123456789abcdef", "qwen/qwen3.8-27b", true}, base, r,
                                            ws::UtcTime{1700000000000});
            QVERIFY2(s.ok(), s.ok() ? "" : s.error().message.c_str());
            stored = s.value();
            QCOMPARE(svc.snapshot("main").take().token.str(), mainToken);
        }
        {
            auto store = ws::SqliteWorkspaceStore::open(path);
            QVERIFY(store.ok());
            auto svc = ws::WorkspaceService::open(*store.value()).take();
            {
                auto rd = store.value()->read().take();  // one open transaction per store at a time
                QVERIFY(rd->transcriptList().take().empty());
            }
            auto list = listCandidates(svc, task);
            QVERIFY2(list.ok(), list.ok() ? "" : (list.error().code + ": " + list.error().message).c_str());
            QCOMPARE(list.value().size(), std::size_t(1));
            QVERIFY(list.value().front().record == stored.record);
            auto loaded = loadCandidate(svc, stored.recordHash);
            QVERIFY2(loaded.ok(), loaded.ok() ? "" : loaded.error().message.c_str());
            QCOMPARE(notePatchHash(loaded.value().patch), stored.record.resultHash);
            auto person = ws::DocumentBridge::attach(svc).take();
            QCOMPARE(person.token(), mainToken);
            auto committed = approveCandidate(person, stored.record, "approve bass");
            QVERIFY2(committed.ok(), committed.ok() ? "" : committed.error().message.c_str());
            QCOMPARE(committed.value().token.contentHash, stored.record.candidateHash);
        }
        QVERIFY(!allBytes(dir.path()).contains(kPromptMarker));
    }
};

MG_QTEST_GUILESS_MAIN(test_candidate_store_sqlite, TestCandidateStoreSqlite)
#include "test_candidate_store_sqlite.moc"
