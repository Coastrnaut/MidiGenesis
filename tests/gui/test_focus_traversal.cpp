// MG-528 focus traversal: no keyboard traps (window and studio dialogs), region-ordered Tab path, F6/Shift+F6 pane
// jumps, visible focus outline on the custom canvases, no context change on focus (offscreen; RUN_SERIAL).
// Automation only: it shows the focus paths exist in Qt, not that any person finds them usable.
#include "mg_test_main.h"
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QtTest>

#include "focus_traversal.h"
#include "keymap.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
void showActive(QWidget& w) {
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
}
void loadSong(MainWindow& w) {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "verse:4,chorus:4";
    r.seed = 3;
    w.document()->setComposition(gen::composeSong(r).value(), "t");
    settle();
}
QString describe(const QWidget* w) {
    return w ? QString("%1 '%2' (%3)").arg(w->metaObject()->className(), w->objectName(), w->accessibleName()) : QString("none");
}
int visibleTopLevels() {
    int n = 0;
    for (auto* t : QApplication::topLevelWidgets())
        if (t->isVisible()) ++n;
    return n;
}
// Every focus target inside root that is visible and enabled; Tab and Shift+Tab must each move focus away.
int scanForTraps(QWidget* root, QStringList& traps) {
    int scanned = 0;
    QList<QWidget*> targets;
    for (QWidget* c : root->findChildren<QWidget*>()) {
        if (!c->isVisible() || !c->isEnabled() || (c->focusPolicy() & Qt::TabFocus) != Qt::TabFocus || c->focusProxy()) continue;
        if (c->window() != root->window()) continue;
        targets << c;
    }
    for (QWidget* c : targets) {
        if (!c->isVisible()) continue;
        c->setFocus(Qt::TabFocusReason);
        settle();
        QWidget* start = QApplication::focusWidget();
        if (!start) continue;
        ++scanned;
        QTest::keyClick(start, Qt::Key_Tab);
        settle();
        QWidget* after = QApplication::focusWidget();
        if (after == start) traps << "Tab: " + describe(start);
        start->setFocus(Qt::TabFocusReason);
        settle();
        QTest::keyClick(start, Qt::Key_Tab, Qt::ShiftModifier);
        settle();
        if (QApplication::focusWidget() == start) traps << "Shift+Tab: " + describe(start);
    }
    return scanned;
}
}  // namespace

