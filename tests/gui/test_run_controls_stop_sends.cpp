// MG-4749: Cancel run, Pause and Save & close in Run controls stop the AI run that is sending. The person's way: the studio
// window offscreen, a run in progress, the button in the Run controls tab. The provider is a scripted MOCK that counts the
// requests and can hold one of them (no network, no key, no real model).
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScopeGuard>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSemaphore>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <future>
#include <map>
#include <memory>
#include <set>
#include <thread>

#include "../core_standalone/session_mode_fixture.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "counting_key_store.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "session_controls_bar.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Stop fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// MOCK: holds request number `holdAt` until release(), or until cancel() when `stoppable`. A tool turn is answered with a call
// of the first tool it knows, then with the role's answer.
class CountingMock final : public ai::ModelProvider {
public:
    explicit CountingMock(int holdAt = 0, bool stoppable = false, std::string text = R"({"commentary":"Checked the song."})")
        : holdAt_(holdAt), stoppable_(stoppable), text_(std::move(text)) {}
    std::atomic<int> requests{0}, toolTurns{0}, cancels{0};
    std::atomic<bool> held{false}, released{false};
    bool paid = false;  // counts as a real model for the studio
    std::string name() const override { return "mock-counting"; }
    bool isMock() const override { return !paid; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(paid); }
    void cancel() override { ++cancels; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const int n = ++requests;
        if (!req.tools.empty()) ++toolTurns;
        if (n == holdAt_) {
            held = true;
            for (int i = 0; i < 12000 && !released && !(stoppable_ && cancels > 0); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            if (stoppable_ && cancels > 0) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "mock.cancelled", "cancelled (mock)"));
        }
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = !paid;
        r.providerName = name();
        r.usage = {10, 5, 0, 0, true};
        bool asked = false;
        for (const auto& t : req.turns) asked = asked || t.role == "assistant";
        for (const auto& t : req.tools)
            if (!asked && t.name == "song_summary") {
                r.toolCalls = {ai::ToolCall{"t" + std::to_string(n), t.name, Json::object()}};
                r.stopReason = ai::StopReason::ToolUse;
                return r;
            }
        r.text = text_;
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }

private:
    int holdAt_;
    bool stoppable_;
    std::string text_;
};

// Answers each question of the studio with the button that starts with `press`, and keeps what was asked.
struct Presser {
    QStringList asked;
    QMessageBox* last = nullptr;
    QTimer timer;
    explicit Presser(const QString& press) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this, press] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last) return;
            last = box;
            asked << box->text();
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')).startsWith(press)) return b->click();
            QTest::keyClick(box, Qt::Key_Escape);
        });
        timer.start();
    }
};

// Another program's connection to the song file.
class OtherProgram {
public:
    explicit OtherProgram(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4749_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~OtherProgram() {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4749_other"));
    }
    bool run(const QString& sql) { return open_ && QSqlQuery(db_).exec(sql); }

private:
    QSqlDatabase db_;
    bool open_ = false;
};

// The studio window over one song folder.
struct Studio {
    QDir d;
    QString song;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<CountingMock> mock;
    bool paid = false;      // the stand-in costs money, and each role uses its own task as in the studio
    bool allRoles = false;  // the default session, whose plan the person decides
    const char* plan = kPlan;
    std::vector<std::string> onlyRoles;  // these roles in this order instead of a song's
    bool lessWork = false;  // the person switched harmony and bass off in the plan

    explicit Studio(const QTemporaryDir& dir) : Studio(dir.path()) {}
    // Without a song folder: a classic project window.
    explicit Studio(const QString& folder, bool songFolder = true) : d(folder), song(songFolder ? d.filePath("song.mgworkspace") : QString()) { open(); }
    ~Studio() { close(); }
    void open() {
        MainWindow::Options o;
        o.credentialStore = std::make_shared<mgtest::CountingStore>();  // MG-4741: never the person's keys
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = song;
        w = std::make_unique<MainWindow>(o);
        w->show();
        run()->setReplacePrompter([](int) { return true; });
    }
    void close() {
        if (mock) mock->released = true;  // never leave a run waiting on the mock
        w.reset();
    }
    ComposerSessionService* run() const { return w->composerSession()->service(); }
    ws::WorkspaceService& store() const { return *w->document()->workspaceService(); }

    // A saved session with an approved plan, as the AI song flow leaves it before the generation.
    std::optional<ws::SessionId> newSession() {
        if (w->document()->comp().tracks.empty() && !w->document()->setComposition(mgtest::modeSong(), "seed")) return std::nullopt;
        orch::SessionService sessions(store().store());
        auto graph = mgtest::modePlan();
        if (lessWork) {
            auto draft = orch::defaultPlanDraft();
            std::erase(draft.sectionKinds, orch::TaskKind::Rhythm);
            std::erase(draft.sectionKinds, orch::TaskKind::Bass);
            auto less = orch::planGraphFor(draft);
            if (!less.ok()) return std::nullopt;
            graph = std::move(less).take();
        }
        auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main", graph);
        if (!sid.ok()) return std::nullopt;
        orch::GuidedMode guided(store(), sessions);
        if (!guided.decidePlan(sid.value(), orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok()) return std::nullopt;
        return sid.value();
    }
    // The generation of the AI song flow; waits until the mock holds a request.
    bool start(std::shared_ptr<CountingMock> m, std::optional<ws::SessionId> sid, bool tools = false, std::shared_ptr<ai::ModelProvider> through = nullptr) {
        mock = std::move(m);
        mock->paid = mock->paid || paid;
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = tools;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        if (!onlyRoles.empty()) p.roles = onlyRoles;
        if (allRoles) {  // the lead composer makes a plan first
            p.roles = orch::defaultSessionRoles();
            p.roles.insert(p.roles.begin(), orch::kLeadComposerRole);
            p.leadBrief.emplace().durationSeconds = 30;
        }
        if (sid && tools && !paid) useOneTask(*sid);
        run()->setDurableLoopSession(sid);
        return run()->startFromPlanText(QString::fromUtf8(plan), p, through ? through : mock);
    }
    bool holding() const { return QTest::qWaitFor([&] { return mock->held.load(); }, 60000); }
    // Every role's tool loop is recorded on the same task of the session.
    void useOneTask(const ws::SessionId& sid) {
        orch::SessionService sessions(store().store());
        const ws::TaskId task = mgtest::taskId(sessions, sid, "form@song");
        run()->setDurableLoopTaskResolver([task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; });
    }
    void useMixedRoles() {
        std::set<std::string> single;
        const auto roles = orch::aiSongSessionRoles();
        for (std::size_t i = 0; i < roles.size(); i += 2) single.insert(roles[i]);
        run()->setRoleToolsDisabled([single] { return single; });
    }
    // The answered requests that the tasks of the session hold.
    int recorded(const ws::SessionId& sid) const {
        std::vector<std::pair<ws::TaskId, std::string>> loops;
        {  // the song file takes one reader at a time, and loopStatus opens its own
            auto r = std::move(store().store().read()).take();
            for (const auto& t : r->tasks(sid).value())
                for (const auto& e : r->eventsFor(t.id.str()).value())
                    if (e.kind == "toolloop.started") loops.emplace_back(t.id, Json::parse(e.payload).value()["loop"].asString());
        }
        int n = 0;
        for (const auto& [task, loop] : loops) n += ws::loopStatus(store().store(), task, loop).value().turnsAnswered;
        return n;
    }
    ws::SessionStatus stored(const ws::SessionId& sid) const {
        return std::move(store().store().read()).take()->session(sid).value()->status;
    }
    SessionControlsBar* controls() {
        auto* dock = w->findChild<QDockWidget*>(QStringLiteral("dockComposer"));
        auto* tabs = dock ? dock->findChild<QTabWidget*>(QStringLiteral("composerTabs")) : nullptr;
        if (!tabs) return nullptr;
        dock->show();
        dock->raise();
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("run_controls")) tabs->setCurrentIndex(i);
        (void)QTest::qWaitFor([&] { return w->findChild<SessionControlsBar*>() != nullptr; }, 5000);
        return w->findChild<SessionControlsBar*>();
    }
};

QPushButton* button(SessionControlsBar* bar, const char* name) { return bar->findChild<QPushButton*>(QString::fromLatin1(name)); }

// Presses Cancel run and answers Yes; returns the question.
QString pressCancel(SessionControlsBar* bar) {
    Presser yes(QStringLiteral("Yes"));
    button(bar, "sessionCancel")->click();
    return yes.asked.join(QLatin1Char('|'));
}

#define SAYS(bar, words) QVERIFY2((bar)->statusText().contains(QStringLiteral(words)), qPrintable((bar)->statusText()))
#define SAYS_NOT(bar, words) QVERIFY2(!(bar)->statusText().contains(QStringLiteral(words)), qPrintable((bar)->statusText()))
// The run has ended and the window has been told of it.
#define ENDS(s)                                                     \
    do {                                                            \
        QTRY_VERIFY_WITH_TIMEOUT(!(s).run()->isRunning(), 60000);   \
        QCoreApplication::processEvents();                          \
    } while (0)

// Every second role uses no tools, so the run sends single requests and tool turns.
bool startMixedRun(Studio& s, std::shared_ptr<CountingMock> m, const ws::SessionId& sid) {
    s.useMixedRoles();
    return s.start(std::move(m), sid, true);
}

// Holds the fourth request, pauses, lets its answer arrive, and writes the session's id to `ready`.
void pauseAfterTheFourthAnswer(Studio& s, const QString& ready) {
    const auto sid = s.newSession();
    QVERIFY(sid && startMixedRun(s, std::make_shared<CountingMock>(4), *sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QCOMPARE(s.mock->requests.load(), 4);
    QSaveFile f(ready);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray::fromStdString(sid->str()));
    QVERIFY(f.commit());
}

// The model's roles change something in this song.
const char* kLockPlan =
    "MGL 1\nCOMPOSITION \"Lock fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";

// The song of kLockPlan with a run on it that waits in request number `holdAt` (0: in none).
bool startLockRun(Studio& s, int holdAt) {
    s.plan = kLockPlan;
    auto plan = mgl::parseText(kLockPlan);
    if (!plan.ok()) return false;
    auto song = mgl::compile(*plan.document);
    if (!song.ok() || !s.w->document()->setComposition(*song.composition, "seed")) return false;
    return s.start(std::make_shared<CountingMock>(holdAt), s.newSession()) && (holdAt == 0 || s.holding());
}

// The changes that the session's record in the song file holds, each with the tracks that its stored version changes.
std::vector<std::pair<std::string, std::set<std::string>>> storedChanges(Studio& s) {
    std::vector<std::pair<std::string, std::set<std::string>>> out;
    const auto text = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
    const auto rec = ws::parseSessionRecord(text ? text->toStdString() : std::string());
    if (!rec.ok()) return out;
    for (const auto& p : rec.value().proposals) {
        if (p.status != "staged" || !p.candidateRevision) continue;
        const auto made = s.store().snapshotAt(p.candidateRevision->str());
        if (!made.ok()) continue;
        const auto notes = [](const Composition& c) {
            std::map<std::string, std::string> all;
            const Json song = toJson(orch::withLocksOf(Composition{}, c));
            for (const auto& t : song["tracks"].asArray()) all[t["name"].asString()] = t.dump();
            return all;
        };
        const auto before = notes(s.w->document()->comp()), after = notes(made.value().envelope.score);
        out.emplace_back(p.id, std::set<std::string>{});
        for (const auto& [name, music] : before)
            if (const auto it = after.find(name); it == after.end() || it->second != music) out.back().second.insert(name);
    }
    return out;
}

Status lockTrack(Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) t.locked = true;
    return okStatus();
}
bool isLocked(const Composition& c, const std::string& name) {
    return std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name && t.locked; });
}

// Runs until the plan waits for the person; its row, or -1.
int stagedPlan(Studio& s) {
    const auto sid = s.newSession();
    s.allRoles = true;
    if (!sid || !s.start(std::make_shared<CountingMock>(), sid) || !QTest::qWaitFor([&] { return !s.run()->isRunning(); }, 60000)) return -1;
    if (s.run()->coordinator()->status() != orch::SessionStatus::AwaitingApproval) return -1;
    const auto& all = s.run()->coordinator()->proposals();
    int row = -1;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i].status == orch::ProposalStatus::Staged) row = static_cast<int>(i);
    return row;
}

}  // namespace

class TestRunControlsStopSends : public QObject {
    Q_OBJECT
private slots:
    void cancelInTheFirstRequest_data();
    void cancelInTheFirstRequest();
    void cancelBetweenTwoRoles();
    void cancelInAToolLoop();
    void storedStatusAlone();
    void unreadableSession();
    void pauseAndResume();
    void pauseWhileAnotherRequestRuns();
    void resumeAfterAnEdit_data();
    void resumeAfterAnEdit();
    void saveAndClose();
    void typedDuringARun_data();
    void typedDuringARun();
    void saveAndCloseDuringAPaidRequest();
    void noAnswerIsPaidTwice_data();
    void noAnswerIsPaidTwice();
    void childPausesThenWaits();
    void openedAgain();
    void pausedRunAfterARestart();
    void tabBuiltBefore_data();
    void tabBuiltBefore();
    void runWithoutASession();
    void cancelNotStored();
    void otherSong_data();
    void otherSong();
    void lateAnswerIsKept_data();
    void lateAnswerIsKept();
    void rejectThePlanInAnotherSong();
    void anotherBranch();
    void windowBusy();
    void changeUnderWay();
    void songAskedAlone_data();
    void songAskedAlone();
    void resumeOnAnotherBranch();
    void noPlanRepairAfterCancel();
    void everyPaidAnswerHasAPlace_data();
    void everyPaidAnswerHasAPlace();
    void switchedOffWorkHasAPlace();
    void planStaysApproved_data();
    void planStaysApproved();
    void olderRunAsksBeforeItPaysAgain();
    void lastCheckNextToTheConnection();
    void noPlaceNoPaidRequest_data();
    void noPlaceNoPaidRequest();
    void lockAfterTheRunStarted();
    void composeEndsDuringARun();
    void unreadableLocksStopTheNextRequest();
    void lastCheckAfterTheTurn();
    void planWaitsOnAnotherBranch();
    void rejectThePlanAfterALock_data();
    void rejectThePlanAfterALock();
    void lockDuringARun_data();
    void lockDuringARun();
    void lockThatCannotBeStored_data();
    void lockThatCannotBeStored();
    void endedByForceAfterALock();
    void childLocksThenWaits();
    void answerNotRecorded_data();
    void answerNotRecorded();
    void versionFromBeforeTheRestart_data();
    void versionFromBeforeTheRestart();
    void songOpenedOverAnOlderVersion();
    void resumedRunKeepsEarlierChanges_data();
    void resumedRunKeepsEarlierChanges();
    void resumeWithoutItsModelChangesNothing();
    void leadComposerRunIsNotOffered();
    void aKeptChangeIsKnownAfterAStop_data();
    void aKeptChangeIsKnownAfterAStop();
    void changesOnlyInMemoryAreSavedFirst();
    void unstoredRejectionRefusesNoResume_data();
    void unstoredRejectionRefusesNoResume();
    void offlineWorkDoesNotReplaceAnEarlierChange_data();
    void offlineWorkDoesNotReplaceAnEarlierChange();
    void earlierChangesStayWhenStoringFails_data();
    void earlierChangesStayWhenStoringFails();
    void approvedChangeStaysUntilGivenAgain_data();
    void approvedChangeStaysUntilGivenAgain();
};

