// MG-538 shortcut help (offscreen). Help > Keyboard reference (F1) lists every live binding of the keyboard action
// map. Keys are shown in native, translated names: with the German Qt translation, Ctrl reads "Strg". The access path
// and the fixed widget keys are listed too; the piano-roll rows equal the keyboard.md table. Search filters by words.
// Remapping and clearing update the open reference and the command tooltips at once.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QLibraryInfo>
#include <QLineEdit>
#include <QListWidget>
#include <QWindow>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTranslator>
#include <QtTest>

#include "composer_workbench.h"
#include "keymap.h"
#include "mainwindow.h"
#include "shortcut_help.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
int rowOf(KeyboardReferenceDialog* d, const QString& id) {
    for (int r = 0; r < d->table()->rowCount(); ++r)
        if (d->table()->item(r, 1)->data(Qt::UserRole).toString() == id) return r;
    return -1;
}
}  // namespace

class TestShortcutHelp : public QObject {
    Q_OBJECT
private slots:
    void rowsMatchLiveMap();
    void rollRowsMatchKeyboardDoc();
    void searchFilters();
    void remapUpdatesReferenceAndHints();
    void keysFollowLocale();
    void downMovesToResults();     // MG-568 follow-up (KJ-F5/F6)
    void focusReturnsOnClose();    // MG-568 follow-up (KJ-F7)
};

void TestShortcutHelp::rowsMatchLiveMap() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    auto* open = w.findChild<QAction*>("actionKeyboardReference");
    QVERIFY(open);
    QCOMPARE(open->shortcut(), QKeySequence(Qt::Key_F1));
    open->trigger();
    KeyboardReferenceDialog* ref = w.keyboardReference();
    QVERIFY(ref && ref->isVisible() && !ref->isModal());
    const KeyActionMap* map = w.keyActionMap();
    QCOMPARE(ref->totalRows(), int(map->bindings().size() + fixedKeyRows().size()));
    QSet<QString> seen;
    for (const KeyBinding& b : map->bindings()) {
        const int r = rowOf(ref, b.id);
        QVERIFY2(r >= 0, qPrintable(b.id));
        QVERIFY2(!seen.contains(b.id), qPrintable(b.id));
        seen.insert(b.id);
        const QString keys = b.key.isEmpty() ? QStringLiteral("none") : b.key.toString(QKeySequence::NativeText);
        QCOMPARE(ref->table()->item(r, 2)->text(), keys);
        QCOMPARE(ref->table()->item(r, 3)->text(), b.accessPath);
    }
    QCOMPARE(ref->table()->item(rowOf(ref, QStringLiteral("actionKeyboardReference")), 2)->text(), QStringLiteral("F1"));
}

void TestShortcutHelp::rollRowsMatchKeyboardDoc() {
    QFile f(QString(MG_FIXTURE_DIR) + "/../../tools/repo_check/data/ux/keyboard.md");
    QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
    QList<QPair<QString, QString>> doc;
    bool inRoll = false;
    for (const QString& line : QString::fromUtf8(f.readAll()).split('\n')) {
        if (line.startsWith("## ")) inRoll = line.startsWith("## Layered piano roll");
        if (!inRoll || !line.startsWith("| ") || line.startsWith("| Operation") || line.startsWith("|---")) continue;
        const QStringList cells = line.split('|');
        doc.append({cells[1].trimmed(), cells[2].trimmed()});
    }
    QList<QPair<QString, QString>> rows;
    for (const auto& r : fixedKeyRows())
        if (r.section == QStringLiteral("Piano roll")) rows.append({r.command, r.keys});
    QCOMPARE(rows, doc);
    QCOMPARE(rows.size(), 29);  // MG-2218: N and Shift+N
}

void TestShortcutHelp::searchFilters() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.findChild<QAction*>("actionKeyboardReference")->trigger();
    KeyboardReferenceDialog* ref = w.keyboardReference();
    const int total = ref->totalRows();
    QCOMPARE(ref->visibleRows(), total);
    ref->setQuery(QStringLiteral("SAVE"));
    QVERIFY(ref->visibleRows() > 0 && ref->visibleRows() < total);
    for (int r = 0; r < ref->table()->rowCount(); ++r) {
        if (ref->table()->isRowHidden(r)) continue;
        QString all;
        for (int c = 0; c < 4; ++c) all += ref->table()->item(r, c)->text() + QLatin1Char(' ');
        QVERIFY2(all.contains(QStringLiteral("save"), Qt::CaseInsensitive), qPrintable(all));
    }
    // All words must match. "piano velocity" alone also finds the two velocity-lane rows of MG-1556 and MG-1560.
    ref->setQuery(QStringLiteral("piano velocity"));
    QCOMPARE(ref->visibleRows(), 3);
    ref->setQuery(QStringLiteral("piano velocity steps"));
    QCOMPARE(ref->visibleRows(), 1);
    ref->setQuery(QStringLiteral("piano velocity ramp"));
    QCOMPARE(ref->visibleRows(), 2);
    ref->setQuery(QStringLiteral("zzzz"));
    QCOMPARE(ref->visibleRows(), 0);
    QCOMPARE(ref->countText(), QStringLiteral("0 of %1 commands shown").arg(total));
    QVERIFY(ref->search()->accessibleName().contains(QStringLiteral("Search")));
}

