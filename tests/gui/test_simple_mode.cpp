// MG-394 Simple mode Compose page in the Studio 2.0 shell (--shell=studio2): AI-first first-song flow with a
// description, optional musical settings, the actual job state and one named next action. Offline: the page composes
// through the window's job path; no network object is created. A completed job is one change through the document
// (one committed version in an attached song workspace); a cancelled or refused brief changes nothing.
#include "mg_test_main.h"
#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <sstream>

#include "ai_answer_box.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "ai_verb_transport.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::FlowState;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    return o;
}
int notes(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}
// MG-3660: a stub verb backend; replies with `reply` when sent (counts sends).
class ReplyStub : public VerbTransport {
public:
    explicit ReplyStub(std::string reply = {}, bool paid = false) : reply_(std::move(reply)), paid_(paid) {}
    QString label() const override { return QStringLiteral("Claude API stub"); }
    bool isMock() const override { return !paid_; }  // MG-4260: a stand-in whose answers count as paid
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        ++sends;
        VerbSendResult r;
        r.ok = true;
        r.reply = reply_;
        return r;
    }
    void cancel() override {}
    void recordOutcome(const ai::verbs::VerbOutcome&) override {}
    int sends = 0;

private:
    std::string reply_;
    bool paid_ = false;
};
std::string fixtureText(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
VerbRoute routeOf(std::shared_ptr<VerbTransport> t) {
    VerbRoute r;
    r.chosen = [] { return true; };
    r.transport = [t] { return t; };
    return r;
}
bool waitFor(const std::function<bool()>& f, int ms = 60000) {
    QElapsedTimer t;
    t.start();
    while (!f()) {
        if (t.elapsed() > ms) return false;
        QTest::qWait(10);
    }
    return true;
}
}  // namespace

class TestSimpleMode : public QObject {
    Q_OBJECT
private slots:
    void pageIsTheComposeWorkspace();
    void emptyStateAndRefusals();
    void firstSongJourneyAttached();
    void cancelLeavesSongUnchanged();
    void legacySaveText();
    void aiCreateGoesToVerbPanel();
    void aiChosenButMissingRefusesNoOfflineSong();
    void apiChosenOpensPreparedPanel();
    void unavailableRefusesWithOfflineButton();
    void noSongCreateMakesNewProject();
    void closingAsksBeforePaidAnswerIsLost();
};

void TestSimpleMode::pageIsTheComposeWorkspace() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    SimpleComposePage* p = s->composePage();
    QVERIFY(p);
    // MG-596: the Compose workspace is the Create page; the offline compose page sits beside the Compose with AI card.
    QCOMPARE(s->page(shell::Workspace::Compose)->objectName(), QString("createPage"));
    QVERIFY(s->page(shell::Workspace::Compose)->isAncestorOf(p));
    QCOMPARE(p->objectName(), QString("composePage"));
    for (QWidget* c : std::initializer_list<QWidget*>{p->promptEdit(), p->styleBox(), p->tempoBox(), p->lengthBox(), p->keyBox(), p->createButton()})
        QVERIFY2(!c->accessibleName().isEmpty(), qPrintable(c->objectName()));
    QCOMPARE(p->tempoBox()->text(), QString("From the description"));
    QCOMPARE(p->lengthBox()->text(), QString("From the description"));
    QCOMPARE(p->styleBox()->currentText(), QString("From the description"));
    QCOMPARE(p->keyBox()->currentText(), QString("From the description"));
}

void TestSimpleMode::emptyStateAndRefusals() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SimpleComposePage* p = w.studioShell()->composePage();
    QCOMPARE(p->flow().state(), FlowState::Empty);
    QVERIFY(!p->createButton()->isEnabled());
    QVERIFY(p->stateLabel()->text().contains("empty"));
    QVERIFY(p->nextButton()->isHidden());
    // a tempo setting alone is a brief; out-of-range values cannot be entered, so refuse via an empty prompt length
    p->promptEdit()->setPlainText(QString(4001, QChar('a')));
    QCOMPARE(p->flow().state(), FlowState::Ready);
    const std::string before = toJson(w.document()->comp()).dump();
    QVERIFY(!p->create());
    QVERIFY(p->stateLabel()->text().contains("4000"));
    QCOMPARE(p->flow().state(), FlowState::Ready);
    QCOMPARE(p->flow().jobId(), -1);  // no job started
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
}

