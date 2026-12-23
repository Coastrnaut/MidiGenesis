// MG-4350: the question about a song whose last session did not close normally (MG-346: Recover / Open read-only /
// Export) and the window's after-open steps (plan text, composer session, autosave, backups, storage warning) come from
// every way a song folder enters the studio window, not only from a start with --workspace. The person's way: the studio
// window offscreen (launch()'s options: the question is on), song folders made by the test in a temporary directory, a
// "crash" made as tests/gui/test_studio_recovery.cpp does (the document goes away without its close sequence). The
// question box is answered by a timer: Open read-only, which writes nothing, so a song file left unchanged shows that
// the person's choice was honoured. Nothing is contacted.
//
// Doors (today's code, combo/slot7-r2 b96424f2be):
//   startupWorkspace   --workspace at start (mainwindow.cpp:148-172): asked today (the control, green on today's code)
//   startScreenRecent  the start screen's recent song (start_screen.cpp:298 calls MainWindow::openSongWorkspace): today
//                      the decider exists only after a --workspace start, so the song is recovered without a question and
//                      the recovery marks are written (red: not asked, the song file changed); "not now" (Open
//                      read-only, then Escape) asks again at the next open
//   secondSongInWindow a crashed song opened into a window that already shows a song: not asked today either (red)
//   newSongWay         quick start and the AI new song window attach a new folder through the document
//                      (quick_start_wizard.cpp:306, ai_new_song_window.cpp:115): today the window's after-open steps do
//                      not run, so no backups are scheduled (red: no backup status)
//   draftBranchClose   a clean close while a draft branch is active (switchBranch moves the checkpoints to it,
//                      document.cpp:1066) is read at the next open of main as "did not record a normal close", and the
//                      plan text kept on the draft is not offered (red: asked although the close was normal); after the
//                      change the song opens on the branch last worked on, with its plan text, and the status names it
// Not doors today (by reading): File > Open takes .mgproj and song texts only (mainwindow.cpp:772-776), the window takes
// no drops, main.cpp reads only --workspace (a folder given by a double click is ignored), there is no second window in
// one process (a second instance is the --workspace start, read-only under the lock, MG-325).
#include "mg_test_main.h"
#include <QApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QMessageBox>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& song) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = song;
    o.workspaceRecoveryPrompt = true;  // as MainWindow::launch() sets it outside the smoke test
    return o;
}
QByteArray songBytes(const QString& song) {
    QFile f(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
}
Composition seed(int pitch) {
    Composition c;
    c.title = "Door";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}
// A session that stored an edit and a plan text and then stopped without its close sequence.
void crashedSong(const QString& song) {
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    doc.setComposition(seed(64), "work");
    QVERIFY(doc.saveDraft("mgl.source", "MGL 1\n").ok());
    // simulated stop: no shutdown()
}
// Answers the recovery question with Open read-only, or with Escape (both write nothing), and counts the questions.
struct Answerer {
    int asked = 0;
    bool escape = false;
    QTimer timer;
    explicit Answerer(bool withEscape = false) : escape(withEscape) {
        timer.setInterval(30);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* box = qobject_cast<QMessageBox*>(top);
                if (!box || !box->isVisible() || box->windowTitle() != QStringLiteral("Recover song")) continue;
                ++asked;
                if (escape) {
                    QTest::keyClick(box, Qt::Key_Escape);
                    return;
                }
                for (QAbstractButton* b : box->buttons())
                    if (b->text().contains(QStringLiteral("read-only"))) {
                        b->click();
                        return;
                    }
            }
        });
        timer.start();
    }
};
}  // namespace

class TestMg4350RecoveryEveryDoor : public QObject {
    Q_OBJECT
private slots:
    void startupWorkspace();
    void startScreenRecent();
    void secondSongInWindow();
    void newSongWay();
    void draftBranchClose();
    void outsideCheckpointStaysMain();
};

void TestMg4350RecoveryEveryDoor::startupWorkspace() {
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    crashedSong(song);
    if (QTest::currentTestFailed()) return;
    const QByteArray before = songBytes(song);
    Answerer a;
    MainWindow w(opts(d, song));
    QCOMPARE(a.asked, 1);
    QVERIFY(w.document()->workspaceReadOnly());
    QCOMPARE(songBytes(song), before);
    qInfo("mg4350 door --workspace: asked %d, opened read-only, song file unchanged", a.asked);
}

void TestMg4350RecoveryEveryDoor::startScreenRecent() {
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    crashedSong(song);
    if (QTest::currentTestFailed()) return;
    const QByteArray before = songBytes(song);
    Answerer a;
    {
        MainWindow w(opts(d, QString()));  // started without --workspace, as from the start menu
        const Status st = w.openSongWorkspace(song, QStringLiteral("crashed"));  // what the start screen's recent song calls
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QVERIFY2(a.asked == 1, "the recovery question was not asked for a song opened from the start screen");
        QVERIFY(w.document()->workspaceReadOnly());
        w.close();
    }
    a.timer.stop();  // the next question is answered by `again` only
    QCOMPARE(songBytes(song), before);  // the person's choice (read-only) was honoured: nothing written
    // "Not now" keeps the question: the next start, the same door, answered with Escape, is asked again, writes nothing.
    Answerer again(true);
    MainWindow w(opts(d, QString()));
    const Status st2 = w.openSongWorkspace(song, QStringLiteral("crashed"));
    QVERIFY2(st2.ok(), st2.ok() ? "" : st2.error().message.c_str());
    QVERIFY2(again.asked == 1, "the question did not come again at the next open after Open read-only");
    QVERIFY(w.document()->workspaceReadOnly());
    QCOMPARE(songBytes(song), before);
    qInfo("mg4350 door start screen: asked %d then %d (Escape), read-only both times, song file unchanged", a.asked, again.asked);
}