void TestShortcutHelp::remapUpdatesReferenceAndHints() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.findChild<QAction*>("actionKeyboardReference")->trigger();
    KeyboardReferenceDialog* ref = w.keyboardReference();
    auto* save = w.findChild<QAction*>("actionSave");
    QCOMPARE(save->toolTip(), QStringLiteral("Save (%1)").arg(QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText)));
    KeyActionMap* map = w.keyActionMap();
    const QKeySequence key(Qt::CTRL | Qt::SHIFT | Qt::Key_F12);
    QVERIFY(map->assign(QStringLiteral("actionAbout"), key).ok);
    auto* about = w.findChild<QAction*>("actionAbout");
    QCOMPARE(about->toolTip(), QStringLiteral("About (%1)").arg(key.toString(QKeySequence::NativeText)));
    QCOMPARE(ref->table()->item(rowOf(ref, QStringLiteral("actionAbout")), 2)->text(), key.toString(QKeySequence::NativeText));
    QVERIFY(map->clear(QStringLiteral("actionAbout")).ok);
    QCOMPARE(about->toolTip(), QStringLiteral("About"));
    QCOMPARE(ref->table()->item(rowOf(ref, QStringLiteral("actionAbout")), 2)->text(), QStringLiteral("none"));
    // A custom tooltip is left alone.
    auto* quit = w.findChild<QAction*>("actionQuit");
    quit->setToolTip(QStringLiteral("Leave the studio"));
    map->resetAll();
    QCOMPARE(quit->toolTip(), QStringLiteral("Leave the studio"));
}

void TestShortcutHelp::keysFollowLocale() {
    QTranslator de;
    const QString dir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (!de.load(QStringLiteral("qtbase_de"), dir)) QSKIP("qtbase_de translation not shipped with this Qt kit");
    QVERIFY(QCoreApplication::installTranslator(&de));
    {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.findChild<QAction*>("actionKeyboardReference")->trigger();
        KeyboardReferenceDialog* ref = w.keyboardReference();
        const QString saveKeys = ref->table()->item(rowOf(ref, QStringLiteral("actionSave")), 2)->text();
        QCOMPARE(saveKeys, QKeySequence(QKeySequence::Save).toString(QKeySequence::NativeText));
#ifndef Q_OS_MACOS
        // MAC-TEST-022: macOS native key text is the untranslated symbol form (for example ⌘S), so the German "Strg"
        // appears only on other platforms; the native comparison above holds everywhere.
        QVERIFY2(saveKeys.contains(QStringLiteral("Strg")), qPrintable(saveKeys));
        QVERIFY(w.findChild<QAction*>("actionSave")->toolTip().contains(QStringLiteral("Strg")));
#else
        QVERIFY(w.findChild<QAction*>("actionSave")->toolTip().contains(saveKeys));
#endif
    }
    QCoreApplication::removeTranslator(&de);
}

// MG-568 follow-up (KJ-F5/F6, MG-540 NR5 step 2): Down in the search field moves focus to the results table, onto the
// first row that the filter shows; with no row shown, focus stays in the field.
void TestShortcutHelp::downMovesToResults() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.findChild<QAction*>("actionKeyboardReference")->trigger();
    KeyboardReferenceDialog* ref = w.keyboardReference();
    QVERIFY(ref && ref->isVisible());
    QTest::keyClicks(ref->search(), QStringLiteral("zzzz"));
    QCOMPARE(ref->visibleRows(), 0);
    QTest::keyClick(ref->search(), Qt::Key_Down);
    QVERIFY(ref->search()->hasFocus() || ref->focusWidget() == ref->search());
    ref->search()->clear();
    QTest::keyClicks(ref->search(), QStringLiteral("save"));
    QVERIFY(ref->visibleRows() > 0 && ref->visibleRows() < ref->totalRows());
    QTest::keyClick(ref->search(), Qt::Key_Down);
    QCOMPARE(ref->focusWidget(), static_cast<QWidget*>(ref->table()));
    const int row = ref->table()->currentRow();
    QVERIFY(row >= 0);
    QVERIFY(!ref->table()->isRowHidden(row));
    for (int r = 0; r < row; ++r) QVERIFY2(ref->table()->isRowHidden(r), "the first shown row is current");
}

// MG-568 follow-up (KJ-F7, MG-540 NR5 step 3): the reference remembers the control that had focus when it was opened
// and gives focus back to it when it closes (Escape), in the classic window too.
void TestShortcutHelp::focusReturnsOnClose() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.findChild<QAction*>("actionComposerWorkbench")->trigger();
    QListWidget* list = w.composerWorkbench()->proposalList();
    list->setFocus(Qt::TabFocusReason);
    QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(list));
    QTest::keyClick(list, Qt::Key_F1);
    KeyboardReferenceDialog* ref = w.keyboardReference();
    QVERIFY(ref && ref->isVisible());
    QCOMPARE(ref->returnFocusWidget(), static_cast<QWidget*>(list));
    ref->activateWindow();
    if (QWindow* h = ref->windowHandle()) h->requestActivate();
    (void)QTest::qWaitForWindowActive(ref, 2000);
    QTest::keyClick(ref->search(), Qt::Key_Escape);
    QVERIFY(!ref->isVisible());
    w.activateWindow();  // offscreen does not hand activation back when a window closes (a desktop does)
    (void)QTest::qWaitForWindowActive(&w, 2000);
    QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(list));
    QCOMPARE(w.focusWidget(), static_cast<QWidget*>(list));
}

MG_QTEST_MAIN(test_shortcut_help, TestShortcutHelp)
#include "test_shortcut_help.moc"
