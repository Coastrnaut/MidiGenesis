// MG-464 MGL advanced panel (offscreen, real SQLite song workspaces). A compile never silently replaces hand-edited
// music: with the plan detached (or music without an accepted plan) Apply first refuses with mgl.panel.confirm_replace
// and the score unchanged, any change of source, seed or song clears the confirmation, a second Apply compiles one
// version, and Undo restores the hand-edited score exactly; an attached plan compiles in one step. The editor text is
// kept as the workspace draft by the checkpoint and restored after reopening. In the professional Compose workspace of
// the Studio 2.0 shell the MGL panel is visible and its controls are named and take Tab focus.
// Automated offscreen checks only: not a screen-reader walkthrough and not user research.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Advanced panel\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
std::string canon(const Composition& c) { return toJson(c).dump(); }
Status nudge(Composition& c) {
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch += 1;
            return okStatus();
        }
    return Status::fail("x", "no notes");
}
Composition handMade() {
    Composition c;
    c.title = "Hand made";
    Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
}  // namespace

class TestMglAdvancedPanel : public QObject {
    Q_OBJECT
private slots:
    void detachedCompileNeedsSecondApply();
    void musicWithoutPlanNeedsSecondApply();
    void draftRestoredAfterCheckpointAndReopen();
    void visibleInProfessionalCompose();
};

void TestMglAdvancedPanel::detachedCompileNeedsSecondApply() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.previewPlan());
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));  // empty song, no plan: one step
    QCOMPARE(doc.planStatus().state, QString("attached"));
    // An attached plan recompiles in one step (its own output is replaced).
    ed.setSeed(7);
    QVERIFY(ed.previewPlan());
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
    QVERIFY(!ed.confirmationPending());

    // Hand edit: the plan detaches.
    QVERIFY(doc.apply("hand edit", nudge));
    QCOMPARE(doc.planStatus().state, QString("detached"));
    const std::string handEdited = canon(doc.comp());
    const QString token = doc.revisionToken();

    // First Apply after a current dry run: refused, armed, nothing written.
    QVERIFY(ed.previewPlan());
    QVERIFY(!ed.applyPlan());
    QVERIFY(ed.confirmationPending());
    QVERIFY2(ed.statusText().contains("by hand") && ed.statusText().contains("Apply again"), qPrintable(ed.statusText()));
    QCOMPARE(canon(doc.comp()), handEdited);
    QCOMPARE(doc.revisionToken(), token);
    QCOMPARE(doc.planStatus().state, QString("detached"));

    // Editing the source clears the confirmation; the next Apply asks again (after a fresh dry run).
    ed.setPlanText(QString::fromUtf8(kPlan) + "\n");
    QVERIFY(!ed.confirmationPending());
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.previewPlan());
    QVERIFY(!ed.applyPlan());
    QVERIFY(ed.confirmationPending());
    QCOMPARE(canon(doc.comp()), handEdited);
    // A different seed is a different compile: asks again instead of using the old confirmation.
    ed.setSeed(9);
    QVERIFY(!ed.applyPlan());
    QVERIFY(ed.confirmationPending());
    QCOMPARE(canon(doc.comp()), handEdited);

    // Second Apply with nothing changed: one compile version.
    QVERIFY2(ed.applyPlan(), qPrintable(ed.statusText()));
    QVERIFY(!ed.confirmationPending());
    QCOMPARE(doc.planStatus().state, QString("attached"));
    QVERIFY(canon(doc.comp()) != handEdited);
    // Undo returns to the hand-edited version exactly.
    doc.undo();
    QCOMPARE(canon(doc.comp()), handEdited);
    QCOMPARE(doc.planStatus().state, QString("detached"));
}

void TestMglAdvancedPanel::musicWithoutPlanNeedsSecondApply() {
    QTemporaryDir dir;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    const Composition hm = handMade();
    QVERIFY(doc.apply("hand made", [&hm](Composition& c) { c = hm; return okStatus(); }));
    QCOMPARE(doc.planStatus().state, QString("none"));
    const std::string before = canon(doc.comp());
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kPlan));
    QVERIFY(ed.previewPlan());
    QVERIFY(!ed.applyPlan());
    QVERIFY(ed.statusText().contains("not made by this plan"));
    QCOMPARE(canon(doc.comp()), before);
    QVERIFY(ed.applyPlan());
    QCOMPARE(doc.planStatus().state, QString("attached"));
    doc.undo();
    QCOMPARE(canon(doc.comp()), before);
}

void TestMglAdvancedPanel::draftRestoredAfterCheckpointAndReopen() {
    QTemporaryDir dir;
    const QString draft = QString::fromUtf8(kPlan) + "// still deciding on the bridge\n";
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        MglEditorPanel ed(&doc);
        ed.setPlanText(draft);  // typed text marks the draft changed; nothing written yet
        QVERIFY(doc.checkpointStage().ok());  // the periodic checkpoint (here forced) keeps it
        QCOMPARE(doc.planStatus().state, QString("none"));
    }
    StudioDocument reopened;
    QVERIFY(reopened.attachWorkspace(dir.path()).ok());
    auto d = reopened.draft("mgl.source");
    QVERIFY(d.has_value());
    QCOMPARE(*d, draft);
    QCOMPARE(reopened.planStatus().state, QString("none"));  // a draft never becomes the accepted plan
    MglEditorPanel ed(&reopened);
    ed.setPlanText(*d);
    QVERIFY(ed.planStateText().contains("draft (not compiled)"));
}

void TestMglAdvancedPanel::visibleInProfessionalCompose() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    QVERIFY(s);
    QVERIFY(s->setLevel(Level::Professional));
    QVERIFY(s->switchTo(Workspace::Compose));
    QCoreApplication::processEvents();
    auto* dock = w.findChild<QDockWidget*>("dockMgl");
    QVERIFY(dock);
    // MG-596: the MGL plan is no longer in the Create page layout; it is anchored in the Panels tab and opened by the
    // View > Panels mirror (actionShowMgl), professional level.
    QVERIFY(shell::panelsTabOnlyDock("dockMgl"));
    w.findChild<QAction*>("actionShowMgl")->trigger();
    QCoreApplication::processEvents();
    QVERIFY(dock->isVisible());
    for (const char* name : {"mglText", "mglDiagnostics", "mglFormat", "mglPreviewButton", "mglApply", "mglSeed", "mglSaveDraft", "mglCheck"}) {
        auto* c = dock->findChild<QWidget*>(name);
        QVERIFY2(c, name);
        QVERIFY2(!c->accessibleName().isEmpty(), name);
        QVERIFY2(c->focusPolicy() & Qt::TabFocus, name);
    }
    auto* dry = dock->findChild<QPushButton*>("mglPreviewButton");
    QVERIFY(dry->text().contains("Dry run"));
    QVERIFY(!dry->accessibleDescription().isEmpty());
    QVERIFY(dock->findChild<QPushButton*>("mglApply")->accessibleDescription().contains("hand"));
    QVERIFY(dock->findChild<QWidget*>("mglPlanState"));
}

MG_QTEST_MAIN(test_mgl_advanced_panel, TestMglAdvancedPanel)
#include "test_mgl_advanced_panel.moc"
