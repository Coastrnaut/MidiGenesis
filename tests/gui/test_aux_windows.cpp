// MG-405 auxiliary windows of the Studio 2.0 shell (--shell=studio2): detachable editor and analysis views of the one
// song. Acceptance: closing an auxiliary view never stops the session or loses work.
// - an edit in an auxiliary editor is one document step (one undo step) visible in the main window and in a second
//   auxiliary editor; undo in the main window undoes it;
// - an analysis window reads every published revision;
// - closing a window during (logical) playback keeps the transport state and owner, the revision, the undo depth and
//   the save state and a running job; 10 open/edit/close cycles; the presentation-model views are detached on close;
// - a third window of a kind is refused with a message; windows close with the main window;
// - a read-only workspace refuses edits from an auxiliary editor exactly as from the main roll.
#include "mg_test_main.h"
#include <QAction>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include "aux_window.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/transport.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/shell/aux_windows.h"
#include "panels.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::AuxKind;

namespace {
MainWindow::Options opts(const QString& dir, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
Composition song() {
    Composition c;
    c.title = "Windows fixture";
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "Lead" : "Bass";
        tr.channel = t;
        for (int i = 0; i < 8; ++i) tr.notes.push_back({c.allocateId(), Tick(i) * 480, 240, 60 + t * 5, 90});
        c.tracks.push_back(tr);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
}
int noteCount(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += int(t.notes.size());
    return n;
}
// One edit through an auxiliary editor's edit path: delete the first note of the active track.
Status deleteFirstNote(AuxWindow* aw, StudioDocument* doc) {
    LayeredRollEditor* ed = aw->rollEditor();
    const StableId track = ed->layers().active();
    const Track* t = nullptr;
    for (const auto& x : doc->comp().tracks)
        if (x.id == track) t = &x;
    if (!t || t->notes.empty()) return Status::fail("test.no_note", "no note");
    roll::NoteEdit e;
    e.kind = roll::EditKind::Delete;
    e.targets = {roll::NoteTarget{t->notes.front().id, track}};
    const roll::EditScope scope = ed->currentScope();
    e.scopeToken = scope.token();
    return ed->submit(e, scope);
}
}  // namespace

class TestAuxWindows : public QObject {
    Q_OBJECT
private slots:
    void editorEditIsOneStepEverywhere();
    void analysisFollowsRevisions();
    void closingStopsNothing();
    void limitAndCloseWithMain();
    void readOnlyWorkspaceRefusesEdits();
};

void TestAuxWindows::editorEditIsOneStepEverywhere() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    settle();
    StudioShell* sh = w.studioShell();
    QVERIFY(w.findChild<QAction*>("actionOpenEditorWindow"));
    w.findChild<QAction*>("actionOpenEditorWindow")->trigger();
    w.findChild<QAction*>("actionOpenEditorWindow")->trigger();
    settle();
    QCOMPARE(sh->auxWindows(AuxKind::Editor).size(), std::size_t(2));
    AuxWindow* a = sh->auxWindows(AuxKind::Editor)[0];
    AuxWindow* b = sh->auxWindows(AuxKind::Editor)[1];
    QVERIFY(a->isVisible() && b->isVisible());
    const int before = noteCount(w.document()->comp());
    const Status st = deleteFirstNote(a, w.document());
    QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());  // the message is evaluated eagerly
    settle();
    QCOMPARE(noteCount(w.document()->comp()), before - 1);  // the one document
    QCOMPARE(a->revisionSeen(), b->revisionSeen());         // both windows read the same revision
    QCOMPARE(a->revisionSeen(), w.presentation()->revision());
    QVERIFY(w.document()->canUndo());
    w.document()->undo();  // undo in the main window
    settle();
    QCOMPARE(noteCount(w.document()->comp()), before);
    QCOMPARE(b->revisionSeen(), w.presentation()->revision());
}

void TestAuxWindows::analysisFollowsRevisions() {
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    w.findChild<QAction*>("actionOpenAnalysisWindow")->trigger();
    settle();
    AuxWindow* an = w.studioShell()->auxWindows(AuxKind::Analysis).at(0);
    QVERIFY(an->summary());
    for (int i = 0; i < 5; ++i) {
        Composition c = w.document()->comp();
        c.tracks[0].notes.push_back({c.allocateId(), Tick(4000 + i * 480), 240, 70, 90});
        w.document()->setComposition(c, "more");
        settle();
        QCOMPARE(an->revisionSeen(), w.presentation()->revision());
        QVERIFY(an->summary()->text().contains(QString::number(noteCount(c))));
    }
}

