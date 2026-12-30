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
//   newSongWay         File > New song... (the quick start's own buttons) and a new AI song (the compose page's Create, the AI
//                      window's Send and Apply; a mock reply): before the feature the window's after-open steps did not
//                      run, so no backups were scheduled (red: no backup status)
//   draftBranchClose   a clean close while a draft branch is active (switchBranch moves the checkpoints to it,
//                      document.cpp:1066) is read at the next open of main as "did not record a normal close", and the
//                      plan text kept on the draft is not offered (red: asked although the close was normal); after the
//                      change the song opens on the branch last worked on, with its plan text, and the status names it
// Reader CC's repairs (2026-12-23), each through the window's own screens (start screen list, Edit > Switch branch...,
// the MGL editor, the question's buttons, the file dialog):
//   crashOnDraft            a stop while a draft branch is shown is asked about, also when nothing but notes was stored there
//   recoverThroughRecent    Recover through the start screen's list: writable, the stored notes, no question after a close
//   planTextAfterRecover    plan text left on a draft before a stop is in the plan editor after Recover
//   outsideVersionSameBranch  a version stored on the same branch from outside after a normal close: asked once, the reason
//                           says so, nothing is lost
//   exportNotWritten        Export into a file that exists, or that can't be written: the song still opens, read-only, and says why
//   updatedSongDraftClose   a song last closed on a draft by a studio that did not remember the branch yet: no false question
//   unsavedSongFirst        a stopped song from the start screen while an unsaved song is in the window: first the question about the
//                           unsaved song (MG-4349), and the recovery question only after it was given up
//   sessionAndStorageWarning  a song from the start screen's list with a saved composer session and a storage budget that is
//                           nearly used up: the session is back and the warning is said (the other after-open steps, FR-004)
//   updatedSongRealStop     the same song after a real stop, with an outside close record on another branch: still asked
// Not doors today (by reading): File > Open takes .mgproj and song texts only (mainwindow.cpp:772-776), the window takes
// no drops, main.cpp reads only --workspace (a folder given by a double click is ignored), there is no second window in
// one process (a second instance is the --workspace start, read-only under the lock, MG-325).
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <fstream>
#include <sstream>

#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/start_screen.h"
#include "midigenesis/workspace/checkpoint_scheduler.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "quick_start_wizard.h"
#include "simple_compose_page.h"
#include "start_screen.h"
#include "studio_shell.h"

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
// The recovery question by its text: macOS shows no title on a message box.
bool isRecovery(const QMessageBox& box) { return box.text() == QStringLiteral("The last session of this song did not close normally."); }