class TestFocusTraversal : public QObject {
    Q_OBJECT
private slots:
    void defaultRegionsAndDocumentedOrder() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        loadSong(w);
        FocusNavigator* nav = w.focusNavigator();
        QVERIFY(nav);
        QStringList ids;
        for (const auto& r : nav->regions()) ids << r.id;
        QCOMPARE(ids, QStringList({"dockTracks", "timeline", "pianoRollArea", "dockChords", "dockLibrary", "dockJobs"}));
        // docs/round3/ux/keyboard.md "Focus regions" table equals the live default order.
        QFile f(QString(MG_FIXTURE_DIR) + "/../../docs/round3/ux/keyboard.md");
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        QStringList documented;
        bool inSection = false;
        for (const QString& line : QString::fromUtf8(f.readAll()).split('\n')) {
            if (line.startsWith("## ")) inSection = line.startsWith("## Focus regions");
            if (!inSection) continue;
            static const QRegularExpression row(R"(^\| (\d+) \| `([A-Za-z]+)` \|)");
            const auto m = row.match(line);
            if (m.hasMatch()) documented << m.captured(2);
        }
        QCOMPARE(documented, ids);
    }
    void tabCycleFollowsRegionOrder() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        loadSong(w);
        FocusNavigator* nav = w.focusNavigator();
        const QList<QWidget*> seq = nav->tabSequence();
        QVERIFY(seq.size() > 10);
        seq.front()->setFocus(Qt::TabFocusReason);
        settle();
        QWidget* start = QApplication::focusWidget();
        QCOMPARE(nav->regionOf(start), QString("dockTracks"));
        const int topLevels = visibleTopLevels();
        QStringList visited;
        for (int i = 0; i < seq.size(); ++i) {
            const QString r = nav->regionOf(QApplication::focusWidget());
            if (visited.isEmpty() || visited.back() != r) visited << r;
            QVERIFY2(!QApplication::focusWidget()->visibleRegion().isEmpty(), qPrintable("focused control not visible: " + describe(QApplication::focusWidget())));
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            settle();
        }
        QCOMPARE(QApplication::focusWidget(), start);  // one full cycle returns to the start
        QStringList ids;
        for (const auto& r : nav->regions()) ids << r.id;
        QCOMPARE(visited, ids);  // each region once, contiguous, in the documented order
        // Backwards: Shift+Tab from the start lands in the last region.
        QTest::keyClick(start, Qt::Key_Tab, Qt::ShiftModifier);
        settle();
        QCOMPARE(nav->regionOf(QApplication::focusWidget()), ids.back());
        QCOMPARE(visibleTopLevels(), topLevels);  // focus movement opened nothing
        QVERIFY(!w.player()->isPlaying());
        QTest::qWait(0);
        qInfo("tab path: %lld controls, regions %s", static_cast<long long>(seq.size()), qPrintable(visited.join(" > ")));
    }
    void f6CyclesRegions() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        loadSong(w);
        FocusNavigator* nav = w.focusNavigator();
        QStringList ids;
        for (const auto& r : nav->regions()) ids << r.id;
        nav->tabSequence().front()->setFocus(Qt::TabFocusReason);
        settle();
        QStringList forward{nav->regionOf(QApplication::focusWidget())};
        for (int i = 0; i < ids.size(); ++i) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6);
            settle();
            forward << nav->regionOf(QApplication::focusWidget());
        }
        QStringList expected = ids;
        expected << ids.front();  // wraps
        QCOMPARE(forward, expected);
        QStringList backward;
        for (int i = 0; i < ids.size(); ++i) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6, Qt::ShiftModifier);
            settle();
            backward << nav->regionOf(QApplication::focusWidget());
        }
        QStringList rev;
        for (int i = ids.size() - 1; i >= 0; --i) rev << ids[i];
        QCOMPARE(backward, rev);
        // The commands are in the View menu and in the action map, with no conflict.
        KeyActionMap* m = w.keyActionMap();
        QCOMPARE(m->find("actionNextPanel")->key, QKeySequence(Qt::Key_F6));
        QCOMPARE(m->find("actionPreviousPanel")->key, QKeySequence(Qt::SHIFT | Qt::Key_F6));
        QVERIFY(m->conflicts().isEmpty());
        // From a floating panel, F6 returns to the main window's regions; the floating panel is not a region.
        auto* jobs = w.findChild<QDockWidget*>("dockJobs");
        jobs->setFloating(true);
        settle();
        showActive(*jobs);
        QWidget* inJobs = nullptr;
        for (QWidget* c : jobs->findChildren<QWidget*>())
            if (c->isVisible() && (c->focusPolicy() & Qt::TabFocus) == Qt::TabFocus) { inJobs = c; break; }
        QVERIFY(inJobs);
        inJobs->setFocus(Qt::TabFocusReason);
        settle();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_F6);
        settle();
        QCOMPARE(nav->regionOf(QApplication::focusWidget()), nav->regions().front().id);
        for (const auto& r : nav->regions()) QVERIFY(r.id != "dockJobs");
        jobs->setFloating(false);
        settle();
        // Closing a panel removes its region; F6 skips it.
        w.findChild<QDockWidget*>("dockChords")->close();
        settle();
        ids.clear();
        for (const auto& r : nav->regions()) ids << r.id;
        QVERIFY(!ids.contains("dockChords"));
        QCOMPARE(ids.size(), 5);
    }
    void noKeyboardTrapsInWindow() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        loadSong(w);
        const int topLevels = visibleTopLevels();
        QStringList traps;
        int scanned = scanForTraps(&w, traps);
        // Raise every tabbed panel in turn so the controls of hidden tabs are scanned too.
        for (auto* dock : w.findChildren<QDockWidget*>()) {
            if (w.tabifiedDockWidgets(dock).isEmpty()) continue;
            dock->raise();
            settle();
            scanned += scanForTraps(dock, traps);
        }
        QVERIFY2(traps.isEmpty(), qPrintable(traps.join("\n")));
        QVERIFY(scanned > 150);
        QCOMPARE(visibleTopLevels(), topLevels);
        QVERIFY(!w.player()->isPlaying());
        // Text areas move focus on Tab; item views leave on Tab.
        for (auto* t : w.findChildren<QPlainTextEdit*>()) QVERIFY2(t->tabChangesFocus(), qPrintable(describe(t)));
        for (auto* t : w.findChildren<QTextEdit*>()) QVERIFY2(t->tabChangesFocus(), qPrintable(describe(t)));
        for (auto* v : w.findChildren<QAbstractItemView*>()) QVERIFY2(!v->tabKeyNavigation(), qPrintable(describe(v)));
        qInfo("window trap scan: %d focus stops, 0 traps", scanned);
    }
    void noKeyboardTrapsInDialogs() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        CompositionWizard wizard(&w);
        KeyboardShortcutsDialog shortcuts(w.keyActionMap(), &w);
        int total = 0;
        for (QDialog* dlg : std::initializer_list<QDialog*>{&wizard, w.extensionsDialog(), &shortcuts}) {
            showActive(*dlg);
            QStringList traps;
            const int n = scanForTraps(dlg, traps);
            QVERIFY2(traps.isEmpty(), qPrintable(QString(dlg->metaObject()->className()) + ": " + traps.join("; ")));
            QVERIFY2(n >= 3, dlg->metaObject()->className());
            total += n;
            dlg->hide();
        }
        qInfo("dialog trap scan: %d focus stops, 0 traps", total);
    }
    void canvasesShowFocusOutline() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        loadSong(w);
        for (QWidget* canvas : std::initializer_list<QWidget*>{w.timeline(), w.pianoRoll()}) {
            QWidget* other = canvas == w.timeline() ? static_cast<QWidget*>(w.pianoRoll()) : static_cast<QWidget*>(w.timeline());
            other->setFocus();
            settle();
            QVERIFY(!canvas->hasFocus());
            const QImage off = canvas->grab().toImage();
            canvas->setFocus();
            settle();
            QVERIFY(canvas->hasFocus());
            const QImage on = canvas->grab().toImage();
            const QColor hl = canvas->palette().color(QPalette::Highlight);
            const qreal dpr = on.devicePixelRatio();
            const int y = static_cast<int>(on.height() / 2), x = static_cast<int>(on.width() / 2);
            // 2 px (device-independent) band on the left and top edges is the highlight colour only when focused.
            for (int k = 0; k < static_cast<int>(2 * dpr); ++k) {
                QCOMPARE(QColor(on.pixel(k, y)).rgb(), hl.rgb());
                QCOMPARE(QColor(on.pixel(x, k)).rgb(), hl.rgb());
                QVERIFY2(QColor(off.pixel(k, y)).rgb() != hl.rgb() || QColor(off.pixel(x, k)).rgb() != hl.rgb(), canvas->metaObject()->className());
            }
        }
    }
};

MG_QTEST_MAIN(test_focus_traversal, TestFocusTraversal)
#include "test_focus_traversal.moc"
