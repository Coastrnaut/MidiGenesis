// MG-4405: "Save & close" in Run controls closes the studio, and the record of a normal close is written only when the window has
// closed. The person's way: the studio window offscreen, the Run controls tab, the button, the closing question, the start screen.
//   - closesTheStudio: with a run in progress, and with a cancelled run, the window closes; the next start asks nothing, the run
//     waits for Resume and the last edit is there.
//   - staysOpen: the song can't store the closing; the person goes back at the question. Run controls say that the studio stayed
//     open, the song holds no normal close, and after a stop the typed plan text is offered back.
//   - notSaved: another program holds the song, so not even the pause can be stored: the window stays open and the reason is shown.
// MG-4387: what was typed (brief, provider, plan text) is still there when the studio stops after Pause or Save & close
// (specs/4387-mg-4387-drafts-survive-a-stop-after-pause). "Stops" means that the window goes away without its close.
//   - pausedThenStopped, pausedOtherBranchAndBack, pausedLate, pausedThenSaveClose, typedJustBefore, typedNotStored, pausedThenClosed,
//     nothingSent.
// No model and no network.
#include "mg_test_main.h"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/pause_resume.h"
#include "midigenesis/orchestration/session_controls.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "session_controls_bar.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

// Another program's connection to the song file.
class OtherProgram {
public:
    explicit OtherProgram(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4405_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~OtherProgram() {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4405_other"));
    }
    bool run(const QString& sql) { return open_ && QSqlQuery(db_).exec(sql); }

private:
    QSqlDatabase db_;
    bool open_ = false;
};

// A message box shows no title on macOS (Qt leaves it empty there).
QString shownTitle(const QString& title) {
#ifdef Q_OS_MACOS
    Q_UNUSED(title);
    return {};
#else
    return title;
#endif
}

// Presses the button that starts with `press` in every question of the studio and remembers the titles.
struct Presser {
    QStringList titles;
    QString press;
    QMessageBox* last = nullptr;
    QTimer timer;
    explicit Presser(const QString& button) : press(button) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last) return;
            last = box;
            titles << box->windowTitle();
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')).startsWith(press)) return b->click();
            QTest::keyClick(box, Qt::Key_Escape);
        });
        timer.start();
    }
};

// A scripted stand-in for an AI connection that counts how often it is asked.
struct CountingStandIn final : ai::ModelProvider {
    int calls = 0;
    std::string name() const override { return "counting-stand-in"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++calls;
        ai::StructuredResponse r;
        r.isMock = true;
        r.failure = ai::makeFailure(ai::FailureKind::Network, "mock.unexpected", "no request expected");
        return r;
    }
};

const QString kBriefKey = QString::fromLatin1(composer::kBriefDraftKey), kProviderKey = QString::fromLatin1(composer::kProviderDraftKey);
QString providerText() { return QString::fromStdString(composer::providerChoiceText(ai::ProfileReference{})); }
// Refuses checkpoints with this reason until it is dropped.
QString refuse(const char* reason) {
    return QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON checkpoints WHEN NEW.reason = '%1' BEGIN SELECT RAISE(ABORT, 'no space left'); END")
        .arg(QLatin1String(reason));
}

}  // namespace

class TestSaveAndCloseCloses : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void closesTheStudio_data();
    void closesTheStudio();
    void staysOpen_data();
    void staysOpen();
    void notSaved();
    void pausedThenStopped();
    void pausedOtherBranchAndBack();
    void pausedLate();
    void pausedThenSaveClose();
    void typedJustBefore();
    void typedNotStored();
    void pausedThenClosed();
    void nothingSent();