// Answers the recovery question with Open read-only, or with Escape (both write nothing), and counts the questions.
struct Answerer {
    int asked = 0;
    bool escape = false;
    QMessageBox* pressed = nullptr;  // one Escape per box: on macOS it takes effect 100 ms later, and a new press starts that again
    QTimer timer;
    explicit Answerer(bool withEscape = false) : escape(withEscape) {
        timer.setInterval(30);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            for (QWidget* top : QApplication::topLevelWidgets()) {
                auto* box = qobject_cast<QMessageBox*>(top);
                if (!box || !box->isVisible() || !isRecovery(*box) || box == pressed) continue;
                ++asked;
                if (escape) {
                    pressed = box;  // set first: the key press handles events, so the timer would find the same box again
                    QObject::connect(box, &QDialog::finished, &timer, [this] { pressed = nullptr; });  // the next one may get the same address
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

// Presses one button of the recovery question; after Export it types `file` in the file dialog, and says Yes when the
// system asks whether to replace that file.
struct Presser {
    QString button, file, said;
    int asked = 0;
    bool filePicked = false;
    QPointer<QMessageBox> last;
    QTimer timer;
    explicit Presser(const QString& which, const QString& exportTo = {}) : button(which), file(exportTo) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            QWidget* modal = QApplication::activeModalWidget();
            if (auto* files = qobject_cast<QFileDialog*>(modal)) {
                if (filePicked) return;
                filePicked = true;
                if (auto* name = files->findChild<QLineEdit*>()) name->setText(QDir::toNativeSeparators(file));
                QMetaObject::invokeMethod(files, "accept", Qt::QueuedConnection);  // it may ask in turn; this timer must go on
                return;
            }
            auto* box = qobject_cast<QMessageBox*>(modal);
            if (!box || box == last) return;
            last = box;
            if (!isRecovery(*box)) {
                if (QAbstractButton* yes = box->button(QMessageBox::Yes)) yes->click();  // replace the file: yes
                return;
            }
            ++asked;
            said = box->text() + QLatin1Char('\n') + box->informativeText();
            for (QAbstractButton* b : box->buttons())
                if (b->text().remove(QLatin1Char('&')).startsWith(button)) return b->click();
        });
        timer.start();
    }
};

// Answers the question about the unsaved song with `other` and the recovery question with Escape, and notes their order.
struct BothQuestions {
    QStringList order;
    QMessageBox::StandardButton other;
    QPointer<QMessageBox> last;
    QTimer timer;
    explicit BothQuestions(QMessageBox::StandardButton answer) : other(answer) {
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == last) return;
            last = box;
            if (isRecovery(*box)) {
                order << QStringLiteral("recovery");
                QTest::keyClick(box, Qt::Key_Escape);
            } else if (QAbstractButton* b = box->button(other)) {
                order << QStringLiteral("unsaved song");
                b->click();
            }
        });
        timer.start(20);
    }
};

MainWindow::Options shellOpts(QTemporaryDir& d) {
    MainWindow::Options o = opts(d, QString());
    o.extensionDir = d.filePath("extensions");
    o.shell = QStringLiteral("studio2");
    o.checkpointIntervalMs = 2000;
    return o;
}

// Start screen > the song in the recent list > Open. "" when it could be pressed.
QString openFromStartScreen(MainWindow& w, QTemporaryDir& d, const QString& song) {
    {
        QSettings recent(d.filePath("settings.recent.ini"), QSettings::IniFormat);
        shell::RecentSongs list;
        list.add(song.toStdString());
        recent.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), QString::fromStdString(list.encode()));
        recent.sync();
    }
    w.show();
    w.findChild<QAction*>("actionStartScreen")->trigger();
    StartScreenDialog* start = w.studioShell()->startScreen();
    if (!start || start->recentList()->count() < 1) return QStringLiteral("no recent song on the start screen");
    start->recentList()->setCurrentRow(0);
    if (!start->openRecentButton()->isEnabled()) return QStringLiteral("the recent song cannot be opened");
    start->openRecentButton()->click();
    const QString said = start->isVisible() ? start->announcementLabel()->text() : QString();
    if (start->isVisible()) start->reject();
    return w.document()->attached() ? QString() : QStringLiteral("no song is open: ") + said;
}

// Edit > Switch branch... and the branch in its list.
bool switchByMenu(MainWindow& w, const QString& branch) {
    QTimer pick;
    bool picked = false;
    QObject::connect(&pick, &QTimer::timeout, [&] {
        auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
        if (!dialog || picked) return;
        picked = true;
        if (auto* list = dialog->findChild<QComboBox*>()) list->setCurrentText(branch);
        dialog->accept();
    });
    pick.start(10);
    w.findChild<QAction*>("actionSwitchBranch")->trigger();
    return picked && w.document()->activeBranch() == branch;
}

int firstPitch(MainWindow& w) {
    const Composition c = w.document()->comp();
    return c.tracks.empty() || c.tracks.front().notes.empty() ? -1 : c.tracks.front().notes.front().pitch;
}

bool stored(MainWindow& w) {
    return QTest::qWaitFor([&] { return w.document()->saveView().state == ws::SaveState::Saved; }, 10000);
}