void TestRunControlsStopSends::cancelInTheFirstRequest_data() {
    QTest::addColumn<bool>("stoppable");
    QTest::newRow("the answer still arrives") << false;
    QTest::newRow("the request is stopped") << true;
}

void TestRunControlsStopSends::cancelInTheFirstRequest() {
    QFETCH(bool, stoppable);
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    QVERIFY2(s.start(std::make_shared<CountingMock>(1, stoppable), sid), qPrintable(s.run()->statusText()));
    QVERIFY(s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    SAYS(bar, "This run is working now: run ");
    const QString question = pressCancel(bar);
    QVERIFY2(question.contains(s.run()->runId()) && question.contains(QString::fromStdString(sid->str())), qPrintable(question));
    if (!stoppable) {  // the request is still under way, so the run is not called cancelled yet
        SAYS(bar, "Cancelling: waiting for the provider to stop");
        SAYS_NOT(bar, "Run cancelled.");
    }
    QVERIFY(!button(bar, "sessionCancel")->isEnabled());
    s.mock->released = true;
    ENDS(s);
    QTRY_VERIFY(bar->statusText().contains(QStringLiteral("Run cancelled.")));
    QCOMPARE(s.mock->requests.load(), 1);  // no further request
    QCOMPARE(s.mock->cancels.load(), 1);   // stopped once
    QCOMPARE(s.run()->coordinator()->status(), orch::SessionStatus::Cancelled);
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Cancelled);
    if (stoppable) SAYS(bar, "it may be charged");
}

// Paused after the first answer, the run waits between two roles.
void TestRunControlsStopSends::cancelBetweenTwoRoles() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QVERIFY(s.run()->isRunning());
    (void)pressCancel(bar);
    QTRY_VERIFY(bar->statusText().contains(QStringLiteral("Run cancelled.")));
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 0);
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Cancelled);
}

// The cancelled run is not offered again: not now, and not after the song is opened again.
void TestRunControlsStopSends::cancelInAToolLoop() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    QVERIFY2(s.start(std::make_shared<CountingMock>(1), sid, true), qPrintable(s.run()->statusText()));
    QVERIFY(s.holding());
    QCOMPARE(s.mock->toolTurns.load(), 1);  // the answer is a tool call: without the stop the loop sends its result
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    (void)pressCancel(bar);
    s.mock->released = true;
    ENDS(s);
    QTRY_VERIFY(bar->statusText().contains(QStringLiteral("Run cancelled.")));
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.run()->resumeInfo().reason, QStringLiteral("the run was cancelled"));
    QVERIFY(!s.w->composerSession()->resumeButton()->isEnabled());
    SAYS_NOT(bar, "Resume interrupted run");

    s.close();
    s.open();
    s.useOneTask(*sid);
    const auto info = s.run()->resumeInfo();
    QVERIFY2(!info.available && info.reason == QStringLiteral("the run was cancelled"), qPrintable(info.reason));
    QVERIFY(!s.w->composerSession()->resumeButton()->isEnabled());
    auto second = std::make_shared<CountingMock>();
    QVERIFY(!s.run()->resumeRun(second));
    QCOMPARE(second->requests.load(), 0);
}

// The second barrier alone: the session is cancelled in the song file, and no button of this window was pressed.
void TestRunControlsStopSends::storedStatusAlone() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    orch::SessionService sessions(s.store().store());
    ws::RequestJournal journal(s.store().store());
    orch::SessionControls controls(s.store(), sessions, journal);
    QVERIFY(controls.cancel(*sid, orch::TaskActor::user()).ok());
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 0);
    QTRY_VERIFY2(s.run()->statusText().contains(QStringLiteral("The saved session of this run was cancelled or closed, so nothing more was sent.")),
                 qPrintable(s.run()->statusText()));
}

void TestRunControlsStopSends::unreadableSession() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("PRAGMA foreign_keys=OFF")));
        QVERIFY(other.run(QStringLiteral("DELETE FROM sessions WHERE id='%1'").arg(QString::fromStdString(sid->str()))));
    }
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QTRY_VERIFY2(s.run()->statusText().contains(QStringLiteral("could not be read (orch.session.not_found), so nothing more was sent.")),
                 qPrintable(s.run()->statusText()));
}

void TestRunControlsStopSends::pauseAndResume() {
    int whole = 0;  // the requests of a run that nobody pauses
    {
        QTemporaryDir d;
        Studio s(d);
        const auto sid = s.newSession();
        QVERIFY(sid && s.start(std::make_shared<CountingMock>(), sid));
        ENDS(s);
        whole = s.mock->requests.load();
        QVERIFY(whole > 1);
    }
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar && button(bar, "sessionPause")->isEnabled() && !button(bar, "sessionResume")->isEnabled());
    QStringList tooEarly;
    const auto watch = connect(s.run(), &ComposerSessionService::updated, this, [&] {
        if (s.run()->statusText().contains("Paus") && s.stored(*sid) != ws::SessionStatus::Paused) tooEarly << s.run()->statusText();
    });
    button(bar, "sessionPause")->click();
    disconnect(watch);
    QVERIFY2(tooEarly.isEmpty(), qPrintable(tooEarly.join('|')));  // the song holds the pause before anybody reads of it
    SAYS(bar, "Pausing: the request already sent finishes and its answer is kept; no new request starts.");
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QTest::qWait(1500);  // longer than the run waits between two looks at the song file
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 0);  // the paid request was left to finish
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Paused);
    QVERIFY(button(bar, "sessionResume")->isEnabled());
    button(bar, "sessionResume")->click();
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Active);
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), whole);  // went on once, nothing twice
    QVERIFY(s.run()->coordinator()->status() != orch::SessionStatus::Cancelled);
}

// Another AI action has the one connection of the studio. The run waits for its turn, is paused, and the turn comes.
void TestRunControlsStopSends::pauseWhileAnotherRequestRuns() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    auto chain = std::make_shared<CountingMock>(1);
    auto* connection = s.w->studioShell()->aiConnection();
    QVERIFY(connection);
    std::thread other([one = connection->oneAtATime(chain)] {
        ai::StructuredRequest r;
        r.turns = {{"user", "another action", {}, {}}};
        (void)one->send(r);
    });
    const auto end = qScopeGuard([&] {
        chain->released = true;
        other.join();
    });
    QTRY_VERIFY_WITH_TIMEOUT(chain->held.load(), 20000);
    QVERIFY(s.start(chain, sid, false, connection->oneAtATime(chain)));
    QTest::qWait(500);  // the run waits for its turn
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    SAYS(bar, "Paused: nothing more is sent");  // no request of this run is under way
    chain->released = true;
    QTest::qWait(1500);
    QCOMPARE(chain->requests.load(), 1);  // only the other action's
    QVERIFY(s.run()->isRunning());
    button(bar, "sessionResume")->click();
    QTRY_VERIFY_WITH_TIMEOUT(chain->requests.load() > 1, 30000);
    ENDS(s);
}

void TestRunControlsStopSends::resumeAfterAnEdit_data() {
    QTest::addColumn<bool>("lockOnly");
    QTest::newRow("the music changed") << false;
    QTest::newRow("only a lock changed") << true;
}

void TestRunControlsStopSends::resumeAfterAnEdit() {
    QFETCH(bool, lockOnly);
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QVERIFY(s.w->document()->setAutosaveOptions({2000, 10000}).ok());
    QVERIFY(s.w->document()->apply("edit", [&](Composition& c) {
        if (lockOnly) c.tracks[0].locked = true;
        else c.tracks[0].notes[0].pitch += 1;
        return okStatus();
    }));
    button(bar, "sessionResume")->click();
    if (lockOnly) {
        ENDS(s);
        QVERIFY(s.mock->requests.load() > 1);
        return;
    }
    SAYS(bar, "Still paused: the song changed since this run started");
    QVERIFY2(s.w->document()->hasPendingEdits(), "the question about the song stored an edit that waits");
    QTest::qWait(1500);
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(s.run()->isPaused() && s.stored(*sid) == ws::SessionStatus::Paused);
    s.w->document()->undo();  // the same music again
    button(bar, "sessionResume")->click();
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 1);
}

void TestRunControlsStopSends::saveAndClose() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1, true), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionSaveClose")->click();
    SAYS(bar, "Saved. The studio closes now.");
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
    QVERIFY(!s.run()->isRunning());  // the window waited for the end of the run
    s.w.reset();
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 1);
    s.open();
    bar = s.controls();
    QVERIFY(bar && bar->lastState());
    QVERIFY(bar->lastState()->status == ws::SessionStatus::Paused);
    QVERIFY(button(bar, "sessionResume")->isEnabled());
    QTest::qWait(300);
    QVERIFY(!s.run()->isRunning());  // nothing goes on by itself
}

// MG-4387 FR-005: also while the composer works, the plan text typed right before the press is stored by the press. The window
// then goes away without its close.
void TestRunControlsStopSends::typedDuringARun_data() {
    QTest::addColumn<QByteArray>("press");
    QTest::newRow("pause") << QByteArray("sessionPause");
    QTest::newRow("save and close") << QByteArray("sessionSaveClose");
}

void TestRunControlsStopSends::typedDuringARun() {
    QFETCH(QByteArray, press);
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    auto model = std::make_shared<CountingMock>(1);
    model->paid = true;
    QVERIFY(sid && s.start(model, sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    const QString typed = QStringLiteral("MGL 1 typed while it worked");
    s.w->mglEditor()->setPlanText(typed);
    const auto kept = [&] {
        const auto drafts = ws::latestDrafts(s.store(), "main");
        return drafts.ok() ? QString::fromStdString(drafts->get("mgl.source").value_or(std::string())) : QStringLiteral("unreadable");
    };
    QVERIFY(kept() != typed);
    {
        Presser keep(QStringLiteral("Keep the window open"));
        button(bar, press.constData())->click();
        QCOMPARE(kept(), typed);
        if (press == "sessionSaveClose") QTRY_COMPARE_WITH_TIMEOUT(keep.asked.size(), 1, 20000);
    }
    SAYS_NOT(bar, "not kept yet");
    QCOMPARE(model->requests.load(), 1);  // storing it asked nobody
}

// A model that costs money: the studio asks before it stops the request. The person keeps the window open.
void TestRunControlsStopSends::saveAndCloseDuringAPaidRequest() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    auto model = std::make_shared<CountingMock>(1);
    model->paid = true;
    QVERIFY(sid && s.start(model, sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    {
        Presser keep(QStringLiteral("Keep the window open"));
        button(bar, "sessionSaveClose")->click();
        QTRY_COMPARE_WITH_TIMEOUT(keep.asked.size(), 1, 20000);
    }
    QVERIFY(s.w->isVisible());
    SAYS(bar, "Saved, but the studio stayed open. The run is paused; Resume goes on.");
    model->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QTest::qWait(1500);
    QCOMPARE(model->requests.load(), 1);
    QCOMPARE(model->cancels.load(), 0);
    {
        Presser none(QStringLiteral("Keep the window open"));
        button(bar, "sessionSaveClose")->click();  // nothing is under way: no question
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
        QCOMPARE(none.asked.size(), 0);
    }
    QCOMPARE(model->requests.load(), 1);
}

void TestRunControlsStopSends::noAnswerIsPaidTwice_data() {
    QTest::addColumn<bool>("killed");
    QTest::addColumn<bool>("paid");
    for (const bool paid : {false, true})
        for (const bool killed : {false, true})
            QTest::addRow("%s, %s", killed ? "ended by force" : "closed", paid ? "a paid model" : "a free model") << killed << paid;
}

// Paused after the third answer, then closed or killed. The resumed run asks only for what was not answered.
void TestRunControlsStopSends::noAnswerIsPaidTwice() {
    QFETCH(bool, killed);
    QFETCH(bool, paid);
    int whole = 0;
    {
        QTemporaryDir d;
        Studio s(d);
        s.paid = paid;
        const auto sid = s.newSession();
        QVERIFY(sid && startMixedRun(s, std::make_shared<CountingMock>(), *sid));
        ENDS(s);
        whole = s.mock->requests.load();
        QVERIFY(whole > 4 && s.mock->toolTurns.load() > 0 && s.mock->toolTurns.load() < whole);
    }
    QTemporaryDir d;
    const QString ready = d.filePath("paused.txt");
    if (killed) {
        QProcess child;
        auto env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("MG_4749_CHILD_DIR"), d.path());
        if (paid) env.insert(QStringLiteral("MG_4749_CHILD_PAID"), QStringLiteral("1"));
        child.setProcessEnvironment(env);
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_run_controls_stop_sends"), QStringLiteral("childPausesThenWaits")});
        QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 120000);
        QVERIFY(QFile::exists(ready));
        child.kill();  // no save, no close, no destructor
        QVERIFY(child.waitForFinished(30000));
    } else {
        Studio s(d);
        s.paid = paid;
        pauseAfterTheFourthAnswer(s, ready);
        if (QTest::currentTestFailed()) return;
        button(s.controls(), "sessionSaveClose")->click();
        QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
        QCOMPARE(s.mock->requests.load(), 4);
    }
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const auto sid = ws::SessionId::parse(f.readAll().toStdString());
    QVERIFY(sid.ok());
    Studio s(d);
    if (!paid) s.useOneTask(sid.value());
    s.useMixedRoles();
    QCOMPARE(s.recorded(sid.value()), 4);
    QTest::qWait(300);
    QVERIFY(!s.run()->isRunning());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    bar->setResumeChooser([](ResumeChoiceDialog&) { return true; });
    button(bar, "sessionResume")->click();
    SAYS(bar, "No AI request is sent yet: choose Resume interrupted run in the Session tab.");
    const auto info = s.run()->resumeInfo();
    QVERIFY2(info.available && info.decisions.empty(), qPrintable(info.reason));
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = paid;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QCOMPARE(4 + s.mock->requests.load(), whole);
}

void TestRunControlsStopSends::childPausesThenWaits() {
    const QString folder = qEnvironmentVariable("MG_4749_CHILD_DIR");
    if (folder.isEmpty()) QSKIP("started only by noAnswerIsPaidTwice");
    Studio s(folder);
    s.paid = qEnvironmentVariableIsSet("MG_4749_CHILD_PAID");
    pauseAfterTheFourthAnswer(s, QDir(folder).filePath("paused.txt"));
    if (QTest::currentTestFailed()) return;
    QTest::qWait(120000);
    QFAIL("the child studio was not killed");
}

// The run was started before the song was closed, and no task of it is running.
void TestRunControlsStopSends::openedAgain() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    SessionControlsBar* bar = s.controls();
    QVERIFY(sid && bar && button(bar, "sessionStart")->isEnabled());
    button(bar, "sessionStart")->click();
    SAYS(bar, "Running.");
    s.close();
    s.open();
    bar = s.controls();
    QVERIFY(bar);
    SAYS(bar, "Opened again: nothing runs until you resume.");
    QVERIFY(button(bar, "sessionResume")->isEnabled());
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Active);
}

