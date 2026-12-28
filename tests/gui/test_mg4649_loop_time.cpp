// MG-4649: a resumed AI run whose role loop used up its time stops at that role, says so, sends nothing on reopening, and a
// Resume goes on with a new time budget. The person's way through the studio window offscreen (tests/support/studio_accounts.h):
// an interrupted run, "Resume interrupted run", and a clock for the roles' budgets (ComposerSessionService::setRoleClock) that
// moves an hour with every request, so no real waiting. Invented keys and a MOCK adapter behind the window's real provider chain;
// nothing reaches a provider. The harness follows tests/gui/test_mg4765_resume_model.cpp.
#include "mg_test_main.h"
#include <QApplication>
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
    void run() {
        ComposerSessionService::StartParams p;
        p.useProvider = p.useTools = true;
        p.providerCalls = 32;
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
    QVERIFY2(said.startsWith(QStringLiteral("Stopped at ")) && said.contains(kTimeStop + kPaidResume), qPrintable(said));
    QCOMPARE(service(song.s)->coordinator()->status(), orch::SessionStatus::Cancelled);
    QCOMPARE(song.s.requests.count(), 3);  // the loop's one new request; the next turn was not sent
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

MG_QTEST_MAIN(test_mg4649_loop_time, TestMg4649LoopTime)
#include "test_mg4649_loop_time.moc"
