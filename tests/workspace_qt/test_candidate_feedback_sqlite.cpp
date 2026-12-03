// MG-503 candidate annotations and MG-504 preference choices on a real SQLite song file: annotations saved through the workspace service survive
// closing and reopening the file (also read-only, where saving is refused) with identical versions, times and text,
// and saving changed no branch head.
#include "mg_test_main.h"
#include <QTemporaryDir>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/preference_feedback.h"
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
std::string heads(ws::WorkspaceService& song) {
    std::string s;
    for (const auto& b : song.branches().take()) s += b.name + "=" + song.snapshot(b.name).take().token.str() + ";";
    return s;
}
}  // namespace

class TestCandidateFeedbackSqlite : public QObject {
    Q_OBJECT
private slots:
    void annotationsSurviveRestart() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("workspace.sqlite"));
        std::string c1, c2, headsAfter;
        ws::TaskId task;
        {
            auto store = openStore(path);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::create(*store, "annotations", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            SessionService sessions(*store, ids, mgtest::StepClock{});
            const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            auto a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
            auto b = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
            c1 = a.recordHash;
            c2 = b.recordHash;
            task = a.record.task;
            const std::string headsBefore = heads(song);
            QVERIFY(saveCandidateAnnotation(song, ids, c1, {"Warm, keep.", true, {"keeper"}}, TaskActor::user(), ws::UtcTime{1700000200000}).ok());
            QVERIFY(saveCandidateAnnotation(song, ids, c1, {"Warm, keep.\nMaybe louder.", true, {"keeper", "louder"}}, TaskActor::user(),
                                            ws::UtcTime{1700000201000}).ok());
            QVERIFY(saveCandidateAnnotation(song, ids, c2, {"", false, {"darker"}}, TaskActor::user(), ws::UtcTime{1700000202000}).ok());
            headsAfter = heads(song);
            QCOMPARE(headsAfter, headsBefore);
        }
        {
            auto store = openStore(path);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::open(*store, ids).take();
            auto h = annotationHistory(song, c1).take();
            QCOMPARE(h.size(), std::size_t(2));
            QCOMPARE(h[1].content.note, std::string("Warm, keep.\nMaybe louder."));
            QCOMPARE(h[1].at.ms, std::int64_t(1700000201000));
            QVERIFY((h[1].content.tags == std::vector<std::string>{"keeper", "louder"}));
            QVERIFY((candidatesWithTag(song, task, "darker").take() == std::vector<std::string>{c2}));
            QVERIFY((favoriteCandidates(song, task).take() == std::vector<std::string>{c1}));
            QCOMPARE(heads(song), headsAfter);
        }
        {
            auto store = openStore(path, true);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::open(*store, ids).take();
            QCOMPARE(candidateAnnotation(song, c1).take()->version, 2);
            QCOMPARE(saveCandidateAnnotation(song, ids, c1, {"x", false, {}}, TaskActor::user(), ws::UtcTime{1}).error().code,
                     std::string("ws.service.read_only"));
        }
    }
    void preferencesSurviveRestart() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("workspace.sqlite"));
        std::string a, b;
        ws::TaskId task;
        {
            auto store = openStore(path);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::create(*store, "preferences", ids).take();
            auto person = ws::DocumentBridge::attach(song).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            SessionService sessions(*store, ids, mgtest::StepClock{});
            const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
            a = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take().recordHash;
            auto cb = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 45).take();
            b = cb.recordHash;
            task = cb.record.task;
            QVERIFY(recordPreference(song, ids, {a, b, PreferenceChoice::First, "old"}, TaskActor::user(), ws::UtcTime{1700000300000}).ok());
            QVERIFY(resetPreferences(song, ids, task, TaskActor::user(), ws::UtcTime{1700000301000}).ok());
            QVERIFY(recordPreference(song, ids, {b, a, PreferenceChoice::NoPreference, "same"}, TaskActor::user(), ws::UtcTime{1700000302000}).ok());
            QVERIFY(store->read().take()->attemptsForSession(sid).take().empty());
        }
        {
            auto store = openStore(path, true);
            ws::IdGenerator ids;
            auto song = ws::WorkspaceService::open(*store, ids).take();
            auto act = activePreferences(song, task).take();
            QCOMPARE(act.size(), std::size_t(1));
            QCOMPARE(act[0].reason, std::string("same"));
            QCOMPARE(act[0].at.ms, std::int64_t(1700000302000));
            QCOMPARE(preferenceResets(song, task).take().size(), std::size_t(1));
            QCOMPARE(listCandidates(song, task).take().size(), std::size_t(2));
            QCOMPARE(recordPreference(song, ids, {a, b, PreferenceChoice::First, ""}, TaskActor::user(), ws::UtcTime{1}).error().code,
                     std::string("ws.service.read_only"));
        }
    }
};

MG_QTEST_MAIN(test_candidate_feedback_sqlite, TestCandidateFeedbackSqlite)
#include "test_candidate_feedback_sqlite.moc"