// Paused inside a tool loop, saved and closed, opened again: the run goes on over its records and sends no answered turn again.
void TestRunControlsStopSends::pausedRunAfterARestart() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    QVERIFY2(s.start(std::make_shared<CountingMock>(1), sid, true), qPrintable(s.run()->statusText()));
    QVERIFY(s.holding());
    const std::string run = s.run()->runId().toStdString();
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    button(bar, "sessionSaveClose")->click();
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
    s.w.reset();
    const int before = s.mock->requests.load();
    QCOMPARE(before, 1);

    s.open();
    s.useOneTask(*sid);
    const auto info = s.run()->resumeInfo();
    QVERIFY2(info.available && info.decisions.empty(), qPrintable(info.reason));
    s.mock = std::make_shared<CountingMock>();
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    int recorded = 0;
    orch::SessionService sessions(s.store().store());
    const ws::TaskId task = mgtest::taskId(sessions, *sid, "form@song");
    std::set<std::string> loops;
    for (const auto& e : std::move(s.store().store().read()).take()->eventsFor(task.str()).value())
        if (e.kind == "toolloop.started") loops.insert(Json::parse(e.payload).value()["loop"].asString());
    for (const auto& id : loops) {
        const auto l = ws::loopStatus(s.store().store(), task, id);
        QVERIFY(l.ok() && (id.rfind(run + "-", 0) == 0 || id.rfind(run + "_", 0) == 0));
        QCOMPARE(l.value().deliveredSends, l.value().turnsAnswered);  // no answered turn was sent twice
        recorded += l.value().deliveredSends;
    }
    QVERIFY(s.mock->requests.load() > 0);
    QCOMPARE(before + s.mock->requests.load(), recorded);
}

void TestRunControlsStopSends::tabBuiltBefore_data() {
    QTest::addColumn<bool>("otherSession");
    QTest::newRow("the tab showed no session") << false;
    QTest::newRow("the tab showed another session") << true;
}

void TestRunControlsStopSends::tabBuiltBefore() {
    QFETCH(bool, otherSession);
    QTemporaryDir d;
    Studio s(d);
    std::optional<ws::SessionId> shown;
    if (otherSession) {
        shown = s.newSession();
        QVERIFY(shown);
    }
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    if (!otherSession) QCOMPARE(bar->statusText(), QStringLiteral("No session chosen."));
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    QCOMPARE(s.controls(), bar);  // the same tab as before
    SAYS(bar, "This run is working now: run ");
    QVERIFY(bar->statusText().contains(QString::fromStdString(sid->str())));
    QVERIFY(pressCancel(bar).contains(QString::fromStdString(sid->str())));
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Cancelled);
    if (shown) QVERIFY(s.stored(*shown) == ws::SessionStatus::Active);  // the other session was left alone
}

void TestRunControlsStopSends::runWithoutASession() {
    QTemporaryDir d;
    Studio s(d);
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    QVERIFY(s.start(std::make_shared<CountingMock>(1), std::nullopt) && s.holding());
    SAYS(bar, "of the Session tab");
    (void)pressCancel(bar);
    s.mock->released = true;
    ENDS(s);
    QTRY_VERIFY(bar->statusText().contains(QStringLiteral("Run cancelled.")));
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(!button(bar, "sessionCancel")->isEnabled());

    // Save & close reaches it as well.
    QVERIFY(s.start(std::make_shared<CountingMock>(1, true), std::nullopt) && s.holding());
    button(bar, "sessionSaveClose")->click();
    SAYS(bar, "The studio saves the song and closes now.");
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
    QVERIFY(!s.run()->isRunning());
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 1);
}

// The song file cannot be written: the run stops all the same, and the text says what was not saved.
void TestRunControlsStopSends::cancelNotStored() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("BEGIN IMMEDIATE")));
        (void)pressCancel(bar);
        SAYS(bar, "the saved session could not be marked cancelled");
        QVERIFY(other.run(QStringLiteral("ROLLBACK")));
    }
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Active);
}

void TestRunControlsStopSends::otherSong_data() {
    QTest::addColumn<QString>("way");
    QTest::addColumn<bool>("folder");
    for (const char* way : {"open project", "new", "import", "undo"})
        for (const bool folder : {true, false}) QTest::addRow("%s, %s", way, folder ? "song folder" : "no folder") << QString(way) << folder;
}

// Another song is shown during the run, by each way of the window: the run is stopped once and sends nothing more.
void TestRunControlsStopSends::otherSong() {
    QFETCH(QString, way);
    QFETCH(bool, folder);
    QTemporaryDir d;
    Studio s(d.path(), folder);
    auto* doc = s.w->document();
    Composition other = mgtest::modeSong();
    other.title = "Another song";
    other.tracks[0].notes[0].pitch += 2;
    if (!folder) QVERIFY(doc->loadSong(mgtest::modeSong(), "own").ok());  // a window without a folder starts with an empty song
    if (way == "undo") QVERIFY(doc->loadSong(other, "before").ok() && doc->loadSong(mgtest::modeSong(), "own").ok());
    const auto sid = folder ? s.newSession() : std::nullopt;
    QCOMPARE(sid.has_value(), folder);
    QVERIFY(s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    if (folder) QVERIFY(doc->loadSong(doc->comp(), "the same song").ok());
    QCOMPARE(s.mock->cancels.load(), 0);  // the same song again leaves the run alone
    s.w->setNewSongDecider([] { return 1; });  // Discard
    Presser yes(way == "new" ? QStringLiteral("Empty this song") : QStringLiteral("Discard"));
    if (way == "open project") {
        const QString file = d.filePath("other.mgproj");
        QVERIFY(saveProject(file.toStdString(), other).ok());
        QVERIFY(s.w->openProject(file).ok());
    } else if (way == "new") {
        QVERIFY(s.w->newSongCommand().ok());
    } else if (way == "import") {
        const QString file = d.filePath("other.mid");
        const auto bytes = midi::writeSmf(midi::compositionToSmf(other));
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
        f.close();
        QVERIFY(s.w->importMidiFile(file).ok());
    } else {
        for (int i = 0; i < 5 && doc->comp().title != other.title; ++i) doc->undo();
        QCOMPARE(doc->comp().title, other.title);
    }
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("Another song or branch is open now, so the run was stopped.")), qPrintable(s.run()->statusText()));
    s.mock->released = true;  // the answer comes after the switch
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 1);
    QVERIFY2(s.run()->statusText().contains(folder ? QStringLiteral("are stored with the song and branch they were made for") : QStringLiteral("they are lost when the studio closes")),
             qPrintable(s.run()->statusText()));
}

void TestRunControlsStopSends::lateAnswerIsKept_data() {
    QTest::addColumn<bool>("restart");
    QTest::newRow("in the same window") << false;
    QTest::newRow("after the studio was closed") << true;
}

// The paid answer comes when another song is open. The first song has it when it is open again, and Resume does not ask twice.
void TestRunControlsStopSends::lateAnswerIsKept() {
    QFETCH(bool, restart);
    int whole = 0;
    {
        QTemporaryDir d;
        Studio s(d);
        const auto sid = s.newSession();
        QVERIFY(sid && startMixedRun(s, std::make_shared<CountingMock>(), *sid));
        ENDS(s);
        whole = s.mock->requests.load();
        QVERIFY(whole > 1);
    }
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && startMixedRun(s, std::make_shared<CountingMock>(1), *sid) && s.holding());
    const Composition first = s.w->document()->comp();
    Composition other = first;
    other.title = "Another song";
    other.tracks[0].notes[0].pitch += 2;
    QVERIFY(s.w->document()->loadSong(other, "Open project").ok());
    const std::string shown = toJson(s.w->document()->comp()).dump();
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(toJson(s.w->document()->comp()).dump(), shown);  // the other song is as it was
    QVERIFY(!s.run()->resumeInfo().available);
    if (restart) {
        s.close();
        s.open();
        s.useOneTask(*sid);
        s.useMixedRoles();
        QCOMPARE(toJson(s.w->document()->comp()).dump(), shown);
        QVERIFY(!s.run()->resumeInfo().available);
        QVERIFY(s.w->document()->loadSong(first, "Open project").ok());
        QVERIFY2(s.run()->statusText().startsWith(QStringLiteral("The song of run %1 is open again.").arg(s.run()->resumeInfo().runId)),
                 qPrintable(s.run()->statusText()));
    } else {
        s.w->document()->undo();
        QVERIFY2(s.run()->statusText().contains(QStringLiteral("is open again.")), qPrintable(s.run()->statusText()));
        // MG-4783: no promise about answers for a free model, whose requests without tools are not recorded.
        QVERIFY2(s.run()->statusText().endsWith(QStringLiteral("Choose Resume interrupted run to go on.")), qPrintable(s.run()->statusText()));
    }
    const auto info = s.run()->resumeInfo();
    QVERIFY2(info.available && info.decisions.empty(), qPrintable(info.reason));
    s.mock = std::make_shared<CountingMock>();
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QCOMPARE(1 + s.mock->requests.load(), whole);
}

// Each branch has its own interrupted run. The switch stops the run of main; both runs are still offered, each on its branch.
void TestRunControlsStopSends::anotherBranch() {
    QTemporaryDir d;
    Studio s(d);
    auto* doc = s.w->document();
    const auto sid = s.newSession();
    QVERIFY(sid && s.store().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(startMixedRun(s, std::make_shared<CountingMock>(), *sid));
    ENDS(s);
    const int whole = s.mock->requests.load();
    QVERIFY(whole > 1);
    QVERIFY(doc->switchBranch("other"));
    QVERIFY(startMixedRun(s, std::make_shared<CountingMock>(1), *sid) && s.holding());
    const QString onOther = s.run()->runId();
    s.run()->cancel();  // the Session tab's Cancel leaves the run resumable
    s.mock->released = true;
    ENDS(s);
    QVERIFY(s.run()->resumeInfo().available);
    QVERIFY(doc->switchBranch("main"));
    QVERIFY(!s.run()->resumeInfo().available);
    QVERIFY(startMixedRun(s, std::make_shared<CountingMock>(1), *sid) && s.holding());
    const QString onMain = s.run()->runId();
    QVERIFY(onMain != onOther);
    QVERIFY(doc->switchBranch("other"));
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 1);
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("are stored with the song and branch they were made for")), qPrintable(s.run()->statusText()));
    QVERIFY(s.run()->resumeInfo().available);
    QCOMPARE(s.run()->resumeInfo().runId, onOther);
    QVERIFY(doc->switchBranch("main"));
    QVERIFY(doc->switchBranch("other"));  // the text names the run that Resume would start here
    QVERIFY2(s.run()->statusText().contains(onOther) && !s.run()->statusText().contains(onMain), qPrintable(s.run()->statusText()));
    s.close();
    s.open();  // the branch shown last, read from the song folder
    s.useOneTask(*sid);
    s.useMixedRoles();
    doc = s.w->document();
    QCOMPARE(doc->activeBranch(), QStringLiteral("other"));
    QCOMPARE(s.run()->resumeInfo().runId, onOther);
    QVERIFY(doc->switchBranch("main"));
    QCOMPARE(s.run()->resumeInfo().runId, onMain);
    QVERIFY2(s.run()->statusText().contains(onMain), qPrintable(s.run()->statusText()));
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    s.mock = std::make_shared<CountingMock>();
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QCOMPARE(1 + s.mock->requests.load(), whole);
}

// The window is busy and answers nothing: the first request leaves all the same, and an edit does not stop it.
void TestRunControlsStopSends::windowBusy() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    // The run's thread begins after the edit was told. In between the run asks the window, rightly, and nobody answers in this check.
    auto* threads = QThreadPool::globalInstance();
    const auto told = std::make_shared<QSemaphore>();
    const auto go = qScopeGuard([told, threads, most = threads->maxThreadCount()] {
        threads->setMaxThreadCount(most);
        told->release();
    });
    threads->setMaxThreadCount(1);
    threads->start([told] { told->acquire(); });
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid));
    QVERIFY(s.w->document()->apply("an edit", [](Composition& c) { c.tracks[0].notes[0].velocity ^= 1; return okStatus(); }));
    QVERIFY(!s.mock->held);
    told->release();
    for (int i = 0; i < 400 && !s.mock->held; ++i) QThread::msleep(25);  // no event is processed here
    QVERIFY2(s.mock->held, qPrintable(s.run()->statusText()));
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.run()->coordinator()->status() == orch::SessionStatus::Cancelled, false);
}