private:
    // MG-4387
    SessionControlsBar* openWithRun();
    void typeBrief(const QString& text);  // in the Brief tab, and the provider choice as the New song wizard keeps it
    bool stored() { return QTest::qWaitFor([this] { return !w_->document()->checkpointView()->dirty; }, 15000); }  // by the timer (every 2 s here)
    void pause(SessionControlsBar* bar) { bar->findChild<QPushButton*>(QStringLiteral("sessionPause"))->click(); }
    QStringList stopAndOpenAgain();  // the titles of the questions, answered with Recover
    // The song's drafts are read; what the Brief tab shows is MG-4942's.
    bool briefHas(const QString& text) const { return w_->document()->draft(kBriefKey).value_or(QString()).contains(text); }

    void songWithRun(bool started = true);
    void cancelRun(SessionControlsBar* bar);  // Cancel run, and Yes
    void openSong();          // start screen > the song in the recent list > Open
    SessionControlsBar* runControls();  // the Run controls tab of the composer panel
    QString newestRecord();   // the reason of the newest checkpoint on main, read by a second connection
    // What the record of the run holds under the key: the newest stage checkpoint with a draft on main that names the newest version. A record
    // without the text hides nothing, so the text that comes back at the next opening doesn't show whether Pause or "Save & close" kept it.
    QString keptByTheRun(const QString& key);
    void press(SessionControlsBar* bar) { bar->findChild<QPushButton*>(QStringLiteral("sessionSaveClose"))->click(); }

    std::unique_ptr<QTemporaryDir> dir_;
    std::unique_ptr<MainWindow> w_;
    QString song_;
    ws::SessionId session_;
};

void TestSaveAndCloseCloses::init() {
    dir_ = std::make_unique<QTemporaryDir>();
    song_ = dir_->filePath("song.mgworkspace");
}

void TestSaveAndCloseCloses::cleanup() { w_.reset(); }

void TestSaveAndCloseCloses::songWithRun(bool started) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song_).ok());
    QVERIFY(doc.setComposition(mgtest::modeSong(), "seed"));
    ws::WorkspaceService& song = *doc.workspaceService();
    orch::SessionService sessions(song.store());
    auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
    QVERIFY(sid.ok());
    session_ = sid.value();
    orch::GuidedMode guided(song, sessions);
    QVERIFY(guided.decidePlan(session_, orch::DecisionChoice::Approve, orch::TaskActor::user(), "ok").ok());
    ws::RequestJournal journal(song.store());
    orch::SessionControls controls(song, sessions, journal);
    if (started) QVERIFY(controls.start(session_, orch::TaskActor::user()).ok());
    QVERIFY(doc.shutdown({}, nullptr, true).ok());  // a normal close, so the next start has nothing to ask
}

void TestSaveAndCloseCloses::openSong() {
    MainWindow::Options o;
    o.settingsFile = dir_->filePath("settings.ini");
    o.journalPath = dir_->filePath("recovery.mgj");
    o.libraryPath = dir_->filePath("library.sqlite");
    o.extensionDir = dir_->filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.checkpointIntervalMs = 2000;
    o.workspaceRecoveryPrompt = true;  // as the installed studio has it
    {
        QSettings recent(dir_->filePath("settings.recent.ini"), QSettings::IniFormat);
        shell::RecentSongs list;
        list.add(song_.toStdString());
        recent.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
    }
    w_ = std::make_unique<MainWindow>(o);
    w_->show();
    w_->findChild<QAction*>("actionStartScreen")->trigger();
    StartScreenDialog* start = w_->studioShell()->startScreen();
    QVERIFY(start && start->recentList()->count() == 1);
    start->recentList()->setCurrentRow(0);
    start->openRecentButton()->click();
    QVERIFY(w_->document()->attached());
}

SessionControlsBar* TestSaveAndCloseCloses::runControls() {
    auto* dock = w_->findChild<QDockWidget*>(QStringLiteral("dockComposer"));
    auto* tabs = dock ? dock->findChild<QTabWidget*>(QStringLiteral("composerTabs")) : nullptr;
    if (!tabs) return nullptr;
    dock->show();
    dock->raise();
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("run_controls")) tabs->setCurrentIndex(i);
    (void)QTest::qWaitFor([&] { return w_->findChild<SessionControlsBar*>() != nullptr; }, 5000);
    return w_->findChild<SessionControlsBar*>();
}

