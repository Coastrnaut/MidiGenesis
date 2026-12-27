// MG-4405: "Save & close" in Run controls closes the studio, and the record of a normal close is written only when the window has
// closed. The person's way: the studio window offscreen, the Run controls tab, the button, the closing question, the start screen.
//   - closesTheStudio: with a run in progress, and with a cancelled run, the window closes; the next start asks nothing, the run
//     waits for Resume and the last edit is there.
//   - staysOpen: the song can't store the closing; the person goes back at the question. Run controls say that the studio stayed
//     open, the song holds no normal close, and after a stop the typed plan text is offered back.
//   - notSaved: another program holds the song, so not even the pause can be stored: the window stays open and the reason is shown.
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
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/orchestration/guided_mode.h"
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

private:
    void songWithRun(bool started = true);
    void cancelRun(SessionControlsBar* bar);  // Cancel run, and Yes
    void openSong();          // start screen > the song in the recent list > Open
    SessionControlsBar* runControls();  // the Run controls tab of the composer panel
    QString newestRecord();   // the reason of the newest checkpoint on main, read by a second connection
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

MG_QTEST_MAIN(test_save_and_close_closes, TestSaveAndCloseCloses)
#include "test_save_and_close_closes.moc"