// Another song is on its way into the window and nobody has been told of it yet: the turn that is due then is not sent.
void TestRunControlsStopSends::changeUnderWay() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.w->document()->flushAutosave());
    QVERIFY(s.start(std::make_shared<CountingMock>(1), sid, true) && s.holding());
    QCOMPARE(s.mock->toolTurns.load(), 1);  // its next turn needs nothing from the window but this question
    auto* doc = s.w->document();
    Composition other = doc->comp();
    other.title = "Another song";
    other.tracks[0].notes[0].pitch += 2;
    int during = -1;
    const auto hold = connect(doc, &StudioDocument::saveStateChanged, this, [&] {  // stored, and changed() comes after this
        if (during >= 0 || doc->comp().title != other.title) return;
        s.mock->released = true;
        QThread::msleep(1500);
        during = s.mock->requests.load();
    });
    QVERIFY(doc->loadSong(other, "Open project").ok());
    disconnect(hold);
    QCOMPARE(during, 1);
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.run()->coordinator()->status(), orch::SessionStatus::Cancelled);
}

void TestRunControlsStopSends::songAskedAlone_data() {
    QTest::addColumn<bool>("branch");
    QTest::newRow("another branch") << true;
    QTest::newRow("another song") << false;
}

// No signal of the document reaches the session: the question before each request stops the run.
void TestRunControlsStopSends::songAskedAlone() {
    QFETCH(bool, branch);
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.store().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.start(std::make_shared<CountingMock>(1), sid, true) && s.holding());
    auto* doc = s.w->document();
    QObject::disconnect(doc, nullptr, s.run(), nullptr);
    Composition other = doc->comp();
    other.title = "Another song";
    other.tracks[0].notes[0].pitch += 2;
    QVERIFY(branch ? doc->switchBranch("other") : doc->loadSong(other, "Open project").ok());
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.run()->coordinator()->status(), orch::SessionStatus::Cancelled);
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("Another song or branch is open now")), qPrintable(s.run()->statusText()));
}

// The run waits for the decision about its plan. In another song Reject would start the other roles.
void TestRunControlsStopSends::rejectThePlanInAnotherSong() {
    QTemporaryDir d;
    Studio s(d);
    const int row = stagedPlan(s);
    QVERIFY(row >= 0);
    const int before = s.mock->requests.load();
    Composition other = s.w->document()->comp();
    other.tracks[0].notes[0].pitch += 2;
    QVERIFY(s.w->document()->loadSong(other, "Open project").ok());
    QVERIFY(!s.run()->rejectRow(row));
    QVERIFY2(s.run()->statusText().startsWith(QStringLiteral("Not rejected: the run would go on")), qPrintable(s.run()->statusText()));
    QTest::qWait(500);
    QCOMPARE(s.mock->requests.load(), before);
    s.w->document()->undo();
    QVERIFY2(s.run()->rejectRow(row), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > before);
}

// Another branch with the same music: Approve would refuse there, so Resume sends nothing.
void TestRunControlsStopSends::resumeOnAnotherBranch() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid && s.store().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    button(bar, "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
    QVERIFY(s.w->document()->switchBranch("other"));
    button(bar, "sessionResume")->click();
    SAYS(bar, "Still paused: another branch is open.");
    QTest::qWait(1500);
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(s.w->document()->switchBranch("main"));
    button(bar, "sessionResume")->click();
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 1);
}

// Cancel during the plan request of Compose with AI: a plan that would need a repair is not asked for again.
void TestRunControlsStopSends::noPlanRepairAfterCancel() {
    QTemporaryDir d;
    Studio s(d);
    s.mock = std::make_shared<CountingMock>(1, false, "This is no plan.");
    auto* flow = s.w->studioShell()->aiSongFlow();
    flow->setProviderSource([m = s.mock] { return AiSongFlow::Connection{m, {}, {}}; });
    QVERIFY(s.w->composeWithAi());
    QCoreApplication::processEvents();
    composer::SongBrief brief;
    brief.prompt = "A calm piece for piano and bass in A minor.";
    s.w->findChild<BriefPanel*>()->setBrief(brief);
    auto* panel = s.w->findChild<AiSongFlowPanel*>();
    QVERIFY(panel);
    QVERIFY2(panel->triggerPrimary(), qPrintable(flow->statusText()));
    QVERIFY(s.holding());
    auto* cancel = panel->findChild<QPushButton*>(QStringLiteral("aiSongCancel"));
    QVERIFY(cancel && cancel->isEnabled());
    cancel->click();
    s.mock->released = true;
    flow->waitForIdle();
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY2(flow->statusText().contains(QStringLiteral("it was not asked for again")), qPrintable(flow->statusText()));
}

// Bass and rhythm are switched off in the plan, so the roles that do this work have no task of their own. They still ask the
// paid model: each answer has a place, also after a restart, and none is paid twice.
void TestRunControlsStopSends::switchedOffWorkHasAPlace() {
    const std::vector<std::string> without{"bass_specialist", "rhythm_specialist"};
    int whole = 0;
    {
        QTemporaryDir d;
        Studio s(d);
        s.paid = s.lessWork = true;
        const auto sid = s.newSession();
        QVERIFY(sid);
        for (const auto& role : without) QVERIFY2(!orch::sessionRoleTask(*sid)(s.store().store(), role).value(), role.c_str());
        QVERIFY2(startMixedRun(s, std::make_shared<CountingMock>(), *sid), qPrintable(s.run()->statusText()));
        ENDS(s);
        whole = s.mock->requests.load();
        QVERIFY(whole > 4);
        QCOMPARE(s.recorded(*sid), whole);
        for (const auto& role : without) {
            const auto task = orch::sessionRoleTask(*sid)(s.store().store(), role).value();
            QVERIFY2(task, role.c_str());
            auto r = std::move(s.store().store().read()).take();
            const auto events = r->eventsFor(task->str()).value();
            if (role == "rhythm_specialist") continue;  // the song has no drums: it asks nothing
            QVERIFY2(std::any_of(events.begin(), events.end(), [](const auto& e) { return e.kind == "toolloop.turn_answered"; }), role.c_str());
        }
    }
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    {
        Studio s(d);
        s.paid = s.lessWork = true;
        pauseAfterTheFourthAnswer(s, d.filePath("paused.txt"));
        if (QTest::currentTestFailed()) return;
        sid = s.run()->runSession();
        QVERIFY(sid);
    }
    Studio s(d);
    s.paid = true;
    s.useMixedRoles();
    QCOMPARE(s.recorded(*sid), 4);
    SessionControlsBar* bar = s.controls();
    QVERIFY(bar);
    bar->setResumeChooser([](ResumeChoiceDialog&) { return true; });
    button(bar, "sessionResume")->click();
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QCOMPARE(4 + s.mock->requests.load(), whole);
    QCOMPARE(s.recorded(*sid), whole);
}

void TestRunControlsStopSends::planStaysApproved_data() {
    QTest::addColumn<bool>("session");
    QTest::newRow("AI song") << true;
    QTest::newRow("Session tab") << false;
}

// The places for the answers are no part of the plan: it stays approved, and the pause is stored and still there after a restart.
void TestRunControlsStopSends::planStaysApproved() {
    QFETCH(bool, session);
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    const auto approved = [&sid](Studio& s) {
        orch::SessionService sessions(s.store().store());
        return orch::GuidedMode(s.store(), sessions).status(*sid).value().planChoice == orch::DecisionChoice::Approve;
    };
    {
        Studio s(d);
        s.paid = true;
        const auto song = s.newSession();
        QVERIFY(song && s.start(std::make_shared<CountingMock>(1), session ? song : std::nullopt) && s.holding());
        sid = s.run()->runSession();
        QVERIFY(sid);
        QCOMPARE(approved(s), session);
        orch::SessionService sessions(s.store().store());  // the run's own session holds only places for answers: no plan to approve
        const auto inbox = orch::buildApprovalInbox(s.store(), sessions);
        QVERIFY(inbox.ok());
        for (const auto& i : inbox.value().items) QVERIFY(i.session != *sid || i.kind != orch::InboxItemKind::Plan);
        SessionControlsBar* bar = s.controls();
        QVERIFY(bar);
        button(bar, "sessionPause")->click();
        SAYS_NOT(bar, "could not be saved");
        s.mock->released = true;
        QTRY_VERIFY_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("Paused: nothing more is sent")), 30000);
        QVERIFY(s.stored(*sid) == ws::SessionStatus::Paused);
        QCOMPARE(s.mock->requests.load(), 1);
    }
    Studio s(d);
    QVERIFY(s.stored(*sid) == ws::SessionStatus::Paused);
    QCOMPARE(approved(s), session);
}

// The record of a run by an older version doesn't name the music without its locks, and that version kept some answers only in
// memory. Nothing is paid again before the person says so.
void TestRunControlsStopSends::olderRunAsksBeforeItPaysAgain() {
    QTemporaryDir d;
    {
        Studio s(d);
        s.paid = true;
        pauseAfterTheFourthAnswer(s, d.filePath("paused.txt"));
        if (QTest::currentTestFailed()) return;
    }
    const auto key = QStringLiteral("composer.resume");
    {
        Studio s(d);
        const auto text = s.w->document()->draft(key);
        QVERIFY(text);
        auto record = Json::parse(text->toStdString()).value();
        record["base_music"] = Json("");
        QVERIFY(s.w->document()->saveDraft(key, QString::fromStdString(record.dump()), true).ok());
    }
    Studio s(d);
    s.useMixedRoles();
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = true;
    QStringList named;
    bool answer = false;
    s.run()->setPayAgainPrompter([&](const QStringList& roles) {
        named = roles;
        return answer;
    });
    QVERIFY(!s.run()->resumeRun(s.mock));
    QVERIFY(!named.isEmpty());
    QVERIFY2(s.run()->statusText().contains(named.first()) && s.run()->statusText().endsWith(QStringLiteral("Nothing was sent.")),
             qPrintable(s.run()->statusText()));
    QTest::qWait(300);
    QCOMPARE(s.mock->requests.load(), 0);
    answer = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 0);
}

// The last question comes after everything that can still ask or change the key: here a lock is set in a step next to the
// connection, inside consent, accounts and keys.
void TestRunControlsStopSends::lastCheckNextToTheConnection() {
    auto counter = std::make_shared<CountingMock>();
    struct Forward final : ai::ModelProvider {
        explicit Forward(ai::ModelProvider& p, std::function<void()> f = {}) : to(p), before(std::move(f)) {}
        ai::ModelProvider& to;
        std::function<void()> before;
        std::string name() const override { return to.name(); }
        bool isMock() const override { return to.isMock(); }
        ai::ProviderCapabilities capabilities() const override { return to.capabilities(); }
        ai::StructuredResponse send(const ai::StructuredRequest& r) override {
            if (before) before();
            return to.send(r);
        }
    };
    bool locked = false;
    qt::ProviderFactory factory;
    factory.setAdapterBuilder([&](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forward>(*counter); });
    qt::ProviderChainOptions o;
    qt::LlmEndpointConfig local;
    local.baseUrl = "http://127.0.0.1:9/v1";
    local.model = "mock-model";
    local.maxTokens = 64;
    o.local = local;
    o.innerGuard = [&](ai::ModelProvider& inner) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forward>(inner, [&] { locked = true; }); };
    auto chain = factory.build(std::move(o));
    QVERIFY2(chain.ok(), chain.ok() ? "" : chain.error().message.c_str());
    ai::StructuredRequest r;
    r.model = "mock-model";
    r.turns = {{"user", "hello", {}, {}}};
    r.maxTokens = 16;
    r.content = ai::SongContent::noSong();
    r.lastCheck = [&] { return locked ? Status::fail("x.locked", "LEAD is locked") : okStatus(); };
    const auto refused = chain.value()->send(r);
    QCOMPARE(QString::fromStdString(refused.failure.code), QStringLiteral("x.locked"));
    QVERIFY(ai::failedBeforeSending(refused.failure));
    QCOMPARE(counter->requests.load(), 0);
    r.lastCheck = {};
    QVERIFY(chain.value()->send(r).ok);
    QCOMPARE(counter->requests.load(), 1);
}

void TestRunControlsStopSends::everyPaidAnswerHasAPlace_data() {
    QTest::addColumn<bool>("session");
    QTest::addColumn<bool>("tools");
    QTest::newRow("AI song, tools") << true << true;
    QTest::newRow("AI song, no tools") << true << false;
    QTest::newRow("Session tab, tools") << false << true;
    QTest::newRow("Session tab, no tools") << false << false;
}

// The plan of an AI song has no task for the music theorist or the transition specialist, and a run of the Session tab has no
// saved session. Each gets a place first, so the song holds every paid answer.
void TestRunControlsStopSends::everyPaidAnswerHasAPlace() {
    QFETCH(bool, session);
    QFETCH(bool, tools);
    QTemporaryDir d;
    Studio s(d);
    s.paid = true;
    const auto sid = s.newSession();
    QVERIFY(sid);
    const auto run = [&] {
        QVERIFY2(s.start(std::make_shared<CountingMock>(), session ? sid : std::nullopt, tools), qPrintable(s.run()->statusText()));
        QVERIFY(s.run()->runSession().has_value());
        QCOMPARE(*s.run()->runSession() == *sid, session);
        ENDS(s);
        QVERIFY(s.mock->requests.load() > 1);
    };
    run();
    if (QTest::currentTestFailed()) return;
    const auto kept = *s.run()->runSession();
    const int first = s.mock->requests.load();
    QCOMPARE(s.recorded(kept), first);
    QVERIFY(orch::sessionRoleTask(kept)(s.store().store(), "music_theorist").value().has_value());
    run();  // again: the same session keeps it, beside the first answers
    if (QTest::currentTestFailed()) return;
    QVERIFY(*s.run()->runSession() == kept);
    QCOMPARE(s.recorded(kept), first + s.mock->requests.load());
}

void TestRunControlsStopSends::noPlaceNoPaidRequest_data() {
    QTest::addColumn<bool>("folder");
    QTest::newRow("no song folder") << false;
    QTest::newRow("no task") << true;
}

// No place for the answer: nothing is sent to a paid model.
void TestRunControlsStopSends::noPlaceNoPaidRequest() {
    QFETCH(bool, folder);
    QTemporaryDir d;
    Studio s(d.path(), folder);
    s.paid = true;
    if (folder) {
        const auto sid = s.newSession();
        s.run()->setDurableLoopTaskResolver([](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return std::nullopt; });
        QVERIFY(sid && s.start(std::make_shared<CountingMock>(), sid, true));
        ENDS(s);
        QCOMPARE(s.mock->requests.load(), 0);
        return;
    }
    QVERIFY(!s.start(std::make_shared<CountingMock>(), std::nullopt));
    QCOMPARE(s.mock->requests.load(), 0);
    QVERIFY2(s.run()->statusText().startsWith(QStringLiteral("Not started: this song is not in a song folder")), qPrintable(s.run()->statusText()));
    s.paid = false;  // a free model needs no place
    QVERIFY2(s.start(std::make_shared<CountingMock>(), std::nullopt), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 0);
}