QString TestSaveAndCloseCloses::newestRecord() {
    auto store = ws::SqliteWorkspaceStore::open(QDir(song_).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
    if (!store.ok()) return QStringLiteral("unreadable");
    auto song = ws::WorkspaceService::open(*store.value());
    if (!song.ok()) return QStringLiteral("unreadable");
    const auto last = song.value().latestCheckpoint("main");
    if (!last.ok() || !last.value()) return QStringLiteral("none");
    return QString::fromStdString(std::string(ws::checkpointReasonName(last.value()->record.reason)));
}

QString TestSaveAndCloseCloses::keptByTheRun(const QString& key) {
    auto store = ws::SqliteWorkspaceStore::open(QDir(song_).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
    if (!store.ok()) return QStringLiteral("unreadable");
    auto song = ws::WorkspaceService::open(*store.value());
    if (!song.ok()) return QStringLiteral("unreadable");
    const auto head = song.value().snapshot("main");
    const auto records = song.value().draftCheckpoints("main", 100);
    if (!head.ok() || !records.ok()) return QStringLiteral("unreadable");
    for (const auto& r : records.value()) {
        if (r.reason != ws::CheckpointReason::Stage || !(r.revision == head->revision.id)) continue;
        const auto text = song.value().draftOf(r);
        const auto drafts = text.ok() ? ws::DraftBundle::parse(text.value()) : Result<ws::DraftBundle>(text.error());
        return QString::fromStdString(drafts.ok() ? drafts->get(key.toStdString()).value_or("no text") : std::string("unreadable"));
    }
    return QStringLiteral("no record");
}

void TestSaveAndCloseCloses::closesTheStudio_data() {
    QTest::addColumn<bool>("started");
    QTest::addColumn<bool>("cancelled");
    QTest::addColumn<int>("presses");
    QTest::newRow("run in progress") << true << false << 1;
    QTest::newRow("cancelled run") << true << true << 1;
    QTest::newRow("run not started") << false << false << 1;
    QTest::newRow("pressed twice") << true << false << 2;
}

void TestSaveAndCloseCloses::cancelRun(SessionControlsBar* bar) {
    Presser yes(QStringLiteral("Yes"));
    bar->findChild<QPushButton*>(QStringLiteral("sessionCancel"))->click();
    QCOMPARE(yes.titles, QStringList(shownTitle(QStringLiteral("Cancel run"))));
    QVERIFY(bar->lastState()->status == ws::SessionStatus::Cancelled);
}

void TestSaveAndCloseCloses::closesTheStudio() {
    QFETCH(bool, started);
    QFETCH(bool, cancelled);
    QFETCH(int, presses);
    songWithRun(started);
    if (QTest::currentTestFailed()) return;
    Presser questions(QStringLiteral("Open read-only"));
    openSong();
    if (QTest::currentTestFailed()) return;
    SessionControlsBar* bar = runControls();
    QVERIFY(bar && bar->lastState());
    if (cancelled) {
        questions.timer.stop();
        cancelRun(bar);
        if (QTest::currentTestFailed()) return;
        questions.timer.start();
    }
    QVERIFY(w_->document()->apply("edit", [](Composition& c) {
        c.title = "Edited right before";
        return okStatus();
    }));
    for (int i = 0; i < presses; ++i) press(bar);
    QTRY_VERIFY_WITH_TIMEOUT(!w_->isVisible(), 10000);
    w_.reset();
    QCOMPARE(newestRecord(), QStringLiteral("close"));

    openSong();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(questions.titles, QStringList());  // neither at the closing nor at the next start
    QCOMPARE(QString::fromStdString(w_->document()->comp().title), QStringLiteral("Edited right before"));
    if (cancelled || !started) return;
    bar = runControls();
    QVERIFY(bar && bar->lastState());
    QVERIFY(bar->findChild<QPushButton*>(QStringLiteral("sessionResume"))->isEnabled());
    QVERIFY(bar->lastState()->status == ws::SessionStatus::Paused);
}

void TestSaveAndCloseCloses::staysOpen_data() {
    QTest::addColumn<bool>("cancelled");
    QTest::newRow("run in progress") << false;
    QTest::newRow("cancelled run") << true;
}

void TestSaveAndCloseCloses::staysOpen() {
    QFETCH(bool, cancelled);
    songWithRun();
    if (QTest::currentTestFailed()) return;
    openSong();
    if (QTest::currentTestFailed()) return;
    SessionControlsBar* bar = runControls();
    QVERIFY(bar && bar->lastState());
    if (cancelled) cancelRun(bar);
    if (QTest::currentTestFailed()) return;
    QPlainTextEdit* text = w_->mglEditor()->textEdit();
    text->selectAll();
    QTest::keyClicks(text, QStringLiteral("MGL 1 typed before the press"));
    // the periodic checkpoint keeps what was typed (every 2 s here)
    QTRY_VERIFY_WITH_TIMEOUT(w_->document()->checkpointView() && !w_->document()->checkpointView()->dirty, 15000);
    {
        OtherProgram fault(song_);
        QVERIFY(fault.run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON checkpoints WHEN NEW.reason = 'close' "
                                         "BEGIN SELECT RAISE(ABORT, 'no space left'); END")));
        Presser goBack(QStringLiteral("Cancel"));
        press(bar);
        QTRY_VERIFY_WITH_TIMEOUT(!goBack.titles.isEmpty(), 10000);
        QCOMPARE(goBack.titles, QStringList(shownTitle(QStringLiteral("Changes not saved"))));
        QTRY_VERIFY2(bar->statusText().contains(QStringLiteral("the studio stayed open.")), qPrintable(bar->statusText()));
        QVERIFY(w_->isVisible());
        QVERIFY(bar->lastState()->status == (cancelled ? ws::SessionStatus::Cancelled : ws::SessionStatus::Paused));
        QCOMPARE(bar->statusText().contains(QStringLiteral("The run is paused")), !cancelled);  // said only when it is true
        QVERIFY(newestRecord() != QStringLiteral("close"));
        QVERIFY(fault.run(QStringLiteral("DROP TRIGGER full")));
    }
    w_.reset();  // the studio stops here without its close

    Presser recover(QStringLiteral("Recover"));
    openSong();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(recover.titles, QStringList(shownTitle(QStringLiteral("Recover song"))));
    QVERIFY2(w_->mglEditor()->planText().contains(QStringLiteral("typed before the press")), qPrintable(w_->mglEditor()->planText()));
}

