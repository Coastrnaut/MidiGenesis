// MG-1660 (CAP-0237 AC-4): the show-panel command brings the Inspector back into reach after a restored layout left it
// floating outside every screen, and resetting one page's layout leaves the other saved layouts unchanged (offscreen,
// Studio 2.0 shell).
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QGuiApplication>
#include <QScreen>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "dock_reach.h"
#include "mainwindow.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/responsive.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(const QString& dir) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
void settle(MainWindow& w) {
    for (int i = 0; i < 20 && w.studioShell() && w.studioShell()->fitPending(); ++i) QTest::qWait(25);
    QCoreApplication::processEvents();
}
QByteArray value(const QString& file, const std::string& key) {
    QSettings s(file, QSettings::IniFormat);
    return s.value(QString::fromStdString(key)).toByteArray();
}
}  // namespace

class TestDockReach : public QObject {
    Q_OBJECT
private slots:
    void inspectorReachableAfterRestore() {
        QTemporaryDir d;
        MainWindow w(opts(d.path()));
        w.resize(1280, 720);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        settle(w);
        auto* shell = w.studioShell();
        QVERIFY(shell);
        QVERIFY(shell->setLevel(Level::Professional));
        QVERIFY(shell->switchTo(Workspace::Edit));
        settle(w);
        auto* insp = w.findChild<QDockWidget*>(QStringLiteral("dockInspector"));
        QVERIFY(insp);
        w.showPanel(QStringLiteral("dockInspector"));
        settle(w);
        // The musician floats the Inspector on a second monitor and saves the layout; later that monitor is gone (the
        // usable screen areas no longer include the panel's place: the offscreen platform has one fixed screen).
        insp->setFloating(true);
        insp->move(QGuiApplication::primaryScreen()->availableGeometry().topLeft() + QPoint(20, 20));
        QCoreApplication::processEvents();
        const auto where = [insp] {
            return QStringLiteral("floating %1 frame %2,%3 %4x%5 visible %6").arg(insp->isFloating()).arg(insp->frameGeometry().x())
                .arg(insp->frameGeometry().y()).arg(insp->frameGeometry().width()).arg(insp->frameGeometry().height()).arg(insp->isVisible());
        };
        QVERIFY2(!dockOutOfReach(insp), qPrintable(where()));  // on the screen while the monitor exists
        shell->saveCurrentLayout();
        setUsableScreenAreasForTest([] { return QList<QRect>{QRect(100000, 100000, 1280, 720)}; });
        // Another page and back: the saved layout is restored with the Inspector outside every screen.
        QVERIFY(shell->switchTo(Workspace::Compose));
        settle(w);
        QVERIFY(shell->switchTo(Workspace::Edit));
        settle(w);
        QVERIFY2(insp->isFloating(), qPrintable(where()));
        QVERIFY2(dockOutOfReach(insp), qPrintable(where()));
        // The show-panel command brings it back into the window.
        w.showPanel(QStringLiteral("dockInspector"));
        settle(w);
        QVERIFY(insp->isVisible());
        QVERIFY(!insp->isFloating());
        QVERIFY(!dockOutOfReach(insp));
        QVERIFY(w.statusBar()->currentMessage().contains("outside every screen"));
        setUsableScreenAreasForTest({});
        // A floating panel that is on a screen keeps its place.
        insp->setFloating(true);
        const QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
        const QPoint at = screen.topLeft() + QPoint(40, 40);
        insp->move(at);
        QCoreApplication::processEvents();
        const QRect before = insp->frameGeometry();
        w.showPanel(QStringLiteral("dockInspector"));
        settle(w);
        QVERIFY(insp->isFloating());
        QCOMPARE(insp->frameGeometry().topLeft(), before.topLeft());
        insp->setFloating(false);
    }

    void resetLeavesOtherLayouts() {
        QTemporaryDir d;
        const QString ini = d.filePath("settings.ini");
        MainWindow w(opts(d.path()));
        w.resize(1280, 720);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        settle(w);
        auto* shell = w.studioShell();
        QVERIFY(shell->setLevel(Level::Professional));
        // Saved layouts on the Edit page (with its split sizes) and on the Compose page.
        QVERIFY(shell->switchTo(Workspace::Edit));
        settle(w);
        shell->saveCurrentLayout();
        shell->saveEditSplitter();
        QVERIFY(shell->switchTo(Workspace::Compose));
        settle(w);
        shell->saveCurrentLayout();
        const auto editLayout = shell::layoutSettingKey(Workspace::Edit, Level::Professional);
        const auto composeLayout = shell::layoutSettingKey(Workspace::Compose, Level::Professional);
        const auto split = shell::editSplitterSettingKey(Level::Professional);
        const QByteArray editBefore = value(ini, editLayout);
        const QByteArray splitBefore = value(ini, split);
        QVERIFY(!editBefore.isEmpty());
        QVERIFY(!splitBefore.isEmpty());
        QVERIFY(!value(ini, composeLayout).isEmpty());
        // Reset on the Compose page: only the Compose layout is forgotten.
        auto* reset = w.findChild<QAction*>(QStringLiteral("actionResetLayout"));
        QVERIFY(reset);
        reset->trigger();
        settle(w);
        QVERIFY(value(ini, composeLayout).isEmpty());
        QCOMPARE(value(ini, editLayout), editBefore);
        QCOMPARE(value(ini, split), splitBefore);
        // Reset on the Edit page forgets its arrangement and its split sizes.
        QVERIFY(shell->switchTo(Workspace::Edit));
        settle(w);
        reset->trigger();
        settle(w);
        QVERIFY(value(ini, editLayout).isEmpty());
        QVERIFY(value(ini, split).isEmpty());
    }
};

MG_QTEST_MAIN(test_dock_reach, TestDockReach)
#include "test_dock_reach.moc"