// A request waits behind another one. What its last question finds then ends it, and the next one gets the turn.
void TestRunControlsStopSends::lastCheckAfterTheTurn() {
    QTemporaryDir d;
    Studio s(d);
    auto chain = std::make_shared<CountingMock>(1);
    auto* connection = s.w->studioShell()->aiConnection();
    QVERIFY(connection);
    const auto send = [connection, chain](std::function<Status()> lastCheck) {
        return std::async(std::launch::async, [one = connection->oneAtATime(chain), lastCheck] {
            ai::StructuredRequest r;
            r.turns = {{"user", "another action", {}, {}}};
            r.lastCheck = lastCheck;
            return one->send(r);
        });
    };
    auto first = send({});
    const auto end = qScopeGuard([&] { chain->released = true; });
    QTRY_VERIFY_WITH_TIMEOUT(chain->held.load(), 20000);
    std::atomic<bool> locked{false};
    auto second = send([&] { return locked ? Status::fail("x.locked", "LEAD is locked") : okStatus(); });
    QTest::qWait(300);
    locked = true;
    chain->released = true;
    const auto refused = second.get();
    QVERIFY(first.get().ok);
    QCOMPARE(QString::fromStdString(refused.failure.code), QStringLiteral("x.locked"));
    QVERIFY(ai::failedBeforeSending(refused.failure));
    QCOMPARE(chain->requests.load(), 1);
    QVERIFY(send({}).get().ok);  // the turn is free again
    QCOMPARE(chain->requests.load(), 2);
}

// Approve is refused while another branch is shown, and the plan goes on waiting.
void TestRunControlsStopSends::planWaitsOnAnotherBranch() {
    QTemporaryDir d;
    Studio s(d);
    const int row = stagedPlan(s);
    QVERIFY(row >= 0);
    const int before = s.mock->requests.load();
    QVERIFY(s.store().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(s.w->document()->switchBranch("other"));
    QVERIFY(!s.run()->approveRow(row));
    QTest::qWait(500);
    QCOMPARE(s.run()->coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    QCOMPARE(s.mock->requests.load(), before);
    QVERIFY(s.w->document()->switchBranch("main"));
    QVERIFY2(s.run()->approveRow(row), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > before);
}

// A lock changes no music, so the run goes on, and its answers are stored with the version it was made from.
void TestRunControlsStopSends::rejectThePlanAfterALock_data() {
    QTest::addColumn<bool>("stored");
    QTest::newRow("the lock is stored") << true;
    QTest::newRow("the lock waits for the next autosave") << false;
}
void TestRunControlsStopSends::rejectThePlanAfterALock() {
    QFETCH(bool, stored);
    QTemporaryDir d;
    Studio s(d);
    s.plan = kLockPlan;
    const int row = stagedPlan(s);
    QVERIFY(row >= 0);
    const int before = s.mock->requests.load();
    const QString version = s.w->document()->committedRevisionToken();
    QVERIFY(s.w->document()->apply("lock", [](Composition& c) { c.tracks[0].locked = true; return okStatus(); }));
    if (stored) (void)s.w->document()->revisionToken();  // reading it stores the edit
    QCOMPARE(s.w->document()->committedRevisionToken() != version, stored);
    QVERIFY2(s.run()->rejectRow(row), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY2(s.run()->coordinator()->status() == orch::SessionStatus::Completed || s.run()->coordinator()->status() == orch::SessionStatus::BudgetExhausted,
             qPrintable(s.run()->statusText()));
    QVERIFY(s.mock->requests.load() > before + 1);
    QVERIFY(s.run()->coordinator()->proposals().size() > 1);  // the plan, and what the roles changed after the lock
    QVERIFY2(s.run()->unsavedAnswers() == 0, qPrintable(s.run()->statusText()));
}

// A track is locked while a request is under way, and the run ends before the next autosave. Its changes are saved. The lock still
// protects its track, also one that another program stored.
void TestRunControlsStopSends::lockDuringARun_data() {
    QTest::addColumn<bool>("inside");
    QTest::addColumn<bool>("elsewhere");
    QTest::newRow("a change of other tracks") << false << false;
    QTest::newRow("a change of the locked track") << true << false;
    QTest::newRow("locked by another program") << false << true;
}
void TestRunControlsStopSends::lockDuringARun() {
    QFETCH(bool, inside);
    QFETCH(bool, elsewhere);
    // With LEAD locked the last answer brings no change. An answer with changes would store the waiting lock along with them.
    const std::string track = "LEAD";
    std::string change;
    std::size_t changes = 0;
    int last = 0;
    {
        QTemporaryDir d;  // the same run without a lock tells what it changes
        Studio s(d);
        QVERIFY(startLockRun(s, 0));
        ENDS(s);
        last = s.mock->requests.load();
        const auto all = storedChanges(s);
        changes = all.size();
        for (const auto& [id, touched] : all)
            if (change.empty() && !touched.empty() && touched.count(track) == (inside ? 1u : 0u)) change = id;
    }
    QVERIFY(!change.empty());
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(startLockRun(s, last));
    auto* doc = s.w->document();
    const QString version = doc->committedRevisionToken();
    if (elsewhere) {
        auto store = ws::SqliteWorkspaceStore::open((s.song + "/" + ws::kDatabaseFileName).toStdString());
        QVERIFY(store.ok());
        auto other = ws::WorkspaceService::open(*store.value());
        QVERIFY(other.ok());
        auto head = other->snapshot("main").value();
        Composition c = head.envelope.score;
        QVERIFY(lockTrack(c, track).ok());
        const ws::ChangeRequest r{"main", head.token.str(), ws::envelopeWithScore(head.envelope, c, "lock").value(), ws::ChangeKind::LockChange, "lock", "lock", {}};
        QVERIFY(other->commit(r, ws::Actor::user()).ok());
    } else {
        QVERIFY(doc->apply("lock", [&](Composition& c) { return lockTrack(c, track); }));
        QCOMPARE(doc->committedRevisionToken(), version);  // it waits for the next autosave
    }
    s.mock->released = true;
    ENDS(s);
    QVERIFY2(s.run()->unsavedAnswers() == 0, qPrintable(s.run()->statusText()));
    // Each change is stored, or the review refused it for the lock or for another change. None that is stored touches the locked track.
    const auto kept = storedChanges(s);
    const auto rows = s.run()->proposalRows();
    const auto rowOf = [&](const std::string& id) {
        return static_cast<int>(std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.id.toStdString() == id; }) - rows.begin());
    };
    std::size_t refused = 0;
    for (const auto& r : rows) {
        if (r.status == QStringLiteral("withdrawn")) continue;
        const auto it = std::find_if(kept.begin(), kept.end(), [&](const auto& k) { return k.first == r.id.toStdString(); });
        if (it != kept.end()) {
            QVERIFY2(elsewhere || !it->second.count(track), qPrintable(r.id + QStringLiteral(": ") + r.summary));
            continue;
        }
        QCOMPARE(r.status, QStringLiteral("not_staged"));
        if (r.summary.contains(QStringLiteral("conflicts with"))) continue;  // two changes of the same bars: the first wins
        QVERIFY2(r.summary.contains(QStringLiteral("lock")), qPrintable(r.id + QStringLiteral(": ") + r.summary));
        ++refused;
    }
    QVERIFY(!kept.empty());
    if (elsewhere) QCOMPARE(kept.size(), changes);
    if (inside) {
        QVERIFY(refused > 0);
        // The same for a lock that is set after the run, on a track that a stored change touches.
        const auto other = std::find_if(kept.begin(), kept.end(), [](const auto& k) { return !k.second.empty(); });
        QVERIFY(other != kept.end());
        change = other->first;
        QVERIFY(doc->apply("lock", [&](Composition& c) { return lockTrack(c, *other->second.begin()); }));
    }
    const auto notes = [&] { return toJson(orch::withLocksOf(Composition{}, doc->comp())).dump(); };
    const std::string music = notes();
    QCOMPARE(s.run()->approveRow(rowOf(change)), !inside && !elsewhere);
    if (inside || elsewhere) {
        QVERIFY2(s.run()->statusText().contains(elsewhere ? QStringLiteral("ws.service.stale") : QStringLiteral("lock")), qPrintable(s.run()->statusText()));
        QCOMPARE(notes(), music);
    } else {
        QVERIFY(notes() != music);
    }
    s.close();
    s.open();
    QVERIFY(isLocked(s.w->document()->comp(), track));
}

// While the song takes no lock, the changes of the run are not saved without it either, and the text says so. The next save stores both.
// MG-4707: that failed save also holds the run's next request back, so a run that is not at its last request waits for the save.
void TestRunControlsStopSends::lockThatCannotBeStored_data() {
    QTest::addColumn<bool>("lastRequest");
    QTest::newRow("in the first request") << false;
    QTest::newRow("in the last request") << true;
}
void TestRunControlsStopSends::lockThatCannotBeStored() {
    QFETCH(bool, lastRequest);
    int last = 0;
    {
        QTemporaryDir d;  // the same run without a lock tells how many requests it sends
        Studio s(d);
        QVERIFY(startLockRun(s, 0));
        ENDS(s);
        last = s.mock->requests.load();
        QVERIFY(last > 1);
    }
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(startLockRun(s, lastRequest ? last : 1));
    auto* doc = s.w->document();
    QVERIFY(doc->apply("lock", [](Composition& c) { return lockTrack(c, "BASS"); }));
    {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("CREATE TRIGGER mg4749 BEFORE INSERT ON revisions WHEN NEW.reason NOT LIKE 'composer session%' "
                                         "BEGIN SELECT RAISE(ABORT, 'full'); END")));
    }
    QString why;
    QVERIFY(!doc->flushAutosave(&why));  // tried now, so the case does not depend on when the autosave comes
    s.mock->released = true;
    if (!lastRequest) {
        QTRY_VERIFY_WITH_TIMEOUT(s.run()->statusText().startsWith(QStringLiteral("Waiting: saving the song is failing")), 30000);
        QTest::qWait(1500);  // the gate looks again every 0.5 s
        QVERIFY(s.run()->isRunning());
        QCOMPARE(s.mock->requests.load(), 1);
        {
            OtherProgram other(s.song);
            QVERIFY(other.run(QStringLiteral("DROP TRIGGER mg4749")));
        }
        QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
        ENDS(s);
        QCOMPARE(s.mock->requests.load(), last);
        QVERIFY2(s.run()->unsavedAnswers() == 0, qPrintable(s.run()->statusText()));
        QVERIFY(!storedChanges(s).empty());
        s.close();
        s.open();
        QVERIFY(isLocked(s.w->document()->comp(), "BASS"));
        return;
    }
    ENDS(s);
    const int waiting = s.run()->unsavedAnswers();
    QVERIFY(waiting > 0);
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("not saved")), qPrintable(s.run()->statusText()));
    QVERIFY(storedChanges(s).empty());
    {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("DROP TRIGGER mg4749")));
    }
    QVERIFY2(doc->flushAutosave(&why), qPrintable(why));
    QTRY_COMPARE(s.run()->unsavedAnswers(), 0);
    QCOMPARE(storedChanges(s).size(), static_cast<std::size_t>(waiting));
    s.close();
    s.open();
    QVERIFY(isLocked(s.w->document()->comp(), "BASS"));
}

// The same, and the program ends by force right after the run: the lock and every change of the run are in the song.
void TestRunControlsStopSends::endedByForceAfterALock() {
    QTemporaryDir d;
    const QString ready = d.filePath("ended.txt");
    QProcess child;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_4749_CHILD_DIR"), d.path());
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_run_controls_stop_sends"), QStringLiteral("childLocksThenWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 120000);
    QVERIFY(QFile::exists(ready));
    child.kill();  // no save, no close, no destructor
    QVERIFY(child.waitForFinished(30000));
    QFile f(ready);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const auto changes = f.readAll().toULongLong();
    QVERIFY(changes > 0);
    Studio s(d);
    QVERIFY(isLocked(s.w->document()->comp(), "LEAD"));
    QCOMPARE(storedChanges(s).size(), static_cast<std::size_t>(changes));
    const auto rows = s.run()->proposalRows();
    QCOMPARE(std::count_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; }), static_cast<std::ptrdiff_t>(changes));
}

void TestRunControlsStopSends::childLocksThenWaits() {
    const QString folder = qEnvironmentVariable("MG_4749_CHILD_DIR");
    if (folder.isEmpty()) QSKIP("started only by endedByForceAfterALock");
    int last = 0;
    {
        QTemporaryDir d;
        Studio s(d);
        QVERIFY(startLockRun(s, 0));
        ENDS(s);
        last = s.mock->requests.load();
    }
    Studio s(folder);
    QVERIFY(startLockRun(s, last));
    QVERIFY(s.w->document()->apply("lock", [](Composition& c) { return lockTrack(c, "LEAD"); }));  // as in lockDuringARun
    s.mock->released = true;
    ENDS(s);
    QSaveFile f(QDir(folder).filePath("ended.txt"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    const auto rows = s.run()->proposalRows();
    f.write(QByteArray::number(static_cast<qlonglong>(std::count_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; }))));
    QVERIFY(f.commit());
    QThread::sleep(120);  // no timer or event of the studio may save anything now
    QFAIL("the child studio was not killed");
}