void TestSaveAndCloseCloses::notSaved() {
    songWithRun();
    if (QTest::currentTestFailed()) return;
    openSong();
    if (QTest::currentTestFailed()) return;
    SessionControlsBar* bar = runControls();
    QVERIFY(bar);
    OtherProgram other(song_);
    QVERIFY(other.run(QStringLiteral("BEGIN IMMEDIATE")));
    press(bar);
    QTest::qWait(200);
    QVERIFY2(bar->statusText().startsWith(QStringLiteral("Not closed: ")), qPrintable(bar->statusText()));
    QVERIFY(w_->isVisible());
    QVERIFY(other.run(QStringLiteral("ROLLBACK")));
    press(bar);
    QTRY_VERIFY_WITH_TIMEOUT(!w_->isVisible(), 10000);
}

SessionControlsBar* TestSaveAndCloseCloses::openWithRun() {
    songWithRun();
    if (QTest::currentTestFailed()) return nullptr;
    openSong();
    if (QTest::currentTestFailed()) return nullptr;
    SessionControlsBar* bar = runControls();
    if (!bar || !bar->lastState()) return nullptr;
    // After an opening the run waits for Resume, and only a run that goes on can be paused.
    ws::WorkspaceService& song = *w_->document()->workspaceService();
    orch::SessionService sessions(song.store());
    ws::RequestJournal journal(song.store());
    if (!orch::SessionControls(song, sessions, journal).resume(session_, orch::TaskActor::user(), false).ok()) return nullptr;
    bar->refresh();
    return bar->lastState() && bar->findChild<QPushButton*>(QStringLiteral("sessionPause"))->isEnabled() ? bar : nullptr;
}

void TestSaveAndCloseCloses::typeBrief(const QString& text) {
    auto* brief = w_->findChild<BriefPanel*>();
    QVERIFY(brief);
    QTest::keyClicks(brief->findChild<QPlainTextEdit*>(QStringLiteral("briefPrompt")), text);
    QVERIFY(w_->document()->setDraftDirty(kProviderKey, providerText()).ok());
    QVERIFY(briefHas(text) && w_->document()->checkpointView()->dirty);
}

