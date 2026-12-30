// MG-595 AI activity view (offscreen). A Studio 2.0 window over a real song workspace folder shows a permanent
// status-bar button with the activity summary; one click opens the AI activity dock and focuses its list (no menu); the
// rows read as text from durable records only (a contextual action's candidate waits for approval, its session counts
// "0 of 1 tasks finished"), Enter on a row emits its details link and the approval link opens the AI composer's
// Approvals tab; without a song workspace the view says so. The MG-594 AI actions toolbar is shown in this shell.
// Offline engine only; nothing is sent.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "ai_activity_view.h"
#include "document.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "status_bar_fit.h"
#include "studio_shell.h"
#include "midigenesis/orchestration/contextual_actions.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("activity.mgworkspace");
    return o;
}

QTreeWidgetItem* rowContaining(QTreeWidget* tree, const QString& text) {
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        QTreeWidgetItem* sec = tree->topLevelItem(i);
        for (int j = 0; j < sec->childCount(); ++j)
            if (sec->child(j)->text(0).contains(text)) return sec->child(j);
    }
    return nullptr;
}

// MG-5359: while the status bar shows a notice, a crowded bar shortens the button to "AI". The whole summary is then in its
// tooltip and description, and on the button again when the notice ends.
void checkSummary(MainWindow& w, QToolButton* button, const QString& summary) {
    QVERIFY2(button->toolTip().startsWith(summary + QStringLiteral(". ")), qPrintable(button->toolTip()));
    QVERIFY2(button->accessibleDescription().startsWith(summary + QStringLiteral(". ")), qPrintable(button->accessibleDescription()));
    w.statusBar()->clearMessage();
    QTRY_COMPARE(button->text(), summary);
}

}  // namespace

class TestAiActivityView : public QObject {
    Q_OBJECT
private slots:
    void statusButtonOpensTheViewAndRowsLinkToDetails() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto* button = w.statusBar()->findChild<QToolButton*>(QStringLiteral("aiActivityButton"));
        QVERIFY(button);
        QVERIFY(!button->accessibleName().isEmpty());
        auto* view = w.findChild<AiActivityView*>(QStringLiteral("aiActivityView"));
        QVERIFY(view);
        QVERIFY(view->refresh());
        checkSummary(w, button, QStringLiteral("AI: idle"));
        if (QTest::currentTestFailed()) return;
        QVERIFY(view->detailText().contains(QStringLiteral("Nothing is running.")));
        // MG-594 toolbar is shown in the Studio 2.0 shell.
        auto* bar = w.findChild<QToolBar*>(QStringLiteral("toolbarAiActions"));
        QVERIFY(bar && bar->isVisible());

        // A contextual action stores a candidate that waits for approval.
        w.document()->setComposition(mgtest::modeSong(), QStringLiteral("song"));
        QString why;
        QVERIFY(w.document()->flushAutosave(&why));
        auto& song = *w.document()->workspaceService();
        SessionService sessions(song.store());
        ContextActionService actions(song, sessions);
        ContextActionRequest r;
        r.action = ContextActionKind::Regenerate;
        r.target = ContextTargetKind::Track;
        r.context.activeTrack = song.snapshot("main").value().envelope.score.tracks[0].id;
        r.seed = 9;
        auto p = actions.preview("main", r, false);
        QVERIFY(p.ok());
        auto v = actions.create("main", r, p.value().digest, TaskActor::user());
        QVERIFY(v.ok() && v.value().state == ContextActionState::Stored);

        auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockAiActivity"));
        QVERIFY(dock && !dock->isVisible());
        QTest::mouseClick(button, Qt::LeftButton);  // one step, no menu
        QVERIFY(dock->isVisible());
        // MG-5359 FR-002 (ruling 551): a waiting approval stays readable while a long notice shortens the other fields.
        w.statusBar()->showMessage(QString(400, QLatin1Char('m')));
        QTRY_VERIFY(statusBarCompact(w.statusBar()));
        QTest::qWait(100);
        QVERIFY2(button->property("mgStatusShownCompact").toBool(), "the bar was too narrow for this button too, so its short text is the one shown");
        QCOMPARE(button->text(), QStringLiteral("AI: 1 to approve"));
        QVERIFY2(button->width() >= button->minimumSizeHint().width(), qPrintable(QString::number(button->width())));
        checkSummary(w, button, QStringLiteral("AI: 1 to approve"));
        if (QTest::currentTestFailed()) return;
        const QString text = view->detailText();
        QVERIFY(text.contains(QStringLiteral("Waiting for your approval (1)")));
        QVERIFY(text.contains(QStringLiteral("0 of 1 tasks finished (1 waiting approval)")));
        QVERIFY(!text.contains(QLatin1Char('%')));

        QList<ActivityLink> links;
        connect(view, &AiActivityView::detailsRequested, this, [&links](const ActivityLink& l) { links.push_back(l); });
        QTreeWidgetItem* approval = rowContaining(view->tree(), QStringLiteral("Patch"));
        QVERIFY(approval);
        view->tree()->setCurrentItem(approval);
        view->tree()->setFocus();
        QTest::keyClick(view->tree(), Qt::Key_Return);
        QCOMPARE(links.size(), 1);
        QCOMPARE(links.front().kind, ActivityLinkKind::Approval);
        QCOMPARE(QString::fromStdString(links.front().id), QString::fromStdString(v.value().candidates.front()));
        // MG-596 x MG-600: the approvals live in the Review page's hub.
        ReviewHub* hub = w.studioShell()->reviewHub();
        QVERIFY(hub);
        QCOMPARE(hub->currentSection(), QStringLiteral("approvals"));
        QVERIFY(hub->viewHere(QStringLiteral("approvals")) && hub->view(QStringLiteral("approvals"))->isVisible());
        QTreeWidgetItem* session = rowContaining(view->tree(), QStringLiteral("tasks finished"));
        QVERIFY(session && view->activateRow(session));
        QCOMPARE(links.back().kind, ActivityLinkKind::Session);
        QTreeWidgetItem* heading = view->tree()->topLevelItem(0);
        QVERIFY(!view->activateRow(heading));  // section headings carry no link
    }

    void classicStudioUsesAToolWindow() {
        QTemporaryDir d;
        MainWindow::Options o = opts(d);
        o.shell = QStringLiteral("classic");
        MainWindow w(o);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QVERIFY(!w.findChild<QDockWidget*>(QStringLiteral("dockAiActivity")));  // the classic dock set is unchanged
        auto* button = w.statusBar()->findChild<QToolButton*>(QStringLiteral("aiActivityButton"));
        QVERIFY(button);
        auto* window = w.findChild<QWidget*>(QStringLiteral("aiActivityWindow"));
        QVERIFY(window && !window->isVisible());
        QTest::mouseClick(button, Qt::LeftButton);
        QVERIFY(window->isVisible());
        checkSummary(w, button, QStringLiteral("AI: idle"));
        if (QTest::currentTestFailed()) return;
        window->close();
    }

    void noWorkspace() {
        AiActivityView view([]() -> ws::WorkspaceService* { return nullptr; });
        QVERIFY(!view.refresh());
        QCOMPARE(view.summaryText(), QStringLiteral("AI: no song workspace"));
        AiActivityButton button(&view);
        QCOMPARE(button.text(), QStringLiteral("AI: no song workspace"));
        QVERIFY(!view.tree()->accessibleName().isEmpty());
    }
};

MG_QTEST_MAIN(test_ai_activity_view, TestAiActivityView)
#include "test_ai_activity_view.moc"