// The song takes no record of an answer, or of a request before it leaves: nothing more is sent, and the text says which it was.
void TestRunControlsStopSends::answerNotRecorded_data() {
    QTest::addColumn<QString>("kind");
    QTest::addColumn<bool>("last");
    QTest::newRow("the first answer") << "toolloop.turn_answered" << false;
    QTest::newRow("the last answer") << "toolloop.turn_answered" << true;  // no role comes after it
    QTest::newRow("the second request") << "toolloop.turn_dispatched" << false;
}
void TestRunControlsStopSends::answerNotRecorded() {
    QFETCH(QString, kind);
    QFETCH(bool, last);
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    int holdAt = 1;
    if (last) {
        QVERIFY(s.start(std::make_shared<CountingMock>(), sid, true));
        ENDS(s);
        holdAt = s.mock->requests.load();
        QVERIFY(holdAt > 1);
    }
    QVERIFY(s.start(std::make_shared<CountingMock>(holdAt), sid, true) && s.holding());
    {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("CREATE TRIGGER mg4749 BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                         "BEGIN SELECT RAISE(ABORT, 'full'); END").arg(kind)));
    }
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), holdAt);
    const bool answer = kind == "toolloop.turn_answered";
    // MG-5292: the person learns whose answer it is and where to read it, and nothing says that it is kept
    static const QRegularExpression w1(QStringLiteral("An answer of [^.]+ could not be stored in the song, so nothing more was sent\\. You can read, copy or save it "
                                                      "in the Session tab\\. It may already have been charged\\. "));
    QCOMPARE(s.run()->statusText().count(w1), answer ? 1 : 0);
    if (answer) QVERIFY2(!s.run()->statusText().contains(QStringLiteral("answered turns are not sent again")), qPrintable(s.run()->statusText()));
    QCOMPARE(s.run()->statusText().count(QStringLiteral("The song could not record a step of the run, so nothing more was sent.")), answer ? 0 : 1);
}

void TestRunControlsStopSends::versionFromBeforeTheRestart_data() {
    QTest::addColumn<QString>("way");
    for (const char* way : {"Undo", "Restore version", "another branch looked at first", "an older version of the same song"}) QTest::newRow(way) << QString(way);
}
void TestRunControlsStopSends::versionFromBeforeTheRestart() {
    QFETCH(QString, way);
    const bool restore = way == "Restore version", branch = way.startsWith("another branch");
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.newSession());
    if (branch) QVERIFY(s.w->document()->flushAutosave() && s.store().createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    const Composition first = s.w->document()->comp();
    Composition second = first;
    second.tracks[0].notes[0].pitch += 2;
    if (way.startsWith("an older")) {
        QVERIFY(s.w->document()->setComposition(second, "an edit") && s.w->document()->flushAutosave());
    } else {
        second.title = "Another song";
        QVERIFY(s.w->document()->loadSong(second, "Open project").ok());
    }
    s.close();
    s.open();
    auto* doc = s.w->document();
    if (branch) {  // its head is the song of before
        QVERIFY(doc->switchBranch("other"));
        QCOMPARE(doc->comp().title, first.title);
        QVERIFY(doc->switchBranch("main"));
    }
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    if (restore) QVERIFY(doc->restoreVersion(doc->historyEntries(0).at(1).revision));
    else doc->undo();
    QCOMPARE(doc->comp().tracks[0].notes[0].pitch, first.tracks[0].notes[0].pitch);
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(!s.run()->requestInFlight(), 30000);
    QTest::qWait(1500);
    QCOMPARE(s.mock->requests.load(), 1);
    QVERIFY(s.run()->isPaused());
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("The version shown now may be of another song.")), qPrintable(s.run()->statusText()));
    QVERIFY(!s.run()->resumePaused());
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("Go back to that version with Undo, Redo or the history to go on")), qPrintable(s.run()->statusText()));
    if (restore) doc->undo();
    else doc->redo();
    QVERIFY2(s.run()->statusText().startsWith(QStringLiteral("Paused:")) && !s.run()->statusText().contains(QStringLiteral("may be of another song")),
             qPrintable(s.run()->statusText()));
    QVERIFY2(s.run()->resumePaused(), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 1);
}

// The run began on a version that may be of another song. A song that is opened after that is another one for sure.
void TestRunControlsStopSends::songOpenedOverAnOlderVersion() {
    QTemporaryDir d;
    Studio s(d);
    QVERIFY(s.newSession());
    Composition other = s.w->document()->comp();
    other.title = "Another song";
    other.tracks[0].notes[0].pitch += 2;
    QVERIFY(s.w->document()->loadSong(other, "Open project").ok());
    s.close();
    s.open();
    auto* doc = s.w->document();
    doc->undo();
    QVERIFY(!doc->sureOfSong(doc->shownSong()));
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    other.title = "A third song";
    other.tracks[0].notes[0].pitch += 2;
    QVERIFY(doc->loadSong(other, "Open project").ok());
    QVERIFY2(s.run()->statusText().contains(QStringLiteral("Another song or branch is open now, so the run was stopped.")), qPrintable(s.run()->statusText()));
    s.mock->released = true;
    ENDS(s);
    QCOMPARE(s.mock->requests.load(), 1);
    QCOMPARE(s.mock->cancels.load(), 1);
}

// The Resume button names the lock and the way out. The answers stay, and with the locks as before the run goes on.
void TestRunControlsStopSends::lockAfterTheRunStarted() {
    QTemporaryDir d;
    Studio s(d);
    s.paid = true;
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(2), sid) && s.holding());
    s.run()->cancel();
    s.mock->released = true;
    ENDS(s);
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    const auto rows = s.run()->proposalRows().size();
    const int kept = s.recorded(*sid);
    QCOMPARE(kept, 2);
    auto* doc = s.w->document();
    const auto lock = [&](bool on) { return doc->apply("lock", [on](Composition& c) { c.tracks[0].locked = on; return okStatus(); }); };
    QVERIFY(lock(true));
    s.controls();  // the panel is shown
    auto* resume = s.w->composerSession()->resumeButton();
    QTRY_VERIFY(resume->isEnabled());
    resume->click();
    QCOMPARE(s.run()->statusText(), QStringLiteral("The lock on %1 was added after this run started. Remove it to continue the run, or start a new run. "
                                                   "The answers you already have are kept. Nothing was sent.").arg(QString::fromStdString(doc->comp().tracks[0].name)));
    QCOMPARE(s.mock->requests.load(), 2);
    QCOMPARE(s.recorded(*sid), kept);
    QCOMPARE(s.run()->proposalRows().size(), rows);
    QVERIFY(lock(false));  // another version of the song with the same locks as at the start
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    QVERIFY(s.mock->requests.load() > 0);
    QCOMPARE(s.recorded(*sid), kept + s.mock->requests.load());
}

// MG-4740: region locks that cannot be read refuse every change, so no further request goes out. With a lock that can be read the run
// goes on, because a role may add tracks and bars.
void TestRunControlsStopSends::composeEndsDuringARun() {
    QTemporaryDir d;
    Studio s(d);
    const auto sid = s.newSession();
    QVERIFY(sid);
    const auto mayEnd = std::make_shared<std::atomic<bool>>(false);
    const int job = s.w->startComposeJob("Compose", [mayEnd](JobContext ctx) -> Result<Composition> {
        while (!*mayEnd && !ctx.cancel->load()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
        Composition made = mgtest::modeSong();
        made.title = "Composed";
        return made;
    });
    QVERIFY(s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    const std::string before = toJson(s.w->document()->comp()).dump();
    *mayEnd = true;
    QVERIFY(s.w->jobs()->waitFor(job, 20000));
    QTRY_COMPARE(s.w->keptSongJob(), std::optional<int>(job));
    QVERIFY2(s.w->keptSongReason().contains(QStringLiteral("an AI session is working on")), qPrintable(s.w->keptSongReason()));
    QCOMPARE(toJson(s.w->document()->comp()).dump(), before);
    QVERIFY(s.run()->isRunning());
    QCOMPARE(s.mock->cancels.load(), 0);
    s.mock->released = true;
    ENDS(s);
    QVERIFY2(!s.run()->statusText().contains(QStringLiteral("Another song or branch")), qPrintable(s.run()->statusText()));
    QVERIFY(s.mock->requests > 1);  // the run went on
    QVERIFY(s.w->useComposedSong().ok());
    QCOMPARE(s.w->document()->comp().title, std::string("Composed"));
}

void TestRunControlsStopSends::unreadableLocksStopTheNextRequest() {
    for (const bool readable : {true, false}) {
        QTemporaryDir d;
        Studio s(d);
        const auto sid = s.newSession();
        QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
        QVERIFY(s.w->document()->apply("lock", [readable](Composition& c) {
            if (readable) c.tracks[0].locked = true;
            else c.metadata[kRegionLocksKey] = "not a list of locks";
            return okStatus();
        }));
        s.mock->released = true;
        ENDS(s);
        qInfo("%d request(s): %s", s.mock->requests.load(), qPrintable(s.run()->statusText()));
        QCOMPARE(s.mock->requests.load() > 1, readable);
    }
}

const char* kResumePlan =
    "MGL 1\nCOMPOSITION \"Resume fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";

QStringList waitingIn(const Studio& s) {
    QStringList ids;
    for (const auto& r : s.run()->proposalRows())
        if (r.approvable) ids << r.id;
    ids.sort();
    return ids;
}

const std::string kNoAnswer = "This is no answer.";  // no role can use it, so each works offline

// A paid run that Save & close interrupts at its request number `request`.
void interruptAt(const QTemporaryDir& d, int request, std::optional<ws::SessionId>* sid, const std::string& text = R"({"commentary":"Checked the song."})",
                 const std::vector<std::string>& roles = {}) {
    Studio s(d);
    s.paid = true;
    s.onlyRoles = roles;
    s.plan = kResumePlan;
    *sid = s.newSession();
    QVERIFY(*sid && s.start(std::make_shared<CountingMock>(request, false, text), *sid) && s.holding());
    button(s.controls(), "sessionPause")->click();
    s.mock->released = true;
    QTRY_VERIFY_WITH_TIMEOUT(s.controls()->statusText().contains(QStringLiteral("Paused: nothing more is sent")) || !s.run()->isRunning(), 30000);
    QVERIFY2(s.run()->isRunning(), "the run ended instead of waiting");
    Presser letGo(QStringLiteral("Discard the answer"));  // MG-5293: closing asks about the answers that no role could use
    button(s.controls(), "sessionSaveClose")->click();
    QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 20000);
}

void TestRunControlsStopSends::resumedRunKeepsEarlierChanges_data() {
    QTest::addColumn<bool>("cancelled");
    QTest::addColumn<bool>("openedAgain");
    QTest::addColumn<bool>("approveGivenAgain");  // approve a change that the resumed run gave again, not an earlier one
    QTest::addColumn<bool>("anotherWithItsId");   // the first earlier change is another role's, with the same id
    QTest::addColumn<bool>("many");               // the song's record lists 64 changes, so the resumed run makes one more
    QTest::newRow("Cancel run") << true << false << false << false << false;
    QTest::newRow("Cancel run, a change given again is approved") << true << false << true << false << false;
    QTest::newRow("Cancel run, another change has the same id") << true << false << false << true << false;
    QTest::newRow("Cancel run, more than 64 changes") << true << false << false << true << true;
    QTest::newRow("Cancel run, then the studio is opened again") << true << true << false << false << false;
    QTest::newRow("Cancel run, more than 64 changes, then the studio is opened again") << true << true << false << true << true;
    QTest::newRow("the studio closes during the resumed run") << false << true << false << false << false;
    QTest::newRow("the resumed run finishes") << false << false << false << false << false;
}

// MG-5022: a run stored the changes of several roles and was interrupted. The resumed run ends after its first role. The other
// changes are still listed, each can be approved or rejected, and nothing is sent. A resumed run that finishes lists only its own.
void TestRunControlsStopSends::resumedRunKeepsEarlierChanges() {
    QFETCH(bool, cancelled);
    QFETCH(bool, openedAgain);
    QFETCH(bool, approveGivenAgain);
    QFETCH(bool, anotherWithItsId);
    QFETCH(bool, many);
    int whole = 0;
    QStringList rowsOfAWholeRun;
    const auto rows = [](const Studio& s) {
        QStringList ids;
        for (const auto& r : s.run()->proposalRows()) ids << r.id;
        return ids;
    };
    {
        QTemporaryDir d;
        Studio s(d);
        s.paid = true;
        s.plan = kResumePlan;
        const auto sid = s.newSession();
        QVERIFY(sid && s.start(std::make_shared<CountingMock>(), sid));
        ENDS(s);
        whole = s.mock->requests.load();
        rowsOfAWholeRun = rows(s);
    }
    const auto waiting = waitingIn;
    const auto inTheSong = [](const Studio& s) {  // what a reopened studio would list
        QStringList ids;
        const auto text = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        const auto rec = text ? ws::parseSessionRecord(text->toStdString()) : Result<ws::SessionRecord>::fail("none", "no record");
        if (rec.ok())
            for (const auto& p : rec.value().proposals)
                if (p.status == "staged" && p.candidateRevision) ids << QString::fromStdString(p.id);
        ids.sort();
        return ids;
    };
    const auto rejectOneApproveOne = [&waiting](const Studio& s) {
        const auto rowOf = [&s](const QString& id) {
            const auto rows = s.run()->proposalRows();
            return static_cast<int>(std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.id == id; }) - rows.begin());
        };
        const QStringList ids = waiting(s);
        const Composition song = s.w->document()->comp();
        QVERIFY2(s.run()->rejectRow(rowOf(ids[1])), qPrintable(s.run()->statusText()));
        QCOMPARE(waiting(s).size(), ids.size() - 1);
        QVERIFY2(s.run()->approveRow(rowOf(ids.back())), qPrintable(s.run()->statusText()));
        QVERIFY(toJson(s.w->document()->comp()).dump() != toJson(song).dump());
        QVERIFY(waiting(s).isEmpty());  // the others were made for the version before
    };
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, whole - 1, &sid);  // the last but one
    if (QTest::currentTestFailed()) return;
    QStringList before;
    std::atomic<bool> atSecond{false}, goOn{false};
    QString another;
    if (anotherWithItsId) {
        Studio s(d);
        const auto text = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        QVERIFY(text);
        auto rec = ws::parseSessionRecord(text->toStdString());
        QVERIFY(rec.ok());
        rec.value().proposals.front().role = "another_role";
        while (many && rec.value().proposals.size() < 64) {
            auto more = rec.value().proposals.back();
            more.id = "more-" + std::to_string(rec.value().proposals.size());
            more.role = "another_role";
            rec.value().proposals.push_back(more);
        }
        another = QString::fromStdString(rec.value().proposals.front().id);
        QVERIFY(s.w->document()->saveDraftOn(s.w->document()->activeBranchId(), QString::fromUtf8(ws::kSessionDraftKey),
                                             QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump())).ok());
    }
    {
        Studio s(d);
        s.paid = true;
        before = waiting(s);
        QVERIFY2(before.size() >= 3, qPrintable(before.join(QLatin1Char(' '))));
        std::string second;  // the role of the first change that the first role didn't make
        for (const auto& r : s.run()->proposalRows())
            if (second.empty() && r.role != s.run()->proposalRows().front().role) second = r.role.toStdString();
        QVERIFY(!second.empty());
        // The resumed run waits before that role: its thread asks here for the place of the role's answer. The window's thread asks
        // too, before the run starts (MG-4765), and must not wait.
        s.run()->setDurableLoopTaskResolver([&, second](ws::WorkspaceStore& store, std::string_view role) {
            if (role == second && QThread::currentThread() != qApp->thread()) {
                atSecond = true;
                for (int i = 0; i < 12000 && !goOn; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return orch::sessionRoleTask(*sid)(store, role);
        });
        const auto release = qScopeGuard([&] { goOn = true; });
        SessionControlsBar* bar = s.controls();
        QVERIFY(bar);
        s.mock = std::make_shared<CountingMock>();
        s.mock->paid = true;
        QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(atSecond.load(), 60000);
        if (anotherWithItsId) {
            before << another + QStringLiteral("-earlier");
            before.sort();
            if (many) QCOMPARE(before.size(), 65);
        }
        QCOMPARE(inTheSong(s), before);  // so a program that stops now loses none
        if (cancelled) {
            (void)pressCancel(bar);
            goOn = true;
            ENDS(s);
            QVERIFY(!s.run()->resumeInfo().available);
        } else if (!openedAgain) {
            goOn = true;
            ENDS(s);
            QVERIFY(s.run()->coordinator()->status() == orch::SessionStatus::Completed);
            QCOMPARE(s.mock->requests.load(), 1);  // the one that was never sent
            QCOMPARE(rows(s), rowsOfAWholeRun);
            return;
        } else {
            Presser stop(QStringLiteral("Stop"));
            auto later = std::async(std::launch::async, [&goOn] {  // the closing window has stopped the run by then
                std::this_thread::sleep_for(std::chrono::seconds(1));
                goOn = true;
            });
            s.w->close();
            QTRY_VERIFY_WITH_TIMEOUT(!s.w->isVisible(), 30000);
        }
        QCOMPARE(s.mock->requests.load(), 0);
        if (!openedAgain) {
            QCOMPARE(waiting(s), before);
            QVERIFY2(s.run()->statusText().contains(QStringLiteral("%1 change(s) await your approval").arg(before.size())), qPrintable(s.run()->statusText()));
            QCOMPARE(inTheSong(s), before);
            if (many) return;
            if (!approveGivenAgain) return rejectOneApproveOne(s);
            QVERIFY(s.run()->proposalRows().front().stage != QStringLiteral("stored"));
            QVERIFY2(s.run()->approveRow(0), qPrintable(s.run()->statusText()));
            for (const auto& r : s.run()->proposalRows()) QVERIFY2(!r.approvable || r.stage != QStringLiteral("stored"), qPrintable(r.id));
            return;
        }
    }
    Studio s(d);
    QCOMPARE(waiting(s), before);
    if (!many) rejectOneApproveOne(s);
}

// MG-5022: the model of the interrupted run can't be used at Resume. Nothing starts offline in its place: the rows, the song's record and
// the offer stay, also after closing and opening. Through the real button and the real consent window.
void TestRunControlsStopSends::resumeWithoutItsModelChangesNothing() {
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, 6, &sid);
    if (QTest::currentTestFailed()) return;
    QStringList before;
    for (const bool reachable : {true, false}) {
        Studio s(d);
        if (before.isEmpty()) before = waitingIn(s);
        QVERIFY(!before.isEmpty());
        QCOMPARE(waitingIn(s), before);
        const auto record = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        auto model = std::make_shared<CountingMock>();
        model->paid = true;
        s.run()->setProviderSupplier([&] {
            ComposerSessionService::ProviderAccess a;
            if (reachable) a.provider = model;
            else a.unavailable = QStringLiteral("no key");
            a.request.model = QStringLiteral("paid-model");
            a.request.destination = QStringLiteral("https://models.example");
            return a;
        });
        int questions = 0;
        QTimer escape;
        connect(&escape, &QTimer::timeout, this, [&questions] {
            QWidget* box = QApplication::activeModalWidget();
            if (!box) return;
            for (auto* b : box->findChildren<QPushButton*>())  // MG-4765 asks about the other model first
                if (b->text() == QStringLiteral("Go on with the chosen model")) return b->click();
            ++questions;
            QTest::keyClick(box, Qt::Key_Escape);
        });
        escape.start(50);
        auto* resume = s.w->findChild<QPushButton*>(QStringLiteral("sessionResumeRun"));
        QVERIFY(resume);
        resume->click();
        escape.stop();
        QCOMPARE(questions > 0, reachable);
        const QString said = s.run()->statusText();
        QVERIFY2(said.startsWith(QStringLiteral("Not resumed: ")) && said.contains(QStringLiteral(" can't be used now. The run is kept. Offline: ")), qPrintable(said));
        QVERIFY(!s.run()->isRunning());
        QCOMPARE(waitingIn(s), before);
        QCOMPARE(s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey)), record);
        QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
        QCOMPARE(model->requests.load(), 0);
    }
}