QStringList TestSaveAndCloseCloses::stopAndOpenAgain() {
    w_.reset();
    Presser recover(QStringLiteral("Recover"));
    openSong();
    return recover.titles;
}

void TestSaveAndCloseCloses::pausedThenStopped() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));
    QPlainTextEdit* plan = w_->mglEditor()->textEdit();
    plan->selectAll();
    QTest::keyClicks(plan, QStringLiteral("MGL 1 typed before the pause"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    pause(bar);
    QVERIFY2(bar->lastState()->status == ws::SessionStatus::Paused, qPrintable(bar->statusText()));
    QVERIFY(keptByTheRun(kBriefKey).contains(QStringLiteral("A slow waltz")));
    QCOMPARE(keptByTheRun(kProviderKey), providerText());
    QVERIFY(keptByTheRun(QStringLiteral("mgl.source")).contains(QStringLiteral("typed before the pause")));
    (void)stopAndOpenAgain();
    if (QTest::currentTestFailed()) return;
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
    QCOMPARE(w_->document()->draft(kProviderKey), std::optional<QString>(providerText()));
    QVERIFY2(w_->mglEditor()->planText().contains(QStringLiteral("typed before the pause")), qPrintable(w_->mglEditor()->planText()));
}

void TestSaveAndCloseCloses::pausedOtherBranchAndBack() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    pause(bar);
    QVERIFY(keptByTheRun(kBriefKey).contains(QStringLiteral("A slow waltz")));
    StudioDocument* doc = w_->document();
    QVERIFY(doc->workspaceService()->createBranch("other", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    QVERIFY(doc->switchBranch(QStringLiteral("other")));
    QVERIFY(!briefHas(QStringLiteral("A slow waltz")));  // each branch has its own text
    QVERIFY(doc->switchBranch(QStringLiteral("main")));
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
    QCOMPARE(doc->draft(kProviderKey), std::optional<QString>(providerText()));
}

void TestSaveAndCloseCloses::pausedLate() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    ws::WorkspaceService& song = *w_->document()->workspaceService();
    orch::SessionService sessions(song.store());
    const auto work = orch::TaskActor::systemActor();
    QVERIFY(mgtest::moveTask(sessions, session_, "form@song", orch::TaskState::Ready, work).ok());
    QVERIFY(mgtest::moveTask(sessions, session_, "form@song", orch::TaskState::Running, work).ok());
    typeBrief(QStringLiteral("A slow waltz"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    pause(bar);
    QVERIFY(bar->lastState()->phase == orch::PausePhase::Pausing);  // one task still works
    typeBrief(QStringLiteral(" in three"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    ws::RequestJournal journal(song.store());
    orch::PauseControl pauses(song, sessions, journal);
    const mgtest::Mover done = [&](const ws::TaskId& t, orch::TaskState from, std::uint32_t n, orch::TaskState to, const orch::TaskActor& a) -> Status {
        auto r = pauses.transition(t, from, n, to, a, "done");
        return r.ok() ? okStatus() : Status(r.error());
    };
    QVERIFY(mgtest::moveTask(sessions, session_, "form@song", orch::TaskState::Succeeded, work, done).ok());
    QVERIFY(sessions.load(session_).value().record.status == ws::SessionStatus::Paused);
    QVERIFY(newestRecord() != QStringLiteral("timer"));  // the pause has written its record after the window's
    QVERIFY(keptByTheRun(kBriefKey).contains(QStringLiteral("A slow waltz in three")));
    (void)stopAndOpenAgain();
    if (QTest::currentTestFailed()) return;
    QVERIFY(briefHas(QStringLiteral("A slow waltz in three")));
}

void TestSaveAndCloseCloses::pausedThenSaveClose() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    pause(bar);
    QVERIFY(w_->document()->apply("edit", [](Composition& c) {
        c.title = "Changed while paused";
        return okStatus();
    }));
    QVERIFY(!w_->document()->revisionToken().isEmpty() && !w_->document()->hasPendingEdits());  // a new version, stored
    {
        OtherProgram fault(song_);
        QVERIFY(fault.run(refuse("close")));
        Presser goBack(QStringLiteral("Cancel"));
        press(bar);
        QTRY_VERIFY2_WITH_TIMEOUT(bar->statusText().contains(QStringLiteral("the studio stayed open.")), qPrintable(bar->statusText()), 10000);
        QVERIFY(fault.run(QStringLiteral("DROP TRIGGER full")));
    }
    QVERIFY(keptByTheRun(kBriefKey).contains(QStringLiteral("A slow waltz")));  // the record of "Save & close", made for the new version
    (void)stopAndOpenAgain();
    if (QTest::currentTestFailed()) return;
    QCOMPARE(QString::fromStdString(w_->document()->comp().title), QStringLiteral("Changed while paused"));
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
}

void TestSaveAndCloseCloses::typedJustBefore() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));  // no record holds it yet
    if (QTest::currentTestFailed()) return;
    pause(bar);
    QVERIFY(!w_->document()->checkpointView()->dirty);
    QVERIFY2(!bar->statusText().contains(QStringLiteral("not kept yet")), qPrintable(bar->statusText()));
    (void)stopAndOpenAgain();
    if (QTest::currentTestFailed()) return;
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
}

void TestSaveAndCloseCloses::typedNotStored() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));
    if (QTest::currentTestFailed()) return;
    {  // the second connection is closed before the song is opened again
        OtherProgram fault(song_);
        QVERIFY(fault.run(refuse("manual")));
        pause(bar);
        QVERIFY(bar->lastState()->status == ws::SessionStatus::Paused);  // the pause comes all the same
        QVERIFY2(bar->statusText().startsWith(QStringLiteral("Pause requested.")), qPrintable(bar->statusText()));
        QVERIFY2(bar->statusText().contains(QStringLiteral("What you typed is not kept yet (")), qPrintable(bar->statusText()));
        QVERIFY2(bar->statusText().endsWith(QStringLiteral("The studio tries again every 2 seconds.")), qPrintable(bar->statusText()));
        QVERIFY(stored());  // the timer's next record has it
        QVERIFY(fault.run(QStringLiteral("DROP TRIGGER full")));
    }
    (void)stopAndOpenAgain();
    if (QTest::currentTestFailed()) return;
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
}

