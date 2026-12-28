// MG-4649: a resumed AI run whose role loop used up its time stops at that role, says so, sends nothing on reopening, and a
// Resume goes on with a new time budget. The person's way through the studio window offscreen (tests/support/studio_accounts.h):
// an interrupted run, "Resume interrupted run", and a clock for the roles' budgets (ComposerSessionService::setRoleClock) that
// moves an hour with every request, so no real waiting. Invented keys and a MOCK adapter behind the window's real provider chain;
// nothing reaches a provider. The harness follows tests/gui/test_mg4765_resume_model.cpp.
#include "mg_test_main.h"
#include <QApplication>
#include <QDirIterator>
#include <QProcess>
#include <QSaveFile>
#include <QPushButton>
#include <QtTest>
#include <atomic>
#include <memory>

#include "../support/studio_accounts.h"
#include "document.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/workspace/service.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
const QString kPlan = QStringLiteral(
    "MGL 1\nCOMPOSITION \"Loop time\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nHARMONY { C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n");
const QString kTimeStop = QStringLiteral(": its time for this run ran out. Nothing more was sent and the run is kept.");
const QString kPaidResume = QStringLiteral(" Resume interrupted run sends paid requests again, with new time.");
const QString kFreeResume = QStringLiteral(" Choose Resume interrupted run to go on, with new time.");
constexpr std::int64_t kHour = 3600000;

ComposerSessionService* service(StudioWindow& s) { return s.w->composerSession()->service(); }
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
// The MOCK asks for a tool each time, so a role's loop has several turns.
void askForTools(StudioWindow& s) {
    s.requests.shape = [id = std::make_shared<std::atomic<int>>(0)](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        for (const auto& t : req.tools)
            if (t.name == "song_summary") {
                r.text.clear();
                r.toolCalls = {ai::ToolCall{"t" + std::to_string(++*id), "song_summary", Json::object()}};
                r.stopReason = ai::StopReason::ToolUse;
                r.stopReasonRaw = "tool_use";
                return;
            }
    };
}
void interruptAt(StudioWindow& s, int n) {
    auto* svc = service(s);
    s.requests.onSend = [&s, svc, last = s.requests.count() + n] {
        if (s.requests.count() == last) QMetaObject::invokeMethod(svc, [svc] { svc->cancel(); }, Qt::BlockingQueuedConnection);
    };
}
void stopped(StudioWindow& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!service(s)->isRunning(), 60000);
    settle();
}
void pressResume(StudioWindow& s) {
    auto* button = s.w->composerSession()->resumeButton();
    QVERIFY(button->isEnabled());
    button->click();
}

// The studio with a saved session whose one task records every role's requests (as in MG-4765's test).
struct Song {
    StudioWindow s;
    std::optional<ws::TaskId> task;
    bool paid = false;
    Start how;
    std::shared_ptr<std::atomic<std::int64_t>> now = std::make_shared<std::atomic<std::int64_t>>(1000);
    struct Model : MockRequests::Adapter {
        Model(MockRequests& r, const qt::AdapterSpec& spec, bool charges) : Adapter(r, spec), charges(charges) {}
        bool isMock() const override { return !charges; }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            auto r = Adapter::send(req);
            r.isMock = !charges;
            return r;
        }
        bool charges;
    };

    // `charges`: the MOCK counts as a real model at Claude's own address, so its requests cost money (none can leave).
    void open(bool charges) {
        how.way = Way::Claude;
        how.paidAddress = paid = charges;
        window();
        if (QTest::currentTestFailed()) return;
        ws::WorkspaceService* song = s.w->document()->workspaceService();
        const auto session = orch::answerSession(song->store(), "main", {"music_theorist"});
        QVERIFY2(session.ok(), session.ok() ? "" : session.error().message.c_str());
        task = orch::sessionRoleTask(session.value())(song->store(), "music_theorist");
        QVERIFY(task.has_value());
        oneTask();
        service(s)->setDurableLoopSession(session.value());
    }
    void oneTask() {
        service(s)->setDurableLoopTaskResolver([id = *task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return id; });
    }
    void window() {
        s.open(how);
        if (QTest::currentTestFailed()) return;
        s.w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Model>(s.requests, spec, paid);
        });
        askForTools(s);
        s.requests.answer = R"({"commentary":"Checked the song."})";
        service(s)->setRoleClock([now = now] { return now->load(); });
    }
    // A run interrupted during its second request.
    void run(int calls = 32) {
        ComposerSessionService::StartParams p;
        p.useProvider = p.useTools = true;
        p.providerCalls = calls;
        p.roles = orch::aiSongSessionRoles();
        interruptAt(s, 2);
        QVERIFY2(service(s)->startFromPlanText(kPlan, p), qPrintable(service(s)->statusText()));
        stopped(s);
        s.requests.onSend = nullptr;
        QCOMPARE(s.requests.count(), 2);
        QVERIFY2(service(s)->resumeInfo().available, qPrintable(service(s)->resumeInfo().reason));
    }
    // Resume while every request takes an hour of the roles' clock: the loop's first new request uses up its time.
    void resumeIntoTheTimeLimit() {
        s.requests.onSend = [now = now] { *now += kHour; };
        pressResume(s);
        if (QTest::currentTestFailed()) return;
        stopped(s);
        s.requests.onSend = nullptr;
    }
};
}  // namespace