// A song with one note and a branch "Draft"; closed normally on main.
void songWithDraft(QTemporaryDir& d, const QString& song) {
    MainWindow w(opts(d, song));
    QVERIFY(w.document()->attached());
    QVERIFY(w.document()->setComposition(seed(60), "seed"));
    QVERIFY(stored(w));  // so that the branch has the note too
    QVERIFY(w.document()->workspaceService()->createBranch("Draft", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    QVERIFY(w.close());
}

// What a studio of before MG-4350 left: the song without the remembered branch.
void forgetShownBranch(const QString& song) {
    auto store = ws::SqliteWorkspaceStore::open(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
    QVERIFY(store.ok());
    auto svc = ws::WorkspaceService::open(*store.value());
    QVERIFY(svc.ok());
    QVERIFY(svc.value().setViewPreference("studio.window", "shownBranch", "").ok());
}

// File > New song...: the pages of the quick start and its Create song. "" when it was gone to the end.
QString newQuickStartSong(MainWindow& w, const QString& parent) {
    w.findChild<QAction*>("actionNewSong")->trigger();
    auto* wizard = w.findChild<QuickStartWizard*>();
    if (!wizard) return QStringLiteral("no quick start");
    wizard->findChild<QLineEdit*>("quickStartTitle")->setText("Morning song");
    composer::SongBrief brief;
    brief.prompt = "A bright acoustic morning song";
    wizard->briefPanel()->setBrief(brief);
    wizard->findChild<QLineEdit*>("quickStartParent")->setText(parent);
    wizard->findChild<QCheckBox*>("quickStartPlanNow")->setChecked(false);
    auto* next = wizard->findChild<QPushButton*>("quickStartNext");
    auto* create = wizard->findChild<QPushButton*>("quickStartCreate");
    for (int page = 0; page < 3 && next->isEnabled(); ++page) next->click();
    if (!create->isEnabled()) return QStringLiteral("Create song is off: ") + wizard->statusText();
    const QPointer<QuickStartWizard> open(wizard);
    create->click();
    return w.document()->attached() ? QString() : QStringLiteral("no song was made: ") + (open ? open->statusText() : QString());
}

// A mock model's reply with a complete song; nothing is sent.
class MockSong : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Mock model"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/replies/create_valid.txt", std::ios::binary);
        std::ostringstream text;
        text << f.rdbuf();
        VerbSendResult r;
        r.ok = true;
        r.reply = text.str();
        return r;
    }
    void cancel() override {}
    void recordOutcome(const ai::verbs::VerbOutcome&) override {}
};

// The compose page's Create, then Send and Apply in the AI's window. "" when it was gone to the end.
QString newAiSong(MainWindow& w) {
    VerbRoute route;
    route.chosen = [] { return true; };
    route.transport = [] { return std::static_pointer_cast<VerbTransport>(std::make_shared<MockSong>()); };
    setVerbRoute("api", route);
    const auto away = qScopeGuard([] { clearVerbRoute("api"); });
    SimpleComposePage* page = w.studioShell()->composePage();
    page->promptEdit()->setPlainText("an industrial metal song at 140 BPM");
    page->findChild<QPushButton*>("simpleCreate")->click();
    AiNewSongWindow* window = w.studioShell()->newSongWindow();
    if (!window) return QStringLiteral("no window for the AI song");
    AiVerbPanel* panel = window->panel();
    panel->findChild<QPushButton*>("aiVerbSend")->click();
    if (!QTest::qWaitFor([&] { return !panel->busy() && panel->preview()->applyEnabled(); }, 10000)) return QStringLiteral("no reply to apply");
    const QPointer<AiNewSongWindow> open(window);
    panel->findChild<QPushButton*>("aiVerbApply")->click();
    return w.document()->attached() ? QString() : QStringLiteral("no song was made: ") + (open ? open->statusText() : QString());
}
}  // namespace