void TestAuxWindows::closingStopsNothing() {
    QTemporaryDir d;
    const QString ws = d.filePath("song.mgworkspace");
    MainWindow w(opts(d.path(), ws));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(), "seed");
    (void)w.document()->revisionToken();
    settle();
    StudioShell* sh = w.studioShell();
    const std::size_t viewsBefore = w.presentation()->model().views().size();
    // Logical playback: the transport keeps its state while windows come and go.
    w.findChild<QAction*>("actionPlay")->trigger();
    settle();
    const auto snap0 = w.transport()->snapshot();
    QCOMPARE(int(snap0.state), int(transport::PlayState::Playing));  // logical playback started
    // A background job runs across every close (released at the end): closing a window cancels nothing.
    auto release = std::make_shared<std::atomic<bool>>(false);
    const int job = w.jobs()->start(QStringLiteral("aux-close-probe"), [release](JobContext) {
        while (!release->load()) QThread::msleep(5);
        return QString();
    });
    QTRY_COMPARE(w.jobs()->state(job), QStringLiteral("running"));
    int edits = 0;
    for (int cycle = 0; cycle < 10; ++cycle) {
        w.findChild<QAction*>(cycle % 2 ? "actionOpenAnalysisWindow" : "actionOpenEditorWindow")->trigger();
        settle();
        AuxWindow* aw = cycle % 2 ? sh->auxWindows(AuxKind::Analysis).back() : sh->auxWindows(AuxKind::Editor).back();
        if (!(cycle % 2)) {
            QVERIFY(deleteFirstNote(aw, w.document()).ok());
            ++edits;
            settle();
        }
        const QString rev = w.document()->displayToken();
        const int notes = noteCount(w.document()->comp());
        const bool undo = w.document()->canUndo();
        const bool dirty = w.document()->dirty();
        const auto before = w.transport()->snapshot();  // the edit itself may change what the transport holds
        QVERIFY(aw->close());
        settle();
        QCOMPARE(w.document()->displayToken(), rev);      // the song and its revision stay
        QCOMPARE(noteCount(w.document()->comp()), notes);  // the edit made in the window stays
        QCOMPARE(w.document()->canUndo(), undo);
        QCOMPARE(w.document()->dirty(), dirty);                      // the save state stays
        QCOMPARE(w.jobs()->state(job), QStringLiteral("running"));  // the job goes on
        const auto snap = w.transport()->snapshot();
        QCOMPARE(int(snap.state), int(before.state));  // closing never stops or starts playback
        QCOMPARE(int(snap.owner), int(before.owner));
    }
    QCOMPARE(edits, 5);
    release->store(true);
    QVERIFY(w.jobs()->waitFor(job, 10000));
    QCOMPARE(w.jobs()->state(job), QStringLiteral("done"));
    QCOMPARE(sh->auxWindows(AuxKind::Editor).size(), std::size_t(0));
    QCOMPARE(w.presentation()->model().views().size(), viewsBefore);  // every window's view detached
    QVERIFY(!w.document()->workspaceReadOnly());
}

void TestAuxWindows::limitAndCloseWithMain() {
    QTemporaryDir d;
    QPointer<AuxWindow> first;
    {
        MainWindow w(opts(d.path()));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        w.document()->setComposition(song(), "seed");
        for (int i = 0; i < 3; ++i) w.findChild<QAction*>("actionOpenEditorWindow")->trigger();
        settle();
        QCOMPARE(w.studioShell()->auxWindows(AuxKind::Editor).size(), std::size_t(2));
        QVERIFY(w.statusBar()->currentMessage().contains(QStringLiteral("at most"), Qt::CaseInsensitive));
        first = w.studioShell()->auxWindows(AuxKind::Editor).at(0);
        first->move(123, 77);
        const QRect placed = first->geometry();  // client rectangle (move() places the frame)
        QVERIFY(first->close());  // saves its placement
        settle();
        w.findChild<QAction*>("actionOpenEditorWindow")->trigger();  // slot 1 is free again
        settle();
        first = w.studioShell()->auxWindows(AuxKind::Editor).back();
        QCOMPARE(first->slot(), 0);
        QCOMPARE(first->geometry(), placed);  // the saved place (on the offscreen screen)
    }
    QVERIFY(first.isNull());  // closed with the main window
}

void TestAuxWindows::readOnlyWorkspaceRefusesEdits() {
    QTemporaryDir d, d2;
    const QString ws = d.filePath("shared.mgworkspace");
    MainWindow owner(opts(d.path(), ws));
    owner.document()->setComposition(song(), "seed");
    (void)owner.document()->revisionToken();
    MainWindow second(opts(d2.path(), ws));
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));
    QVERIFY(second.document()->workspaceReadOnly());
    second.findChild<QAction*>("actionOpenEditorWindow")->trigger();
    settle();
    AuxWindow* aw = second.studioShell()->auxWindows(AuxKind::Editor).at(0);
    const int notes = noteCount(second.document()->comp());
    const QString rev = second.document()->displayToken();
    QVERIFY(!deleteFirstNote(aw, second.document()).ok());
    QCOMPARE(noteCount(second.document()->comp()), notes);
    QCOMPARE(second.document()->displayToken(), rev);
}

MG_QTEST_MAIN(test_aux_windows, TestAuxWindows)
#include "test_aux_windows.moc"