// MG-5022: a run with the lead composer can't go on, because the brief isn't kept. It isn't offered, so nobody is asked about it first.
void TestRunControlsStopSends::leadComposerRunIsNotOffered() {
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, 6, &sid);
    if (QTest::currentTestFailed()) return;
    const QString key = QStringLiteral("composer.resume");
    {
        Studio s(d);
        QVERIFY(s.run()->resumeInfo().available);
        const auto text = s.w->document()->draft(key);
        QVERIFY(text);
        auto rec = Json::parse(text->toStdString());
        QVERIFY(rec.ok());
        JsonArray roles = rec.value()["params"]["roles"].asArray();
        roles.insert(roles.begin(), Json(orch::kLeadComposerRole));
        rec.value()["params"]["roles"] = Json(roles);
        QVERIFY(s.w->document()->saveDraftOn(s.w->document()->activeBranchId(), key, QString::fromStdString(rec.value().dump())).ok());
    }
    Studio s(d);
    const auto before = waitingIn(s);
    QVERIFY(!s.run()->resumeInfo().available);
    QVERIFY2(s.run()->resumeInfo().reason.startsWith(QStringLiteral("the lead composer worked in this run")), qPrintable(s.run()->resumeInfo().reason));
    s.mock = std::make_shared<CountingMock>();
    QVERIFY(!s.run()->resumeRun(s.mock));
    QCOMPARE(waitingIn(s), before);
    QCOMPARE(s.mock->requests.load(), 0);
}

namespace {
struct WholeRun {
    int requests = 0;
    std::vector<orch::RoleOutcome> outcomes;
    std::vector<orch::SessionProposal> changes;
};
void runWhole(WholeRun* out, const std::string& text, const std::vector<std::string>& roles = {}) {
    QTemporaryDir d;
    Studio s(d);
    s.onlyRoles = roles;
    s.paid = true;
    s.plan = kResumePlan;
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(0, false, text), sid));
    ENDS(s);
    out->requests = s.mock->requests.load();
    out->outcomes = s.run()->coordinator()->roleOutcomes();
    out->changes = s.run()->coordinator()->proposals();
    QVERIFY(!out->changes.empty());
}
// Changes the song's record of the run, as an older or another run would have left it.
void editRecord(const QTemporaryDir& d, const std::function<void(ws::SessionRecord&)>& edit) {
    Studio s(d);
    const auto text = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
    QVERIFY(text);
    auto rec = ws::parseSessionRecord(text->toStdString());
    QVERIFY(rec.ok());
    edit(rec.value());
    QVERIFY(s.w->document()->saveDraftOn(s.w->document()->activeBranchId(), QString::fromUtf8(ws::kSessionDraftKey),
                                         QString::fromStdString(ws::sessionRecordToJson(rec.value()).dump())).ok());
}
// Gives the change another change's music, as if the AI had written it.
bool otherMusic(ws::SessionRecord& rec, ws::SessionProposalRecord& p) {
    for (const auto& o : rec.proposals)
        if (o.candidateHash != p.candidateHash) {
            p.candidateRevision = o.candidateRevision;
            p.candidateHash = o.candidateHash;
            p.candidateBranch = o.candidateBranch;
            return true;
        }
    return false;
}
}  // namespace

void TestRunControlsStopSends::aKeptChangeIsKnownAfterAStop_data() {
    QTest::addColumn<bool>("approve");
    QTest::newRow("approved") << true;
    QTest::newRow("rejected") << false;
}

// MG-2901: a change of the interrupted run that the resumed run didn't make again (stage "stored") is decided, and the program stops
// before the session's state is saved. The song opened again knows the decision and takes no second one.
void TestRunControlsStopSends::aKeptChangeIsKnownAfterAStop() {
    QFETCH(bool, approve);
    WholeRun whole;
    runWhole(&whole, R"({"commentary":"Checked the song."})");
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, whole.requests - 1, &sid);  // the last but one
    if (QTest::currentTestFailed()) return;
    const auto rowOf = [](const Studio& s, const QString& id) {
        const auto rows = s.run()->proposalRows();
        return static_cast<int>(std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.id == id; }) - rows.begin());
    };
    QString id;
    QStringList before;
    std::atomic<bool> atSecond{false}, goOn{false};
    {
        Studio s(d);
        s.paid = true;
        std::string second;  // the role of the first change that the first role didn't make
        for (const auto& r : s.run()->proposalRows())
            if (second.empty() && r.role != s.run()->proposalRows().front().role) second = r.role.toStdString();
        QVERIFY(!second.empty());
        s.run()->setDurableLoopTaskResolver([&, second](ws::WorkspaceStore& store, std::string_view role) {  // as in resumedRunKeepsEarlierChanges
            if (role == second && QThread::currentThread() != qApp->thread()) {
                atSecond = true;
                for (int i = 0; i < 12000 && !goOn; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return orch::sessionRoleTask(*sid)(store, role);
        });
        const auto release = qScopeGuard([&] { goOn = true; });
        SessionControlsBar* bar = s.controls();
        QVERIFY(bar);
        s.mock = std::make_shared<CountingMock>();
        s.mock->paid = true;
        QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(atSecond.load(), 60000);
        (void)pressCancel(bar);
        goOn = true;
        ENDS(s);
        for (const auto& r : s.run()->proposalRows())
            if (r.approvable && r.stage == QStringLiteral("stored")) id = r.id;
        QVERIFY2(!id.isEmpty(), "no change is kept from the interrupted run alone");
        before = waitingIn(s);
        const QString version = s.w->document()->revisionToken();
        QVERIFY(OtherProgram(s.song).run(QStringLiteral("CREATE TRIGGER mg2901 BEFORE INSERT ON checkpoints BEGIN SELECT RAISE(ABORT, 'full'); END")));
        const int row = rowOf(s, id);
        QVERIFY2(approve ? s.run()->approveRow(row) : s.run()->rejectRow(row), qPrintable(s.run()->statusText()));
        QCOMPARE(s.w->document()->revisionToken() != version, approve);
        QCOMPARE(s.mock->requests.load(), 0);
        QVERIFY2(s.run()->statusText().contains(QStringLiteral("but the decision could not be saved")), qPrintable(s.run()->statusText()));  // the plant works
    }
    QVERIFY(OtherProgram(d.filePath("song.mgworkspace")).run(QStringLiteral("DROP TRIGGER mg2901")));
    Studio s(d);
    const int row = rowOf(s, id);
    QVERIFY(row < static_cast<int>(s.run()->proposalRows().size()));
    QCOMPARE(s.run()->proposalRows()[static_cast<std::size_t>(row)].status, approve ? QStringLiteral("applied") : QStringLiteral("rejected"));
    before.removeAll(id);
    QCOMPARE(waitingIn(s), approve ? QStringList() : before);
    QVERIFY(!s.run()->approveRow(row));
    QVERIFY(!s.run()->rejectRow(row));
}

// MG-5022: the change made from the last answer could not be stored, so the run ended. It can be resumed. Resume saves the change first; while
// that fails nothing starts and nobody is asked to pay again.
void TestRunControlsStopSends::changesOnlyInMemoryAreSavedFirst() {
    WholeRun whole;
    runWhole(&whole, R"({"commentary":"Checked the song."})");
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    Studio s(d);
    s.paid = true;
    s.plan = kResumePlan;
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(1), sid) && s.holding());
    const QString full = QStringLiteral(" BEGIN SELECT RAISE(ABORT, 'full'); END");
    {
        OtherProgram other(s.song);
        QVERIFY(other.run("CREATE TRIGGER mg5022b BEFORE INSERT ON branches WHEN NEW.name LIKE 'session/%'" + full));
    }
    s.mock->released = true;
    ENDS(s);
    QVERIFY2(s.run()->unsavedAnswers() > 0, qPrintable(s.run()->statusText()));
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    int asked = 0;
    s.run()->setLoopDecisionPrompter([&asked](const ComposerSessionService::LoopDecision&) {
        ++asked;
        return ComposerSessionService::LoopChoice::Cancel;
    });
    auto again = std::make_shared<CountingMock>();
    again->paid = true;
    const int sent = s.mock->requests.load();
    const int unsaved = s.run()->unsavedAnswers();
    const auto listed = s.run()->proposalRows().size();
    QStringList before;
    for (const auto& r : s.run()->proposalRows()) before << r.id;
    QVERIFY(!s.run()->resumeRun(again));
    QVERIFY2(s.run()->statusText().startsWith(QStringLiteral("Not resumed: %1 change").arg(unsaved)), qPrintable(s.run()->statusText()));
    QCOMPARE(asked, 0);
    QCOMPARE(s.run()->unsavedAnswers(), unsaved);
    QCOMPARE(s.run()->proposalRows().size(), listed);
    QVERIFY(OtherProgram(s.song).run("DROP TRIGGER mg5022b"));
    QVERIFY2(s.run()->resumeRun(again), qPrintable(s.run()->statusText()));  // saved now
    QCOMPARE(s.run()->unsavedAnswers(), 0);
    ENDS(s);
    QCOMPARE(asked, 0);
    QCOMPARE(again->requests.load(), whole.requests - sent);  // the saved answer was not paid for again
    const QStringList after = waitingIn(s);
    for (const QString& id : before) QVERIFY2(after.contains(id), qPrintable(id));
}