class TestMg4350RecoveryEveryDoor : public QObject {
    Q_OBJECT
private slots:
    void startupWorkspace();
    void startScreenRecent();
    void secondSongInWindow();
    void newSongWay_data();
    void newSongWay();
    void draftBranchClose();
    void outsideCheckpointStaysMain();
    void crashOnDraft();
    void recoverThroughRecent();
    void planTextAfterRecover();
    void outsideVersionSameBranch();
    void exportNotWritten_data();
    void exportNotWritten();
    void updatedSongDraftClose();
    void updatedSongRealStop();
    void unsavedSongFirst();
    void sessionAndStorageWarning();
};

// FR-004: the saved composer session and the storage warning, after the start screen's door.
void TestMg4350RecoveryEveryDoor::sessionAndStorageWarning() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(song).ok());
        QVERIFY(doc.setComposition(seed(64), "work"));
        ws::SessionRecord rec;
        rec.origin = "brief";
        rec.providerMode = "offline";
        rec.status = "completed";
        QVERIFY(doc.saveDraft(QString::fromUtf8(ws::kSessionDraftKey), QString::fromStdString(ws::sessionRecordToJson(rec).dump())).ok());
        // the smallest budget with the earliest warning (1 % of 1 MiB), and more text than that
        QVERIFY(doc.saveDraft("mgl.source", "MGL 1\n// " + QString(40000, QLatin1Char('x')) + "\n").ok());
        QVERIFY(ws::setStorageBudget(*doc.workspaceService(), ws::kMinBudgetBytes, 1, ws::Actor::user()).ok());
        QVERIFY(doc.shutdown().ok());
    }
    MainWindow w(shellOpts(d));
    QStringList said;
    connect(w.statusBar(), &QStatusBar::messageChanged, this, [&said](const QString& text) { said << text; });
    QVERIFY(!w.composerSession()->statusText().contains(QStringLiteral("Restored the saved composer session")));
    Answerer a;
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(a.asked, 0);
    QVERIFY2(w.composerSession()->statusText().contains(QStringLiteral("Restored the saved composer session")),
             qPrintable(w.composerSession()->statusText()));
    QVERIFY(!said.filter(QStringLiteral("Storage approaching the budget")).isEmpty());
}

// FR-007: the question about the unsaved song comes before the stopped song is looked at; Cancel leaves that song untouched.
void TestMg4350RecoveryEveryDoor::unsavedSongFirst() {
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    crashedSong(song);
    if (QTest::currentTestFailed()) return;
    const QByteArray before = songBytes(song);
    MainWindow w(shellOpts(d));
    QVERIFY(w.document()->setComposition(seed(72), "not saved anywhere"));
    {
        BothQuestions asked(QMessageBox::Cancel);
        (void)openFromStartScreen(w, d, song);
        QCOMPARE(asked.order, QStringList(QStringLiteral("unsaved song")));
    }
    QVERIFY(!w.document()->attached());
    QCOMPARE(firstPitch(w), 72);
    QCOMPARE(songBytes(song), before);
    BothQuestions asked(QMessageBox::Discard);
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(asked.order, QStringList({QStringLiteral("unsaved song"), QStringLiteral("recovery")}));
    QCOMPARE(firstPitch(w), 64);
    QVERIFY(w.document()->workspaceReadOnly());  // Escape at the recovery question
    QCOMPARE(songBytes(song), before);
}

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
    QVERIFY(w.document()->attachWorkspace(first, QStringLiteral("first")).ok());  // a new song: nothing to ask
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

