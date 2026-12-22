// MG-2583 AC-2 (offscreen; extends MG-595): while the status bar shows a long message, the AI activity status-bar button
// stays visible with a width above zero, keeps the accessible name "AI activity", takes keyboard focus, and Space opens
// the AI activity view, which lists the "Recently cancelled" section. Offline only; nothing is sent.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "ai_activity_view.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

class TestAiActivityReach : public QObject {
    Q_OBJECT
private slots:
    void buttonReachableDuringLongStatusMessage() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("reach.mgworkspace");
        MainWindow w(o);
        w.resize(1100, 700);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        auto* button = w.statusBar()->findChild<QToolButton*>(QStringLiteral("aiActivityButton"));
        QVERIFY(button);
        auto* dock = w.findChild<QDockWidget*>(QStringLiteral("dockAiActivity"));
        QVERIFY(dock && !dock->isVisible());

        const QString longMessage = QStringLiteral("Rendering the arrangement preview for every section and every track; ").repeated(5);
        QVERIFY(longMessage.size() >= 300);
        w.statusBar()->showMessage(longMessage);
        QCoreApplication::processEvents();
        QCOMPARE(w.statusBar()->currentMessage(), longMessage);

        QVERIFY(button->isVisible());
        QVERIFY(button->width() > 0 && button->height() > 0);
        QVERIFY(w.statusBar()->rect().contains(button->geometry()));
        QCOMPARE(button->accessibleName(), QStringLiteral("AI activity"));
        QVERIFY(button->focusPolicy() & Qt::TabFocus);

        button->setFocus(Qt::TabFocusReason);
        QVERIFY(button->hasFocus());
        QTest::keyClick(button, Qt::Key_Space);
        QVERIFY(dock->isVisible());
        auto* view = w.findChild<AiActivityView*>(QStringLiteral("aiActivityView"));
        QVERIFY(view);
        QVERIFY(view->detailText().contains(QStringLiteral("Recently cancelled")));
    }
};

MG_QTEST_MAIN(test_ai_activity_reach, TestAiActivityReach)
#include "test_ai_activity_reach.moc"