class TestMg4649LoopTime : public QObject {
    Q_OBJECT
private slots:
    void resumedStopsByTime();
    void reopenSendsNothing();
    void resumeGivesNewTime();
    void freeModelWords();
    void timeStopNoCallsLeft();
    void firstRunOfflineNamed();
    void killAndRestart();
    void childStopsThenWaits();
};

// FR-003, FR-007: the resumed run stops at the role whose time ran out, names it, keeps the run, and says Resume sends paid requests.
void TestMg4649LoopTime::resumedStopsByTime() {
    Song song;
    song.open(true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    const QString said = service(song.s)->statusText();
    // The music theorist's loop reaches its own number of turns with the resumed request (its 2 earlier turns replayed), so that
    // part is made offline; the rhythm specialist's (Rhythmic analyst) first request then takes an hour, and its next turn is not sent.
    QVERIFY2(said.startsWith(QStringLiteral("Stopped at Rhythmic analyst")) && said.contains(kTimeStop + kPaidResume), qPrintable(said));
    QCOMPARE(service(song.s)->coordinator()->status(), orch::SessionStatus::Cancelled);
    QCOMPARE(song.s.requests.count(), 4);  // 2 before, the theorist's resumed request and the rhythm specialist's one request
}

// FR-006: closing and opening the song sends nothing; the run can still be resumed.
void TestMg4649LoopTime::reopenSendsNothing() {
    Song song;
    song.open(true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    const int before = song.s.requests.count();
    QVERIFY2(service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
    song.s.w.reset();
    song.window();
    if (QTest::currentTestFailed()) return;
    song.oneTask();
    QTest::qWait(500);
    settle();
    QVERIFY(!service(song.s)->isRunning());
    QCOMPARE(song.s.requests.count(), before);
    QVERIFY2(service(song.s)->resumeInfo().available, qPrintable(service(song.s)->resumeInfo().reason));
}

// FR-006: a Resume after the stop gives the loop a new time budget, so it sends again.
void TestMg4649LoopTime::resumeGivesNewTime() {
    Song song;
    song.open(true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    const int before = song.s.requests.count();
    QVERIFY2(service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
    pressResume(song.s);  // the clock now stands still: the new budget is not used up
    if (QTest::currentTestFailed()) return;
    stopped(song.s);
    QVERIFY2(song.s.requests.count() > before + 1, qPrintable(QString::number(song.s.requests.count())));
    QVERIFY2(!service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
}

// FR-007: for a model that does not charge, the words don't speak of paid requests.
void TestMg4649LoopTime::freeModelWords() {
    Song song;
    song.open(false);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    const QString said = service(song.s)->statusText();
    QVERIFY2(said.contains(kTimeStop + kFreeResume) && !said.contains(QStringLiteral("paid")), qPrintable(said));
}

// FR-007 (outside reading of 12-28, finding 10): when the run has no calls left as the time runs out, the words don't promise that
// Resume sends again. Probes of 12-28 (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4649/probe3-run.log, mg-4650/red3c-run.log):
// with 5 calls the rhythm specialist meets its time limit with calls left (3 requests), so the Resume sentence is true; with 3
// calls its one request is its last, and the role's own call check, which stands before the time check, stops it first, so the
// run says "this run has no calls left". The time stop with no calls left (8840978fad) is therefore not reached through the
// window; this case guards the reachable one: the stop never offers Resume with new time when no call is left.
void TestMg4649LoopTime::timeStopNoCallsLeft() {
    Song song;
    song.open(true);
    if (QTest::currentTestFailed()) return;
    song.run(3);
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    const QString said = service(song.s)->statusText();
    QVERIFY2(said.startsWith(QStringLiteral("Stopped at Rhythmic analyst: this run has no calls left. Nothing more was sent and the run is kept.")) &&
                 !said.contains(QStringLiteral("with new time")),
             qPrintable(said));
    QCOMPARE(song.s.requests.count(), 3);
}

// FR-003, FR-007 (converge T018): in a first run (not resumed) a role whose loop uses up its time is done offline and named among
// the roles a limit stopped, with the time sentence; the run goes on to its end and is not stopped there.
void TestMg4649LoopTime::firstRunOfflineNamed() {
    Song song;
    song.open(true);
    if (QTest::currentTestFailed()) return;
    ComposerSessionService::StartParams p;
    p.useProvider = p.useTools = true;
    p.providerCalls = 32;
    p.roles = orch::aiSongSessionRoles();
    song.s.requests.onSend = [now = song.now] { *now += kHour; };  // each role's first request uses up its loop's time
    auto mostTurns = std::make_shared<std::atomic<int>>(0);  // the longest request any loop sent: 1 = no loop sent a second turn
    song.s.requests.shape = [inner = song.s.requests.shape, mostTurns](const ai::StructuredRequest& req, ai::StructuredResponse& r) {
        for (int n = int(req.turns.size()), m = mostTurns->load(); n > m && !mostTurns->compare_exchange_weak(m, n);) {
        }
        if (inner) inner(req, r);
    };
    QVERIFY2(service(song.s)->startFromPlanText(kPlan, p), qPrintable(service(song.s)->statusText()));
    stopped(song.s);
    song.s.requests.onSend = nullptr;
    QVERIFY(service(song.s)->coordinator()->status() != orch::SessionStatus::Cancelled);
    QVERIFY2(!service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
    QStringList named;
    for (const auto& r : service(song.s)->coordinator()->roleOutcomes()) {  // the roles the window names as done offline
        if (r.limitText.empty()) continue;
        const QString why = QString::fromStdString(r.limitText);
        named << QString::fromStdString(r.role) + ": " + why;
        QVERIFY2(why.startsWith(QStringLiteral("the role's time for this run is used up (")) && why.endsWith(QStringLiteral("; nothing more was sent")),
                 qPrintable(why));
    }
    QVERIFY2(!named.isEmpty(), "no role is named among the roles a limit stopped");
    QCOMPARE(mostTurns->load(), 1);  // each loop's next turn was not sent
}

// Cycle-time rule 2(d), the part's user path with a kill: a separate studio process resumes a run whose loop then uses up its
// time, and is killed (TerminateProcess: no Save, no close, no destructor) right after the stop is stored. A new studio window
// opens the same song folder: opening sends nothing and starts nothing, the run can still be resumed, and Resume goes on with
// new time.
void TestMg4649LoopTime::killAndRestart() {
    QTemporaryDir t;
    QVERIFY(t.isValid());
    const QString ready = QDir(t.path()).filePath("child-stopped.txt");
    QProcess child;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_4649_KILL_DIR"), t.path());
    // The killed child can't remove its own folder, so it makes it inside this test's folder, which is removed at the end.
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(t.path()));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4649_loop_time"), QStringLiteral("childStopsThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 240000);
    QVERIFY2(QFile::exists(ready), "the child studio ended before its run stopped by time");
    child.kill();
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(child.exitStatus() == QProcess::CrashExit || child.exitCode() != 0, "the child studio was not killed");
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    QVERIFY(lines.size() >= 2);
    const QString childDir = lines[0].trimmed();
    const auto task = ws::TaskId::parse(lines[1].trimmed().toStdString());
    QVERIFY2(QFileInfo(childDir).isDir() && task.ok(), qPrintable(lines.join('|')));

    Song song;
    // Every file the killed studio left (the store with its journal files, the settings) as it left it.
    QDirIterator it(childDir, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString from = it.next();
        const QString to = song.s.d.filePath(QDir(childDir).relativeFilePath(from));
        QVERIFY(QDir().mkpath(QFileInfo(to).absolutePath()));
        QVERIFY2(QFile::copy(from, to), qPrintable(from));
    }
    song.how.way = Way::Claude;
    song.how.paidAddress = song.paid = true;
    song.task = task.value();
    song.window();
    if (QTest::currentTestFailed()) return;
    song.oneTask();
    QTest::qWait(1500);
    settle();
    QVERIFY(!service(song.s)->isRunning());
    QCOMPARE(song.s.requests.count(), 0);  // nothing is sent on reopening
    QVERIFY2(service(song.s)->resumeInfo().available, qPrintable(service(song.s)->resumeInfo().reason));
    pressResume(song.s);  // the clock stands still: the new budget is not used up
    if (QTest::currentTestFailed()) return;
    stopped(song.s);
    QVERIFY2(song.s.requests.count() > 1, qPrintable(QString::number(song.s.requests.count())));
    QVERIFY2(!service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
}

// The child of killAndRestart only (it skips unless MG_4649_KILL_DIR is set): its resumed run stops by time; it says where its
// folder is and which task the run has, then waits to be killed.
void TestMg4649LoopTime::childStopsThenWaits() {
    const QString dir = qEnvironmentVariable("MG_4649_KILL_DIR");
    if (dir.isEmpty()) QSKIP("the child of killAndRestart; started only by it");
    Song song;
    song.s.d.setAutoRemove(false);
    song.open(true);
    if (QTest::currentTestFailed()) return;
    song.run();
    if (QTest::currentTestFailed()) return;
    song.resumeIntoTheTimeLimit();
    if (QTest::currentTestFailed()) return;
    QVERIFY2(service(song.s)->statusText().contains(kTimeStop), qPrintable(service(song.s)->statusText()));
    QSaveFile f(QDir(dir).filePath("child-stopped.txt"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((song.s.d.path() + "\n" + QString::fromStdString(song.task->str()) + "\n").toUtf8());
    QVERIFY(f.commit());
    QTest::qWait(240000);  // killed here
    QFAIL("the child studio was not killed");
}

MG_QTEST_MAIN(test_mg4649_loop_time, TestMg4649LoopTime)
#include "test_mg4649_loop_time.moc"