void TestMg4350RecoveryEveryDoor::newSongWay_data() {
    QTest::addColumn<bool>("byAi");
    QTest::newRow("quick start") << false;
    QTest::newRow("AI song") << true;
}
void TestMg4350RecoveryEveryDoor::newSongWay() {
    QFETCH(bool, byAi);
    QTemporaryDir d, songs;
    auto o = opts(d, QString());
    o.shell = QStringLiteral("studio2");
    MainWindow w(o);
    w.studioShell()->setNewSongFolder(songs.path());
    w.show();
    QCOMPARE(byAi ? newAiSong(w) : newQuickStartSong(w, songs.path()), QString());
    QVERIFY(w.document()->attached());
    QVERIFY2(QDir(w.document()->workspaceFolder()).absolutePath().startsWith(QDir(songs.path()).absolutePath()), qPrintable(w.document()->workspaceFolder()));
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

void TestMg4350RecoveryEveryDoor::crashOnDraft() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    songWithDraft(d, song);
    if (QTest::currentTestFailed()) return;
    {
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QVERIFY(switchByMenu(w, QStringLiteral("Draft")));
        QVERIFY(w.document()->apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch = 72;
            return okStatus();
        }));
        QVERIFY(stored(w));
        // the studio stops here: no close, and only notes were stored on the draft
    }
    {
        Presser p(QStringLiteral("Recover"));
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QVERIFY2(p.asked == 1, qPrintable(QStringLiteral("a stop on a draft branch was not noticed: asked %1 times").arg(p.asked)));
        QCOMPARE(w.document()->activeBranch(), QStringLiteral("Draft"));
        QCOMPARE(firstPitch(w), 72);
        QVERIFY(w.close());
    }
    // A branch that was closed normally earlier: the next stop on it is noticed too.
    {
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QCOMPARE(w.document()->activeBranch(), QStringLiteral("Draft"));
        QVERIFY(switchByMenu(w, QStringLiteral("main")));  // main was closed normally, and nothing is stored on it now
    }
    Presser p(QStringLiteral("Open read-only"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
    QVERIFY2(p.asked == 1, "a stop on a branch that was closed normally earlier was not noticed");
}

void TestMg4350RecoveryEveryDoor::recoverThroughRecent() {
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    crashedSong(song);
    if (QTest::currentTestFailed()) return;
    {
        Presser p(QStringLiteral("Recover"));
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QCOMPARE(p.asked, 1);
        QVERIFY2(!w.document()->workspaceReadOnly(), "after Recover the song is read-only");
        QCOMPARE(firstPitch(w), 64);
        QCOMPARE(w.mglEditor()->planText(), QStringLiteral("MGL 1\n"));
        QVERIFY(w.document()->apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch = 65;
            return okStatus();
        }));
        QVERIFY(stored(w));
        QVERIFY(w.close());
    }
    Presser p(QStringLiteral("Recover"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(p.asked, 0);
    QCOMPARE(firstPitch(w), 65);
}

void TestMg4350RecoveryEveryDoor::planTextAfterRecover() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    songWithDraft(d, song);
    if (QTest::currentTestFailed()) return;
    {
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QVERIFY(switchByMenu(w, QStringLiteral("Draft")));
        QPlainTextEdit* text = w.mglEditor()->textEdit();
        text->selectAll();
        QTest::keyClicks(text, QStringLiteral("MGL 1 typed on the draft"));
        // the periodic checkpoint keeps what was typed (every 2 s here)
        QTRY_VERIFY_WITH_TIMEOUT(w.document()->checkpointView() && !w.document()->checkpointView()->dirty, 15000);
    }
    Presser p(QStringLiteral("Recover"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(p.asked, 1);
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("Draft"));
    QVERIFY2(w.mglEditor()->planText().contains(QStringLiteral("typed on the draft")), "after Recover the plan text of the draft is not in the plan editor");
    QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("Draft")), qPrintable(w.statusBar()->currentMessage()));
}