void TestSaveAndCloseCloses::pausedThenClosed() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    typeBrief(QStringLiteral("A slow waltz"));
    QVERIFY(!QTest::currentTestFailed() && stored());
    pause(bar);
    QCOMPARE(newestRecord(), QStringLiteral("stage"));  // the program still runs: no normal close
    QCOMPARE(stopAndOpenAgain(), QStringList(shownTitle(QStringLiteral("Recover song"))));
    if (QTest::currentTestFailed()) return;
    QVERIFY(w_->close());
    QCOMPARE(newestRecord(), QStringLiteral("close"));
    QCOMPARE(stopAndOpenAgain(), QStringList());
    if (QTest::currentTestFailed()) return;
    QVERIFY(briefHas(QStringLiteral("A slow waltz")));
}

void TestSaveAndCloseCloses::nothingSent() {
    SessionControlsBar* bar = openWithRun();
    QVERIFY(bar);
    auto standIn = std::make_shared<CountingStandIn>();
    int asked = 0;
    w_->studioShell()->aiSongFlow()->setProviderSource([&asked, standIn] {
        ++asked;
        return AiSongFlow::Connection{standIn, {}, {}, 0, false};
    });
    w_->composerSession()->setProviderSupplier([&asked, standIn] {
        ++asked;
        ComposerSessionPanel::ProviderAccess a;
        a.provider = standIn;
        return a;
    });
    typeBrief(QStringLiteral("A slow waltz"));
    if (QTest::currentTestFailed()) return;
    pause(bar);
    QVERIFY(bar->lastState()->status == ws::SessionStatus::Paused);
    press(bar);
    QTRY_VERIFY_WITH_TIMEOUT(!w_->isVisible(), 10000);
    QCOMPARE(asked, 0);
    QCOMPARE(standIn->calls, 0);
}

MG_QTEST_MAIN(test_save_and_close_closes, TestSaveAndCloseCloses)
#include "test_save_and_close_closes.moc"
