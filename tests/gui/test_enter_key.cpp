// MG-3525: Return and the Enter key of the number pad run the action of the current row in the instrument browser, the tree of the Panels
// tab, the recent songs of the start screen and the results of the settings search (offscreen). A planted list that ignores Enter makes
// the same check fail.
#include "mg_test_main.h"

#include <QApplication>
#include <QDir>
#include <QDockWidget>
#include <QKeyEvent>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <functional>

#include "instrument_browser.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/shell/start_screen.h"
#include "panels_tab.h"
#include "settings_window.h"
#include "start_screen.h"
#include "studio_shell.h"

#include "mac_enter_activates.h"

using namespace mg;
using namespace mg::gui;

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
    return o;
}

// Gives the view the keyboard focus and presses the key once. True when that made ran() true.
bool enterRuns(QAbstractItemView* view, Qt::Key key, const std::function<bool()>& ran) {
    view->window()->activateWindow();
    if (!QTest::qWaitForWindowActive(view->window())) return false;
    view->setFocus();
    if (QApplication::focusWidget() != view || !view->currentIndex().isValid() || ran()) return false;
    QTest::keyClick(view, key, key == Qt::Key_Enter ? Qt::KeypadModifier : Qt::NoModifier);
    return QTest::qWaitFor(ran, 2000);
}

bool focusIsIn(const QWidget* area) {
    const QWidget* f = QApplication::focusWidget();
    return area && f && (f == area || area->isAncestorOf(f));
}

// The planted fault: a list that swallows Enter.
class DeafList : public QListWidget {
protected:
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() != Qt::Key_Return && e->key() != Qt::Key_Enter) QListWidget::keyPressEvent(e);
    }
};
}  // namespace

class TestEnterKey : public QObject {
    Q_OBJECT
private slots:
    void instrumentBrowser_data() { keys(); }
    void instrumentBrowser();
    void panelsTree_data() { keys(); }
    void panelsTree();
    void startScreen_data() { keys(); }
    void startScreen();
    void settingsResults_data() { keys(); }
    void settingsResults();
    void deafListFails_data() { keys(); }
    void deafListFails();

private:
    void keys() {
        QTest::addColumn<int>("key");
        QTest::newRow("Return") << int(Qt::Key_Return);
        QTest::newRow("Enter") << int(Qt::Key_Enter);
    }
    static Qt::Key key() {
        QFETCH(int, key);
        return Qt::Key(key);
    }
};

void TestEnterKey::instrumentBrowser() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    auto* dock = w.findChild<QDockWidget*>("instrumentBrowserDock");
    QVERIFY(dock);
    dock->setFloating(true);  // its own window: no page or tab decides whether it is visible
    dock->show();
    InstrumentBrowserPanel* b = w.instrumentBrowser();
    QVERIFY(b->selectProgram(40));
    auto* list = b->findChild<QListWidget*>("instrumentResults");
    QVERIFY(list);
    QVERIFY(enterRuns(list, key(), [&] { return b->previewCount() == 1; }));
    b->stopPreview();
}

void TestEnterKey::panelsTree() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    w.studioShell()->showTopTab(shell::TopTab::Panels);
    PanelsTab* p = w.studioShell()->panelsTab();
    QTreeWidgetItem* panel = nullptr;
    for (QTreeWidgetItemIterator it(p->tree()); *it && !panel; ++it)
        if ((*it)->parent() && (*it)->text(0) == p->findAnchor("dock:dockMgl")->name) panel = *it;
    QVERIFY(panel);
    p->tree()->setCurrentItem(panel);  // selecting a row opens the panel; Enter goes into it
    QVERIFY(enterRuns(p->tree(), key(), [&] { return focusIsIn(p->host()); }));
    QCOMPARE(p->currentPanel(), QStringLiteral("dock:dockMgl"));
}

void TestEnterKey::startScreen() {
    QTemporaryDir d, song;
    QVERIFY(StudioDocument::writeSongFolder(song.path(), "Recent", [](ws::WorkspaceService&) { return okStatus(); }).ok());
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue(QString::fromUtf8(shell::kStartRecentKey.data(), int(shell::kStartRecentKey.size())), song.path());
    }
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StartScreenDialog* s = w.studioShell()->showStartScreenOnLaunch(false);
    QVERIFY(s && QTest::qWaitForWindowExposed(s));
    s->recentList()->setCurrentRow(0);
    QVERIFY(enterRuns(s->recentList(), key(), [&] { return w.document()->attached(); }));
    QCOMPARE(QDir(w.document()->workspaceFolder()).canonicalPath(), QDir(song.path()).canonicalPath());
}

void TestEnterKey::settingsResults() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    SettingsWindow* sw = settingsWindowFor(&w);
    QVERIFY(sw && sw->openSection("advanced"));
    QCOMPARE(sw->search("reduce motion"), QStringList{"appearance.motion"});
    sw->results()->setCurrentRow(0);
    QVERIFY(enterRuns(sw->results(), key(), [&] { return focusIsIn(sw->entryWidget("appearance.motion")); }));
    QCOMPARE(sw->currentSection(), QStringLiteral("appearance"));
    sw->close();
}

void TestEnterKey::deafListFails() {
    const auto check = [](QListWidget& list) {
        int runs = 0;
        QObject::connect(&list, &QListWidget::itemActivated, &list, [&runs] { ++runs; });
        list.addItem("row");
        list.setCurrentRow(0);
        list.show();
        return enterRuns(&list, key(), [&runs] { return runs == 1; });
    };
    QListWidget good;
#ifdef Q_OS_MACOS
    enterActivates(&good);
#endif
    QVERIFY(check(good));
    DeafList deaf;
    QVERIFY(!check(deaf));
}

MG_QTEST_MAIN(test_enter_key, TestEnterKey)
#include "test_enter_key.moc"