void TestSimpleMode::firstSongJourneyAttached() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    w.show();  // offscreen platform; real clicks need visible buttons
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(p->saveLabel()->text().contains("saved as a version"));
    QTest::keyClicks(p->promptEdit(), "calm piano in c");
    p->tempoBox()->setValue(96);
    QVERIFY(p->createButton()->isEnabled());
    QTest::mouseClick(p->createButton(), Qt::LeftButton);  // primary action 1
    QCOMPARE(p->flow().state(), FlowState::Creating);
    QVERIFY(!p->cancelButton()->isHidden());
    QVERIFY(!p->progressLabel()->text().contains('%'));
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
    QVERIFY(notes(w.document()->comp()) > 0);
    QCOMPARE(static_cast<int>(w.document()->comp().timeMap.bpmAt(0) + 0.5), 96);  // explicit setting wins
    QVERIFY(w.document()->revisionToken().startsWith("w1-"));
    QVERIFY(!p->nextButton()->isHidden());
    QCOMPARE(p->nextButton()->text(), QString("Listen"));
    QVERIFY(p->saveLabel()->text().contains(w.document()->revisionToken()));
    QTest::mouseClick(p->nextButton(), Qt::LeftButton);  // primary action 2
    QVERIFY(w.transport()->isPlaying());
    QCOMPARE(p->flow().state(), FlowState::Listened);
    QCOMPARE(p->nextButton()->text(), QString("Open in Edit"));
    QTest::mouseClick(p->nextButton(), Qt::LeftButton);  // primary action 3: continue into editing
    QCOMPARE(w.studioShell()->workspace(), shell::Workspace::Edit);
    QVERIFY(w.transport()->isPlaying());  // the switch keeps playing
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    w.findChild<QAction*>("actionStop")->trigger();
}

void TestSimpleMode::cancelLeavesSongUnchanged() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SimpleComposePage* p = w.studioShell()->composePage();
    const std::string before = toJson(w.document()->comp()).dump();
    p->promptEdit()->setPlainText("long epic orchestral piece, 20 minutes");
    QVERIFY(p->create());
    p->cancelJob();
    QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    if (p->flow().state() == FlowState::Cancelled) {
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        QCOMPARE(p->nextButton()->text(), QString("Try again"));
        QVERIFY(p->stateLabel()->text().contains("Nothing in the song changed"));
    } else {
        // the job finished before the cancel request reached it; the song then holds the created piece
        QCOMPARE(p->flow().state(), FlowState::Created);
    }
}

void TestSimpleMode::legacySaveText() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    SimpleComposePage* p = w.studioShell()->composePage();
    QVERIFY(!w.document()->attached());
    p->styleBox()->setCurrentIndex(1);  // a setting alone is a brief
    QCOMPARE(p->flow().state(), FlowState::Ready);
    QVERIFY(p->create());
    QVERIFY(waitFor([&] { return p->flow().state() == FlowState::Created; }));
    QVERIFY(p->saveLabel()->text().contains("Not saved to a file yet"));
    QCOMPARE(QString::fromStdString(w.document()->comp().title), QString("Untitled"));
}


// MG-3589 T010: with an AI verb backend chosen (Claude Code), Create on the simple page opens the AI verbs panel with the
// sentence prepared for its preview; nothing is sent and no offline job starts. With none chosen the offline path stays.
void TestSimpleMode::aiCreateGoesToVerbPanel() {
    class Stub : public VerbTransport {
    public:
        QString label() const override { return QStringLiteral("stub (test)"); }
        bool isMock() const override { return true; }
        VerbSendResult send(const ai::verbs::VerbRequest&) override {
            ++sends;
            VerbSendResult r;
            r.cancelled = true;
            return r;
        }
        void cancel() override {}
        void recordOutcome(const ai::verbs::VerbOutcome&) override {}
        int sends = 0;
    };
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    auto stub = std::make_shared<Stub>();
    setVerbTransportSource([stub]() -> std::shared_ptr<VerbTransport> { return stub; });
    SimpleComposePage* p = w.studioShell()->composePage();
    const std::string before = toJson(w.document()->comp()).dump();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(p->create());
    QCOMPARE(p->flow().jobId(), -1);  // no offline job
    AiVerbPanel* panel = w.findChild<AiVerbPanel*>();
    QVERIFY(panel);
    QCOMPARE(panel->verb(), ai::verbs::Verb::Create);
    QVERIFY(panel->outboundText().contains("an industrial metal song at 140 BPM"));
    QCOMPARE(stub->sends, 0);  // prepared for the preview only
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    // an empty description is refused before anything opens
    p->promptEdit()->setPlainText(QString());
    QVERIFY(!p->create());
    setVerbTransportSource({});
}