void TestMg4350RecoveryEveryDoor::outsideVersionSameBranch() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    songWithDraft(d, song);  // closed normally on main
    if (QTest::currentTestFailed()) return;
    {
        auto store = ws::SqliteWorkspaceStore::open(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
        QVERIFY(store.ok());
        auto svc = ws::WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        auto bridge = ws::DocumentBridge::attach(svc.value(), "main");  // as a command stores a version
        QVERIFY(bridge.ok());
        QVERIFY(bridge.value().edit(seed(67), "from a command").ok());
    }
    Presser p(QStringLiteral("Recover"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(p.asked, 1);
    QVERIFY2(p.said.contains(QStringLiteral("versions were stored after the last normal close")), qPrintable(p.said));
    QVERIFY(!w.document()->workspaceReadOnly());
    QCOMPARE(firstPitch(w), 67);  // the version from outside is shown
}

void TestMg4350RecoveryEveryDoor::exportNotWritten_data() {
    QTest::addColumn<bool>("exists");
    QTest::newRow("the file exists and the person says replace it") << true;
    QTest::newRow("the file cannot be written") << false;
}

void TestMg4350RecoveryEveryDoor::exportNotWritten() {
    QFETCH(bool, exists);
    QTemporaryDir d;
    const QString song = d.filePath("crashed.mgworkspace");
    crashedSong(song);
    if (QTest::currentTestFailed()) return;
    const QByteArray before = songBytes(song);
    QString target = d.filePath("mine.mgproj");
    if (exists) {
        QFile f(target);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("keep") == 4);
    } else {
        target = d.filePath("no such folder/mine.mgproj");
    }
    Presser p(QStringLiteral("Export"), target);
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QCOMPARE(p.asked, 1);
    QVERIFY(p.filePicked);
    QVERIFY(w.document()->workspaceReadOnly());
    QCOMPARE(firstPitch(w), 64);
    QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("not exported")), qPrintable(w.statusBar()->currentMessage()));
    QCoreApplication::processEvents();
    QVERIFY2(w.statusBar()->currentMessage().contains(QStringLiteral("not exported")), qPrintable(w.statusBar()->currentMessage()));
    if (exists) QCOMPARE(QFileInfo(target).size(), qint64(4));
    QVERIFY(w.close());
    QCOMPARE(songBytes(song), before);
}

void TestMg4350RecoveryEveryDoor::updatedSongDraftClose() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    songWithDraft(d, song);
    if (QTest::currentTestFailed()) return;
    {
        MainWindow w(shellOpts(d));
        QCOMPARE(openFromStartScreen(w, d, song), QString());
        QVERIFY(switchByMenu(w, QStringLiteral("Draft")));
        QPlainTextEdit* text = w.mglEditor()->textEdit();
        text->selectAll();
        QTest::keyClicks(text, QStringLiteral("MGL 1 left on the draft"));
        QVERIFY(w.close());
    }
    forgetShownBranch(song);
    if (QTest::currentTestFailed()) return;
    Presser p(QStringLiteral("Open read-only"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QVERIFY2(p.asked == 0, qPrintable(QStringLiteral("a false question at the first open after the update: ") + p.said));
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("Draft"));
    QVERIFY(w.mglEditor()->planText().contains(QStringLiteral("left on the draft")));
}

void TestMg4350RecoveryEveryDoor::updatedSongRealStop() {
    QTemporaryDir d;
    const QString song = d.filePath("song.mgworkspace");
    crashedSong(song);  // stopped on main
    if (QTest::currentTestFailed()) return;
    forgetShownBranch(song);
    {
        auto store = ws::SqliteWorkspaceStore::open(QDir(song).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString());
        QVERIFY(store.ok());
        auto svc = ws::WorkspaceService::open(*store.value());
        QVERIFY(svc.ok());
        QVERIFY(svc.value().createBranch("AI draft", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        QTest::qWait(5);  // later than every record of the window
        // the close record that Run controls and commands write: without the window's drafts
        QVERIFY(svc.value().checkpoint("AI draft", ws::CheckpointReason::Close, std::nullopt, ws::Actor::user()).ok());
    }
    Presser p(QStringLiteral("Open read-only"));
    MainWindow w(shellOpts(d));
    QCOMPARE(openFromStartScreen(w, d, song), QString());
    QVERIFY2(p.asked == 1, "a real stop was hidden by a close record from outside the window");
    QCOMPARE(w.document()->activeBranch(), QStringLiteral("main"));
}

MG_QTEST_MAIN(test_mg4350_recovery_every_door, TestMg4350RecoveryEveryDoor)
#include "test_mg4350_recovery_every_door.moc"