// MG-2900: a run that ended early has its changes in the song, and one rejection that the song did not take. That rejection is no
// unsaved change: Resume goes on, and the rejection waits. While another program holds the song a paid run can't start at all; what is
// said then doesn't speak of unsaved changes.
void TestRunControlsStopSends::unstoredRejectionRefusesNoResume_data() {
    QTest::addColumn<bool>("held");
    QTest::newRow("the song refuses only the rejection") << false;
    QTest::newRow("another program holds the song") << true;
}
void TestRunControlsStopSends::unstoredRejectionRefusesNoResume() {
    QFETCH(bool, held);
    WholeRun whole;
    runWhole(&whole, R"({"commentary":"Checked the song."})");
    if (QTest::currentTestFailed()) return;
    // The run ends at the last role whose change can't be stored while requests are still to come: Resume then has something to send.
    int hold = 0, calls = 0;
    std::ptrdiff_t changes = 0, made = 0;
    for (const auto& o : whole.outcomes) {
        calls += o.calls;
        const auto own = std::count_if(whole.changes.begin(), whole.changes.end(), [&o](const auto& c) { return c.role == o.role; });
        changes += own;
        if (own == 0 || o.calls == 0 || calls >= whole.requests) continue;
        hold = calls;
        made = changes;
    }
    QVERIFY2(hold > 0 && made >= 2, "no role with a change before the last request, or no second change");
    QTemporaryDir d;
    Studio s(d);
    s.paid = true;
    s.plan = kResumePlan;
    const auto sid = s.newSession();
    QVERIFY(sid && s.start(std::make_shared<CountingMock>(hold), sid) && s.holding());
    const QString full = QStringLiteral(" BEGIN SELECT RAISE(ABORT, 'full'); END");
    QVERIFY(OtherProgram(s.song).run("CREATE TRIGGER mg2900a BEFORE INSERT ON branches WHEN NEW.name LIKE 'session/%'" + full));
    s.mock->released = true;
    ENDS(s);
    QVERIFY2(s.mock->requests.load() < whole.requests, "the run went on to its last request, so Resume has nothing to send");
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    QVERIFY(OtherProgram(s.song).run("DROP TRIGGER mg2900a"));
    QVERIFY2(s.run()->saveUnsavedAnswers(), qPrintable(s.run()->statusText()));
    QVERIFY(OtherProgram(s.song).run("CREATE TRIGGER mg2900b BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected'" + full));
    const auto rows = s.run()->proposalRows();
    const auto open = std::find_if(rows.begin(), rows.end(), [](const auto& r) { return r.approvable; });
    QVERIFY(open != rows.end());
    QVERIFY(s.run()->rejectRow(static_cast<int>(open - rows.begin())));
    QCOMPARE(s.run()->unstoredRejections(), 1);
    QCOMPARE(s.run()->unsavedAnswers(), 0);
    QVERIFY2(!waitingIn(s).isEmpty(), "nothing else waits, so nothing could be counted");
    auto again = std::make_shared<CountingMock>();
    again->paid = true;
    if (held) {
        OtherProgram other(s.song);
        QVERIFY(other.run(QStringLiteral("BEGIN IMMEDIATE")));
        QVERIFY(!s.run()->resumeRun(again));
        QVERIFY2(!s.run()->statusText().contains(QStringLiteral("last AI answer")), qPrintable(s.run()->statusText()));
        QVERIFY(other.run(QStringLiteral("ROLLBACK")));
        QCOMPARE(again->requests.load(), 0);
    } else {
        QVERIFY2(s.run()->resumeRun(again), qPrintable(s.run()->statusText()));
        ENDS(s);
        QVERIFY(again->requests.load() > 0);
    }
    QCOMPARE(s.run()->unstoredRejections(), 1);
    s.mock = again;
}

void TestRunControlsStopSends::offlineWorkDoesNotReplaceAnEarlierChange_data() {
    QTest::addColumn<bool>("noCallsLeft");
    QTest::newRow("no usable answer") << false;
    QTest::newRow("no calls left") << true;
}

// MG-5022: the role's AI answer can't be used. So the resumed run does its work offline, with the same words but other music, and the
// earlier change stays beside it, also when the run finishes. With no calls left the run stops there, and all earlier changes stay.
void TestRunControlsStopSends::offlineWorkDoesNotReplaceAnEarlierChange() {
    QFETCH(bool, noCallsLeft);
    const std::string text = noCallsLeft ? R"({"commentary":"Checked the song."})" : kNoAnswer;
    WholeRun whole;
    runWhole(&whole, text);
    if (QTest::currentTestFailed()) return;
    std::set<std::string> offline;  // the roles that work offline in the resumed run
    int asked = 0;
    for (const auto& o : whole.outcomes) {
        if (noCallsLeft ? o.calls > 0 && asked > 0 : o.fallback) offline.insert(o.role);
        asked += o.calls;
    }
    if (noCallsLeft) offline.erase(whole.outcomes.front().role);  // it may have a second turn
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, whole.requests, &sid, text);
    if (QTest::currentTestFailed()) return;
    std::string id;
    qsizetype given = 0;
    editRecord(d, [&](ws::SessionRecord& rec) {
        given = static_cast<qsizetype>(rec.proposals.size());
        for (auto& p : rec.proposals)
            if (id.empty() && offline.count(p.role) && otherMusic(rec, p)) id = p.id;
    });
    if (QTest::currentTestFailed()) return;
    QVERIFY2(!id.empty(), "no change of a role that worked offline");
    if (noCallsLeft) {  // the first role's request uses the only call
        Studio s(d);
        auto* doc = s.w->document();
        const QString key = QStringLiteral("composer.resume");
        QVERIFY(doc->draft(key));
        auto run = Json::parse(doc->draft(key)->toStdString());
        QVERIFY(run.ok());
        run.value()["params"]["provider_calls"] = 1;
        QVERIFY(doc->saveDraftOn(doc->activeBranchId(), key, QString::fromStdString(run.value().dump())).ok());
    }
    Studio s(d);
    s.mock = std::make_shared<CountingMock>(0, false, text);
    s.mock->paid = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    const QStringList ids = waitingIn(s);
    if (noCallsLeft) {  // MG-4765 (FR-018): the run stops by name instead of working offline
        const QString said = s.run()->statusText();
        QVERIFY2(said.startsWith(QStringLiteral("Stopped at ")) && said.contains(QStringLiteral(": this run has no calls left.")), qPrintable(said));
        QCOMPARE(ids.size(), given);
        QVERIFY2(ids.contains(QString::fromStdString(id)), qPrintable(ids.join(QLatin1Char(' '))));
        return;
    }
    QVERIFY2(s.run()->coordinator()->status() == orch::SessionStatus::Completed, qPrintable(s.run()->statusText()));
    QVERIFY2(ids.contains(QString::fromStdString(id)) && ids.contains(QString::fromStdString(id + "-earlier")), qPrintable(ids.join(QLatin1Char(' '))));
    QCOMPARE(ids.size(), given + 1);  // the others were given again with the same music
}

void TestRunControlsStopSends::earlierChangesStayWhenStoringFails_data() {
    QTest::addColumn<bool>("sameWords");
    QTest::newRow("another role's changes") << false;
    QTest::newRow("the same role and words, other music") << true;
}

// MG-5022: an answer with two changes whose first can't be stored. The earlier changes with their ids stay listed, both.
void TestRunControlsStopSends::earlierChangesStayWhenStoringFails() {
    QFETCH(bool, sameWords);
    WholeRun whole;
    const std::vector<std::string> roles = {"music_theorist", "independent_critic", "revision_specialist"};  // the last makes two changes
    runWhole(&whole, R"({"commentary":"Checked the song."})", roles);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(whole.changes.size(), std::size_t{3});
    const std::string first = whole.changes[1].id, second = whole.changes[2].id;
    QVERIFY(whole.changes[1].role == roles[2] && whole.changes[2].role == roles[2]);
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, whole.requests, &sid, R"({"commentary":"Checked the song."})", roles);
    if (QTest::currentTestFailed()) return;
    bool changed = false;
    editRecord(d, [&](ws::SessionRecord& rec) {  // as if the earlier run had made both, with the first change's music
        if (rec.proposals.size() != 1) return;
        for (std::size_t i : {std::size_t{1}, std::size_t{2}}) {
            auto p = rec.proposals.front();
            p.id = whole.changes[i].id;
            p.role = sameWords ? whole.changes[i].role : "another_role";
            p.summary = whole.changes[i].summary;
            rec.proposals.push_back(std::move(p));
        }
        changed = true;
    });
    if (QTest::currentTestFailed()) return;
    QVERIFY2(changed, "the stored changes could not be altered");
    Studio s(d);
    QVERIFY(OtherProgram(s.song).run("CREATE TRIGGER mg5022 BEFORE INSERT ON revisions BEGIN SELECT RAISE(ABORT, 'full'); END"));
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    ENDS(s);
    const QStringList ids = waitingIn(s);
    for (const auto& id : {first, second})
        QVERIFY2(ids.contains(QString::fromStdString(id + "-earlier")), qPrintable(QString::fromStdString(id) + ": " + ids.join(QLatin1Char(' '))));
    QVERIFY(OtherProgram(s.song).run("DROP TRIGGER mg5022"));
}

void TestRunControlsStopSends::approvedChangeStaysUntilGivenAgain_data() {
    QTest::addColumn<bool>("cancelled");
    QTest::addColumn<bool>("atItsRole");  // the run waits when the change's role starts, else when the first role does
    QTest::newRow("cancelled before its role") << true << false;
    QTest::newRow("cancelled while its role starts") << true << true;
    QTest::newRow("the resumed run finishes") << false << true;
}

// MG-5022: a change is approved before the resume, so Resume isn't offered. After Undo it is offered again. The change stays listed as
// approved, in the song's record too, until the resumed run gives it again: then it is open like every change of a run. A role that has
// started when Cancel is pressed still gives its change again when its answer is stored: nothing is sent for it.
void TestRunControlsStopSends::approvedChangeStaysUntilGivenAgain() {
    QFETCH(bool, cancelled);
    QFETCH(bool, atItsRole);
    WholeRun whole;
    runWhole(&whole, R"({"commentary":"Checked the song."})");
    if (QTest::currentTestFailed()) return;
    QTemporaryDir d;
    std::optional<ws::SessionId> sid;
    interruptAt(d, whole.requests - 1, &sid);
    if (QTest::currentTestFailed()) return;
    std::atomic<bool> atRole{false}, goOn{false};
    Studio s(d);
    s.paid = true;
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    const auto listed = s.run()->proposalRows();
    int row = 0;  // the first change that the first role didn't make
    while (row < int(listed.size()) && (listed[std::size_t(row)].role == listed.front().role || !listed[std::size_t(row)].approvable)) ++row;
    QVERIFY(row < int(listed.size()));
    const QString id = listed[std::size_t(row)].id;
    const std::string role = listed[std::size_t(row)].role.toStdString();
    const auto statusOf = [&] {  // empty unless there is one row for it
        QStringList found;
        for (const auto& r : s.run()->proposalRows())
            if (r.id == id) found << r.status;
        return found.size() == 1 ? found.front() : QString();
    };
    const auto statusInTheSong = [&] {
        const auto text = s.w->document()->draft(QString::fromUtf8(ws::kSessionDraftKey));
        const auto rec = text ? ws::parseSessionRecord(text->toStdString()) : Result<ws::SessionRecord>::fail("none", "no record");
        if (rec.ok())
            for (const auto& p : rec.value().proposals)
                if (p.id == id.toStdString()) return QString::fromStdString(p.status);
        return QString();
    };
    const std::string song = toJson(s.w->document()->comp()).dump();
    QVERIFY2(s.run()->approveRow(row), qPrintable(s.run()->statusText()));
    const std::string approved = toJson(s.w->document()->comp()).dump();
    QVERIFY(approved != song);
    const auto info = s.run()->resumeInfo();
    QVERIFY2(!info.available && info.reason.startsWith(QStringLiteral("the song changed since the run started; go back to that version with Undo or the history")),
             qPrintable(info.reason));

    s.w->document()->undo();
    QCOMPARE(toJson(s.w->document()->comp()).dump(), song);
    QVERIFY2(s.run()->resumeInfo().available, qPrintable(s.run()->resumeInfo().reason));
    QCOMPARE(statusOf(), QStringLiteral("applied"));

    s.run()->setDurableLoopTaskResolver([&, role](ws::WorkspaceStore& store, std::string_view asked) {  // as in resumedRunKeepsEarlierChanges
        if (!atRole && (asked == role) == atItsRole && QThread::currentThread() != qApp->thread()) {
            atRole = true;
            for (int i = 0; i < 12000 && !goOn; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return orch::sessionRoleTask(*sid)(store, asked);
    });
    const auto release = qScopeGuard([&] { goOn = true; });
    s.mock = std::make_shared<CountingMock>();
    s.mock->paid = true;
    QVERIFY2(s.run()->resumeRun(s.mock), qPrintable(s.run()->statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(atRole.load(), 60000);
    QCOMPARE(statusInTheSong(), QStringLiteral("applied"));
    if (cancelled) (void)pressCancel(s.controls());
    goOn = true;
    ENDS(s);
    if (cancelled) QCOMPARE(s.mock->requests.load(), 0);
    if (cancelled && atItsRole) {
        QCOMPARE(statusOf(), QStringLiteral("staged"));
        QCOMPARE(statusInTheSong(), QStringLiteral("staged"));
        const auto rows = s.run()->proposalRows();
        const auto again = std::find_if(rows.begin(), rows.end(), [&](const auto& r) { return r.id == id; });
        QVERIFY2(s.run()->approveRow(int(again - rows.begin())), qPrintable(s.run()->statusText()));
        QCOMPARE(toJson(s.w->document()->comp()).dump(), approved);  // in the song once
        return;
    }
    if (cancelled) {
        QCOMPARE(statusOf(), QStringLiteral("applied"));
        QCOMPARE(statusInTheSong(), QStringLiteral("applied"));
        QVERIFY(!waitingIn(s).contains(id));
        return;
    }
    QVERIFY(s.run()->coordinator()->status() == orch::SessionStatus::Completed);
    QString inAWholeRun;
    for (const auto& p : whole.changes)
        if (p.id == id.toStdString()) inAWholeRun = QString::fromStdString(orch::proposalStatusName(p.status));
    QVERIFY(!inAWholeRun.isEmpty());
    QCOMPARE(statusOf(), inAWholeRun);
    QVERIFY(waitingIn(s).contains(id));
}

MG_QTEST_MAIN(test_run_controls_stop_sends, TestRunControlsStopSends)
#include "test_run_controls_stop_sends.moc"