// Owner decision 194 / PM gap 2: Claude Code chosen but missing or not connected -> Create refuses with a named reason;
// no offline song is made in its place (no silent fallback) and nothing is sent.
void TestSimpleMode::aiChosenButMissingRefusesNoOfflineSong() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    setVerbTransportSource([]() -> std::shared_ptr<VerbTransport> { return nullptr; });  // chosen, not connected
    setVerbBackendChosen([] { return true; });
    SimpleComposePage* p = w.studioShell()->composePage();
    const std::string before = toJson(w.document()->comp()).dump();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(!p->create());
    QCOMPARE(p->flow().jobId(), -1);  // no offline job
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
    // Not chosen: the offline path is unchanged (an announced offline song).
    setVerbBackendChosen([] { return false; });
    QVERIFY(p->create());
    QVERIFY(p->flow().jobId() != -1);
    setVerbBackendChosen({});
    setVerbTransportSource({});
}

// MG-3660 US1: the Claude API chosen -> Create goes to the AI verbs panel, prepared; nothing sent, no offline job.
void TestSimpleMode::apiChosenOpensPreparedPanel() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    auto stub = std::make_shared<ReplyStub>();
    setVerbRoute("api", routeOf(stub));
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("a funk song at 104 BPM"));
    QVERIFY(p->create());
    QCOMPARE(p->flow().jobId(), -1);
    AiVerbPanel* panel = w.findChild<AiVerbPanel*>();
    QVERIFY(panel);
    QCOMPARE(panel->verb(), ai::verbs::Verb::Create);
    QVERIFY(panel->outboundText().contains("a funk song at 104 BPM"));
    QCOMPARE(stub->sends, 0);
    clearVerbRoute("api");
}

// MG-3660 US2: a chosen AI that cannot be used -> ai.backend.unavailable naming it, an explicit offline button; the
// button (only) makes one offline song, labelled offline; editing the text hides the button.
void TestSimpleMode::unavailableRefusesWithOfflineButton() {
    QTemporaryDir d, ws;
    MainWindow w(opts(d, ws.path()));
    QVERIFY(w.document()->attached());
    VerbRoute cli;
    cli.chosen = [] { return true; };
    cli.transport = []() -> std::shared_ptr<VerbTransport> { return nullptr; };
    setVerbRoute("cli", cli);
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(!p->create());
    QCOMPARE(p->flow().jobId(), -1);
    QVERIFY(p->stateLabel()->toolTip().contains("ai.backend.unavailable"));
    QVERIFY(p->stateLabel()->text().contains("Claude Code"));
    QVERIFY(!p->offlineInsteadButton()->isHidden());
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 141 BPM"));
    QVERIFY(p->offlineInsteadButton()->isHidden());  // the choice belonged to the refused text
    QVERIFY(!p->create());
    QVERIFY(!p->offlineInsteadButton()->isHidden());
    p->offlineInsteadButton()->click();
    QVERIFY(p->flow().jobId() != -1);  // one offline job, on the person's choice
    QVERIFY(p->offlineInsteadButton()->isHidden());
    QVERIFY(waitFor([&] { return p->flow().state() != FlowState::Creating; }));
    QVERIFY2(p->stateLabel()->text().contains("Made offline (no AI)"), qPrintable(p->stateLabel()->text()));
    clearVerbRoute("cli");
    // The Claude API chosen and unavailable is named as such.
    VerbRoute api;
    api.chosen = [] { return true; };
    api.transport = []() -> std::shared_ptr<VerbTransport> { return nullptr; };
    setVerbRoute("api", api);
    QVERIFY(!p->create());
    QVERIFY(p->stateLabel()->text().contains("Claude API"));
    clearVerbRoute("api");
}

