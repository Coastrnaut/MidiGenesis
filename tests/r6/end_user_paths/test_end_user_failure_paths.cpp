// MG-835 (plan item 259, RP-178 area 7): end-user paths in the main window, as a person meets them (offscreen, scripted,
// offline). CTest gui.r6_end_user_failure_paths.
//   approveThenUndoInWindow (W7-20): a song workspace open in the main window, the composer session stages a change,
//     the person approves it and chooses Edit > Undo: the song is exactly as before the approval.
//   aiActionsFromWindowPreviewOnly (W7-44): the window's AI Regenerate, Vary and Revise actions each open the preview
//     dialog; nothing is stored on main and nothing is sent.
// Harness plants (never in product code): MG_R6_PLANT=no_undo skips the Undo step, MG_R6_PLANT=no_dialog triggers no
// AI action. Each plant must make its test fail (recorded in .autonomy/evidence/MG-835/planted-defects.md).
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QTemporaryDir>
#include <QtTest>

#include "composer_session.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"End-user paths\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n";

Composition seed() {
    Composition c;
    c.title = "End-user paths";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 4; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QByteArray plant() { return qgetenv("MG_R6_PLANT"); }

MainWindow::Options options(const QTemporaryDir& dir) {
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.workspaceDir = dir.filePath("song.mgworkspace");
    return o;
}
}  // namespace

class TestR6EndUserFailurePaths : public QObject {
    Q_OBJECT
private slots:
    void approveThenUndoInWindow();
    void aiActionsFromWindowPreviewOnly();
};

void TestR6EndUserFailurePaths::approveThenUndoInWindow() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow w(options(dir));
    w.setCloseDecider([] { return 1; });
    w.show();
    QVERIFY(w.document()->attached());
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());

    ComposerSessionPanel* p = w.composerSession();
    QVERIFY(p);
    p->setPlanSupplier([] { return QString::fromUtf8(kPlan); });
    QVERIFY(p->startFromPlan());
    QTRY_VERIFY_WITH_TIMEOUT(!p->isRunning(), 60000);
    QCoreApplication::processEvents();
    int row = -1;
    for (std::size_t i = 0; i < p->coordinator()->proposals().size(); ++i)
        if (p->coordinator()->proposals()[i].status == orch::ProposalStatus::Staged) {
            row = static_cast<int>(i);
            break;
        }
    QVERIFY2(row >= 0, "fixture staged no change");

    const std::string before = canon(w.document()->comp());
    const QString tokenBefore = w.document()->revisionToken();
    QVERIFY2(p->approveRow(row), qPrintable(p->statusText()));
    QCoreApplication::processEvents();
    QVERIFY2(canon(w.document()->comp()) != before, "the approval changed nothing");
    QVERIFY(w.document()->revisionToken() != tokenBefore);

    auto* undo = w.findChild<QAction*>("actionUndo");
    QVERIFY(undo);
    QVERIFY(undo->isEnabled());
    if (plant() != "no_undo") undo->trigger();
    QCoreApplication::processEvents();
    QVERIFY2(canon(w.document()->comp()) == before, "Edit > Undo did not restore the song as it was before the approval");
}

void TestR6EndUserFailurePaths::aiActionsFromWindowPreviewOnly() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    MainWindow w(options(dir));
    w.setCloseDecider([] { return 1; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QVERIFY(w.document()->apply("seed", [](Composition& c) { c = seed(); return okStatus(); }));
    QVERIFY(w.document()->flushAutosave());
    const std::string song = canon(w.document()->comp());
    const QString token = w.document()->revisionToken();

    auto* acts = w.findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts);
    int opened = 0;
    for (const char* name : {"actionAiRegenerate", "actionAiVary", "actionAiRevise"}) {
        auto* a = w.findChild<QAction*>(name);
        QVERIFY2(a, name);
        ContextActionDialog* previous = acts->lastDialog();
        if (plant() != "no_dialog") a->trigger();
        QCoreApplication::processEvents();
        ContextActionDialog* d = acts->lastDialog();
        QVERIFY2(d && d != previous, qPrintable(QStringLiteral("%1 opened no preview dialog: %2").arg(name, acts->statusText())));
        QVERIFY2(d->isVisible(), name);
        QVERIFY2(d->previewText().contains("Nothing has been stored or sent"),
                 qPrintable(QStringLiteral("%1 preview: %2").arg(name, d->previewText())));
        ++opened;
        d->close();
        QCoreApplication::processEvents();
        // Nothing reaches main from a preview.
        QCOMPARE(w.document()->revisionToken(), token);
        QCOMPARE(canon(w.document()->comp()), song);
    }
    QCOMPARE(opened, 3);
}

MG_QTEST_MAIN(test_r6_end_user_failure_paths, TestR6EndUserFailurePaths)
#include "test_end_user_failure_paths.moc"