void TestMg4350RecoveryEveryDoor::secondSongInWindow() {
    QTemporaryDir d;
    const QString first = d.filePath("first.mgworkspace");
    const QString crashed = d.filePath("crashed.mgworkspace");
    crashedSong(crashed);
    if (QTest::currentTestFailed()) return;
    const QByteArray before = songBytes(crashed);
    MainWindow w(opts(d, QString()));
    QVERIFY(w.openSongWorkspace(first, QStringLiteral("first")).ok());  // a new song: nothing to ask
    Answerer a;
    // Not a door today (red run 2026-12-23): a window that shows a song refuses a second one before any scan, so nothing is
    // opened, nothing is written and no question is due. Opening another song from such a window is MG-4349's path.
    const Status st = w.openSongWorkspace(crashed, QStringLiteral("crashed"));
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("doc.ws.attached"));
    QCOMPARE(a.asked, 0);
    QCOMPARE(songBytes(crashed), before);
    QCOMPARE(w.document()->workspaceFolder(), QDir(first).absolutePath());
    qInfo("mg4350 second song in a window that shows one: refused %s, asked %d, song file unchanged", st.error().code.c_str(), a.asked);
}

void TestMg4350RecoveryEveryDoor::newSongWay() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    // The call both New Song ways make (quick_start_wizard.cpp:306, ai_new_song_window.cpp:115).
    QVERIFY(w.document()->attachWorkspace(d.filePath("new-song"), QStringLiteral("New")).ok());
    // An opened song gets its first scheduled backup at open (MG-348, MainWindow::startBackups); a new one must too.
    QTRY_VERIFY2_WITH_TIMEOUT(w.document()->backupStatus() && w.document()->backupStatus()->lastSuccessAt.has_value(),
                              "no backup was made for a song made by a New Song way (backups were never started)", 10000);
    QVERIFY(w.saveBadgeLabel() && !w.saveBadgeLabel()->text().isEmpty());
    // The storage warning (MG-389) needs a nearly full disk; it is in the same after-open steps, by reading.
    qInfo("mg4350 door new song: backups scheduled, save badge '%s'", qPrintable(w.saveBadgeLabel()->text()));
}

void TestMg4350RecoveryEveryDoor::draftBranchClose() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    {
        MainWindow w(opts(d, song));
        auto* doc = w.document();
        QVERIFY(doc->attached());
        doc->setComposition(seed(62), "seed");
        QVERIFY(doc->workspaceService()->createBranch("Draft", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        QString why;
        QVERIFY2(doc->switchBranch(QStringLiteral("Draft"), nullptr, &why), qPrintable(why));
        QVERIFY(doc->saveDraft("mgl.source", "MGL 1\n// on the draft\n").ok());
        w.close();  // a normal close (MG-345), the draft branch active
    }
    Answerer a;
    MainWindow w(opts(d, song));
    QVERIFY2(a.asked == 0, "a normal close on a draft branch was reported as a session that did not close normally");
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("Draft"));
    QVERIFY2(w.mglEditor() && w.mglEditor()->planText().contains(QStringLiteral("on the draft")),
             "the plan text kept on the draft branch was not offered");
    QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("Draft")), "the status does not name the branch opened");
    QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("back to main")), "the status does not say how to get back to main");
    qInfo("mg4350 door draft branch: asked %d after a normal close; plan text offered", a.asked);
}

// A checkpoint written from outside the window (as the workspace command checkpoint.create does for the CLI and MCP) on a
// branch the person never looked at, newer than the window's close, never chooses the branch the song opens on.
void TestMg4350RecoveryEveryDoor::outsideCheckpointStaysMain() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    {
        MainWindow w(opts(d, song));
        QVERIFY(w.document()->attached());
        w.document()->setComposition(seed(60), "seed");
        w.close();  // a normal close on main
    }
    {
        auto store = ws::SqliteWorkspaceStore::open(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
        QVERIFY(store.ok());
        auto svc = ws::WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QVERIFY(svc.value().createBranch("AI draft", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        QVERIFY(svc.value().checkpoint("AI draft", ws::CheckpointReason::Close, std::nullopt, ws::Actor::user()).ok());
    }
    Answerer a;
    MainWindow w(opts(d, song));
    QCOMPARE(a.asked, 0);
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
    qInfo("mg4350 outside checkpoint: opened on main, asked %d", a.asked);
}

MG_QTEST_MAIN(test_mg4350_recovery_every_door, TestMg4350RecoveryEveryDoor)
#include "test_mg4350_recovery_every_door.moc"