// MG-3660 US3: no song open -> the new-song window; nothing on disk until a valid reply is applied, then exactly one
// new song folder, attached, holding the chart. A second Create reuses the window.
void TestSimpleMode::noSongCreateMakesNewProject() {
    QTemporaryDir d, songs;
    MainWindow w(opts(d));
    QVERIFY(!w.document()->workspaceService());
    w.studioShell()->setNewSongFolder(songs.path());
    auto stub = std::make_shared<ReplyStub>(fixtureText("replies/create_valid.txt"));
    setVerbRoute("api", routeOf(stub));
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(p->create());
    QVERIFY(w.studioShell()->newSongWindow());
    auto* close = w.studioShell()->newSongWindow()->findChild<QPushButton*>(QStringLiteral("aiNewSongClose"));
    QVERIFY(close);
    close->click();  // Close writes nothing
    QVERIFY(QDir(songs.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
    QVERIFY(p->create());
    AiNewSongWindow* win = w.studioShell()->newSongWindow();
    QVERIFY(win && win->isVisible());
    QCOMPARE(stub->sends, 0);
    QVERIFY(QDir(songs.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
    QVERIFY(p->create());
    QCOMPARE(w.studioShell()->newSongWindow(), win);  // one window
    AiVerbPanel* panel = win->panel();
    QVERIFY(panel->outboundText().contains("an industrial metal song at 140 BPM"));
    QVERIFY(panel->confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel->busy() && panel->preview()->applyEnabled(), 10000);
    QCOMPARE(stub->sends, 1);
    QVERIFY(QDir(songs.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());  // nothing before Apply
    QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
    QTRY_VERIFY(w.document()->workspaceService() != nullptr);
    const QStringList made = QDir(songs.path()).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    QCOMPARE(made.size(), 1);
    QVERIFY(notes(w.document()->comp()) > 0);
    clearVerbRoute("api");
}

// MG-4260 US3: a paid answer that is nowhere else is asked about before the new-song window (Close, Escape, X) or the
// studio closes, and it counts as unsaved again when the applied song gets no folder. Planted fault: no question.
void TestSimpleMode::closingAsksBeforePaidAnswerIsLost() {
    QTemporaryDir d, songs;
    MainWindow w(opts(d));
    w.show();
    const QString blocked = songs.filePath("not-a-folder");
    {
        QFile f(blocked);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write("x") == 1);
    }
    w.studioShell()->setNewSongFolder(blocked);
    auto stub = std::make_shared<ReplyStub>(fixtureText("replies/create_valid.txt"), true);
    setVerbRoute("api", routeOf(stub));
    SimpleComposePage* p = w.studioShell()->composePage();
    p->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(p->create());
    AiNewSongWindow* win = w.studioShell()->newSongWindow();
    QVERIFY(win && win->isVisible());
    AiVerbPanel* panel = win->panel();
    AiAnswerBox* box = panel->answerBox();
    int asked = 0;
    auto choice = AiAnswerBox::Choice::GoBack;
    box->setDropRunner([&] {
        ++asked;
        return choice;
    });
    QVERIFY(panel->confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel->busy() && panel->preview()->applyEnabled(), 10000);
    auto stillOpen = [&](int questions) { return asked == questions && win->isVisible() && box->hasAnswer(); };
    win->findChild<QPushButton*>(QStringLiteral("aiNewSongClose"))->click();
    QVERIFY(stillOpen(1));
    QTest::keyClick(win, Qt::Key_Escape);
    QVERIFY(stillOpen(2));
    win->close();  // the window's X
    QVERIFY(stillOpen(3));
    QVERIFY(!w.close());
    QVERIFY(w.isVisible() && stillOpen(4));
    (void)p->create();  // a second Create would replace the answer
    QVERIFY(stillOpen(5));
    QCOMPARE(stub->sends, 1);
    // Apply works, but the song's folder cannot be made
    (void)panel->applyResult();
    QVERIFY(!w.document()->workspaceService());
    QVERIFY(box->textOpen());
    QCOMPARE(box->shownText(), QString::fromStdString(fixtureText("replies/create_valid.txt")));
    win->close();
    QVERIFY(stillOpen(6));
    choice = AiAnswerBox::Choice::Discard;
    win->close();
    QCOMPARE(asked, 7);
    QVERIFY(!win->isVisible());
    QCOMPARE(stub->sends, 1);
    clearVerbRoute("api");
}

MG_QTEST_MAIN(test_simple_mode, TestSimpleMode)
#include "test_simple_mode.moc"
