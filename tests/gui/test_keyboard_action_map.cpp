// MG-527 keyboard action map: conflict analysis, keyboard reachability of every critical command, panel reopening,
// editable bindings with refusals and persistence (offscreen; studio window: qt-offscreen lock).
// Automation only: this shows the key paths exist and work in Qt, not that any person finds them usable.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "command_palette.h"
#include "keymap.h"
#include "mainwindow.h"
#include "motion_prefs.h"
#include "shortcut_help.h"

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
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }
KeyBinding bind(const QString& id, const QString& scope, const QString& key) {
    KeyBinding b;
    b.id = id;
    b.label = id;
    b.scope = scope;
    b.defaultKey = b.key = QKeySequence::fromString(key, QKeySequence::PortableText);
    return b;
}
bool hasKind(const QList<KeyConflict>& cs, ConflictKind k, const QString& a, const QString& b) {
    for (const auto& c : cs)
        if (c.kind == k && c.ids.contains(a) && c.ids.contains(b)) return true;
    return false;
}
void showActive(QWidget& w) {
    w.show();
    w.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&w));
}
#ifndef Q_OS_MACOS
// Drives an access-key path such as "Alt+V, P, T" with key events only (menu bar, then the open popups).
void driveAccessPath(QMainWindow& w, const QString& path) {
    const QStringList parts = path.split(QStringLiteral(", "));
    QVERIFY2(parts.size() >= 2 && parts.front().startsWith("Alt+"), qPrintable(path));
    const QKeySequence first = QKeySequence::fromString(parts.front(), QKeySequence::PortableText);
    QTest::keyClick(w.menuBar(), static_cast<Qt::Key>(first[0].key()), Qt::AltModifier);
    settle();
    // F6-5: under Linux offscreen (Fusion) Alt+<access key> only highlights the menu title and opens no menu; the
    // keyboard then opens the highlighted menu with Down, as on a desktop menu bar. Where the access key already opened
    // the menu (Windows) this step does not run, so the Windows path is unchanged.
    if (!QApplication::activePopupWidget() && w.menuBar()->activeAction()) {
        QTest::keyClick(w.menuBar(), Qt::Key_Down);
        settle();
    }
    for (int i = 1; i < parts.size(); ++i) {
        QWidget* popup = QApplication::activePopupWidget();
        QVERIFY2(popup, qPrintable(QString("no open menu at step %1 of %2").arg(i).arg(path)));
        QTest::keyClick(popup, static_cast<Qt::Key>(QKeySequence::fromString(parts[i])[0].key()));
        settle();
        // F6-5: a submenu reached by its access key opens after the style's submenu delay under Linux offscreen
        // (Fusion); wait for it before the next key. Where it opened at once (Windows) the wait returns immediately.
        if (auto* m = qobject_cast<QMenu*>(popup); m && QApplication::activePopupWidget() == m && m->activeAction() &&
                                                    m->activeAction()->menu())
            (void)QTest::qWaitFor([m] { return QApplication::activePopupWidget() != m; }, 2000);  // the next step checks it
    }
    QVERIFY2(!QApplication::activePopupWidget(), qPrintable("menu still open after " + path));
}
#else
// MAC-TEST-022 (PM default 2026-12-07): macOS menus have no Alt access keys, so a command is reached the platform way:
// the command palette (its own shortcut), the command's label typed as the query, Down to its row, Return.
void driveKeyboardPath(QMainWindow& w, const QString& actionId) {
    QAction* palette = w.findChild<QAction*>(QStringLiteral("actionCommandPalette"));
    QAction* target = w.findChild<QAction*>(actionId);
    QVERIFY2(palette && !palette->shortcut().isEmpty() && target, qPrintable(actionId));
    w.activateWindow();
    w.setFocus();
    QTest::keySequence(&w, palette->shortcut());
    settle();
    auto* p = w.findChild<mg::gui::CommandPalette*>(QStringLiteral("commandPalette"));
    QVERIFY2(p && p->isVisible(), qPrintable("command palette did not open for " + actionId));
    QTest::keyClicks(p->query(), target->text().remove(QLatin1Char('&')).remove(QStringLiteral("...")));
    const auto matches = mg::shell::searchPalette(p->entries(), p->query()->text().toStdString());
    int row = -1;
    // The command's own entry first; otherwise an available entry that reaches it (a panel entry lists its command).
    const std::string want = actionId.toStdString();
    for (int pass = 0; pass < 2 && row < 0; ++pass)
        for (int i = 0; i < static_cast<int>(matches.size()) && row < 0; ++i) {
            const auto& e = p->entries()[matches[static_cast<std::size_t>(i)].index];
            const bool reaches = pass == 0 ? e.id == want : std::find(e.commandIds.begin(), e.commandIds.end(), want) != e.commandIds.end();
            if (reaches && e.available) row = i;
        }
    QVERIFY2(row >= 0, qPrintable(actionId + " not found in the command palette"));
    for (int i = 0; i < row; ++i) QTest::keyClick(p->query(), Qt::Key_Down);
    QTest::keyClick(p->query(), Qt::Key_Return);
    settle();
    QVERIFY2(!p->isVisible(), qPrintable("command palette still open after " + actionId + ": " + p->status()->text()));
}
#endif
}  // namespace

class TestKeyboardActionMap : public QObject {
    Q_OBJECT
private slots:
    void conflictKindsAreDetected() {
        QList<KeyBinding> b{bind("a", "window", "Ctrl+K"), bind("b", "window", "Ctrl+K"),          // duplicate window keys
                            bind("p1", "panel:one", "Alt+P"), bind("p2", "panel:two", "Alt+P"),    // different panels: fine
                            bind("p3", "panel:one", "Ctrl+K"),                                     // panel vs window: conflict
                            bind("p4", "panel:two", "Alt+E")};                                     // shadows the Edit menu
        QList<AccessKey> k{{"menubar", "menu:File", "F"}, {"menubar", "menu:Edit", "E"}, {"menubar", "menu:Tools", "T"},
                           {"menubar", "menu:Transport", "T"}, {"File", "action:x", "S"}, {"File", "action:y", "S"}};
        const auto cs = findConflicts(b, k);
        QVERIFY(hasKind(cs, ConflictKind::DuplicateKey, "a", "b"));
        QVERIFY(hasKind(cs, ConflictKind::DuplicateKey, "a", "p3"));
        QVERIFY(!hasKind(cs, ConflictKind::DuplicateKey, "p1", "p2"));
        QVERIFY(hasKind(cs, ConflictKind::ShadowsMenuAccessKey, "p4", "menu:Edit"));
        QVERIFY(hasKind(cs, ConflictKind::DuplicateMenuBarAccessKey, "menu:Tools", "menu:Transport"));
        QVERIFY(hasKind(cs, ConflictKind::DuplicateMenuAccessKey, "action:x", "action:y"));
        for (const auto& c : cs) QVERIFY2(!c.reason.isEmpty(), "every conflict carries a reason");
        QVERIFY(scopesOverlap("window", "panel:x"));
        QVERIFY(scopesOverlap("panel:x", "panel:x"));
        QVERIFY(!scopesOverlap("panel:x", "panel:y"));
    }
    void reservedKeys() {
        for (const char* k : {"Tab", "Shift+Tab", "Backtab", "Esc", "F6", "Shift+F6", "F10", "Alt+F4", "Ctrl+Tab"})
            QVERIFY2(isReservedKey(QKeySequence::fromString(k, QKeySequence::PortableText)), k);
        QVERIFY(!isReservedKey(QKeySequence::fromString("Ctrl+K", QKeySequence::PortableText)));
    }
    void defaultMapHasNoConflictsAndKnownFixes() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        KeyActionMap* m = w.keyActionMap();
        QVERIFY(m);
        const auto cs = m->conflicts();
        QStringList why;
        for (const auto& c : cs) why << c.reason;
        QVERIFY2(cs.isEmpty(), qPrintable(why.join("; ")));
        // The two baseline conflicts are fixed: Transport moved to Alt+N, the Generators export to Alt+X.
        QStringList bar;
        for (const auto& k : m->accessKeys())
            if (k.scope == "menubar") bar << k.id + "=" + k.key;
        QVERIFY2(bar.contains("menu:Tools=T") && bar.contains("menu:Transport=N"), qPrintable(bar.join(",")));
        const KeyBinding* exp = m->find("generators.export");
        QVERIFY(exp);
        QCOMPARE(exp->key, QKeySequence(Qt::ALT | Qt::Key_X));
        QCOMPARE(exp->scope, QString("panel:dockGenerators"));
        QCOMPARE(m->find("actionQuit")->key, QKeySequence(Qt::CTRL | Qt::Key_Q));
    }
    // MG-1382: the four keys of the A/B panel exist in the Studio 2.0 window and share no key with anything else there.
    void abPanelKeysAreFree() {
        QTemporaryDir d;
        MainWindow::Options o = opts(d);
        o.shell = QStringLiteral("studio2");
        MainWindow w(o);
        const KeyActionMap* m = w.keyActionMap();
        for (const char* id : {"compare.abToggle", "compare.abPlay", "compare.abStop", "compare.abAccept"}) {
            QVERIFY2(m->find(id), id);
            for (const auto& c : m->conflicts()) QVERIFY2(!c.ids.contains(QString::fromLatin1(id)), qPrintable(c.reason));
        }
    }
    void everyCriticalCommandReachable() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        KeyActionMap* m = w.keyActionMap();
        QVERIFY2(m->unreachableCritical().isEmpty(), qPrintable(m->unreachableCritical().join(",")));
        int critical = 0;
        for (const auto& b : m->bindings()) {
            if (!b.critical) continue;
            ++critical;
            QVERIFY2(!b.accessPath.isEmpty(), qPrintable("no access-key path: " + b.id));  // every menu command, even with a key
            QVERIFY(!m->keyboardPath(b.id).isEmpty());
        }
        QVERIFY(critical >= 36);  // 23 baseline menu commands + 12 panel commands + Keyboard shortcuts
        QCOMPARE(m->find("actionSave")->accessPath, QString("Alt+F, S"));
        QCOMPARE(m->find("actionShowLibrary")->accessPath, QString("Alt+V, P, L"));
        QCOMPARE(m->find("actionPlay")->accessPath, QString("Alt+N, P"));
    }
    void panelsReopenFromKeyboard() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        const QList<QPair<QString, QString>> panels{
            {"actionShowTracks", "dockTracks"}, {"actionShowChords", "dockChords"}, {"actionShowQuality", "dockQuality"},
            {"actionShowVariations", "dockVariations"}, {"actionShowModels", "dockModels"}, {"actionShowEvaluation", "dockEvaluation"},
            {"actionShowMgl", "dockMgl"}, {"actionShowGenerators", "dockGenerators"}, {"actionShowComposerSession", "dockComposerSession"},
            {"actionShowProviderStudio", "dockProviderStudio"}, {"actionShowJobs", "dockJobs"}, {"actionShowLibrary", "dockLibrary"}};
        int menuCommands = 0;
        for (auto* d2 : w.findChildren<QDockWidget*>()) {
            bool has = false;
            for (const auto& p : panels) has = has || p.second == d2->objectName();
            has = has || d2->objectName() == "instrumentPreviewDock" || d2->objectName() == "dockComposerWorkbench"
                  || d2->objectName() == "instrumentBrowserDock" || d2->objectName() == "trackMixerDock";  // View menu commands (MG-515/516)
            QVERIFY2(has, qPrintable("dock without menu command: " + d2->objectName()));
            ++menuCommands;
        }
        QCOMPARE(menuCommands, 16);  // + instrument browser and track mixer (MG-515/516)
        for (const auto& p : panels) {
            auto* dock = w.findChild<QDockWidget*>(p.second);
            QVERIFY2(dock, qPrintable(p.second));
            dock->close();
            settle();
            QVERIFY(!dock->isVisible());
#ifndef Q_OS_MACOS
            driveAccessPath(w, w.keyActionMap()->find(p.first)->accessPath);
#else
            driveKeyboardPath(w, p.first);
#endif
            settle();
            QVERIFY2(dock->isVisible(), qPrintable(p.second + " not reopened"));
            QVERIFY2(!dock->visibleRegion().isEmpty(), qPrintable(p.second + " not raised"));
            QWidget* f = QApplication::focusWidget();
            QVERIFY2(f && dock->isAncestorOf(f), qPrintable(p.second + " did not receive keyboard focus"));
        }
    }
    void accessKeyAndShortcutDriveCommands() {
        // Pin "Show animations in Windows" on so the reduced-motion default does not follow this host's setting.
        setSystemAnimationsForTest(true);
        struct Restore { ~Restore() { setSystemAnimationsForTest(std::nullopt); } } restore;
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        w.document()->setComposition(gen::composeSong([] { gen::ComposeRequest r; r.preset = "synthwave"; r.form = "verse:4"; r.seed = 3; return r; }()).value(), "t");
        settle();
        QVERIFY(w.document()->canUndo());
        // A shortcut, typed while the timeline has focus (the action's own key, so the test follows the platform).
        w.timeline()->setFocus();
        QAction* undoAct = w.findChild<QAction*>("actionUndo");
        QSignalSpy undo(undoAct, &QAction::triggered);
        QTest::keySequence(w.timeline(), undoAct->shortcut());
        QCOMPARE(undo.count(), 1);
        // Access-key paths through the menus.
#ifndef Q_OS_MACOS
        QSignalSpy redo(w.findChild<QAction*>("actionRedo"), &QAction::triggered);
        driveAccessPath(w, w.keyActionMap()->find("actionRedo")->accessPath);  // Alt+E, R
        QCOMPARE(redo.count(), 1);
        QSignalSpy reduce(w.findChild<QAction*>("actionReducedMotion"), &QAction::triggered);
        driveAccessPath(w, "Alt+V, M");
        QCOMPARE(reduce.count(), 1);
#else
        // MAC-TEST-022: the command palette runs a command through the dispatcher (not QAction::trigger), so the
        // effect is checked instead of the action's triggered signal.
        QVERIFY(w.document()->canRedo());
        driveKeyboardPath(w, QStringLiteral("actionRedo"));
        QVERIFY(!w.document()->canRedo());
        driveKeyboardPath(w, QStringLiteral("actionReducedMotion"));
#endif
        QVERIFY(w.reducedMotion());
    }
    void assignClearResetAndRefusals() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        KeyActionMap* m = w.keyActionMap();
        QAction* play = w.findChild<QAction*>("actionPlay");
        QAction* stop = w.findChild<QAction*>("actionStop");
        auto r = m->assign("actionStop", QKeySequence(Qt::CTRL | Qt::Key_S));
        QVERIFY(!r.ok);
        QVERIFY2(r.reason.contains("Save"), qPrintable(r.reason));
        QCOMPARE(stop->shortcut(), QKeySequence(Qt::Key_Period));  // unchanged
        r = m->assign("actionStop", QKeySequence(Qt::Key_Tab));
        QVERIFY(!r.ok);
        QVERIFY2(r.reason.contains("reserved"), qPrintable(r.reason));
        r = m->assign("actionStop", QKeySequence(Qt::ALT | Qt::Key_F));
        QVERIFY(!r.ok);
        QVERIFY2(r.reason.contains("File"), qPrintable(r.reason));
        r = m->assign("actionStop", QKeySequence(Qt::ALT | Qt::Key_X));  // used only inside the Generators panel: overlaps
        QVERIFY(!r.ok);
        QVERIFY(!m->assign("noSuchCommand", QKeySequence(Qt::Key_F8)).ok);
        // A free key works and the old one no longer does.
        QSignalSpy changed(m, &KeyActionMap::bindingsChanged);
        QVERIFY(m->assign("actionPlay", QKeySequence(Qt::Key_F5)).ok);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(play->shortcut(), QKeySequence(Qt::Key_F5));
        QSignalSpy fired(play, &QAction::triggered);
        w.timeline()->setFocus();
        QTest::keyClick(w.timeline(), Qt::Key_F5);
        QCOMPARE(fired.count(), 1);
        QTest::keyClick(w.timeline(), Qt::Key_Space);
        QCOMPARE(fired.count(), 1);
        // Clearing keeps the access-key path.
        QVERIFY(m->clear("actionStop").ok);
        QVERIFY(stop->shortcut().isEmpty());
        QCOMPARE(m->keyboardPath("actionStop"), QString("Alt+N, S"));
        QVERIFY(m->unreachableCritical().isEmpty());
        m->resetAll();
        QCOMPARE(play->shortcut(), QKeySequence(Qt::Key_Space));
        QCOMPARE(stop->shortcut(), QKeySequence(Qt::Key_Period));
        // MG-528: a reserved key can go back only to the command that owns it by default.
        QVERIFY(m->clear("actionNextPanel").ok);
        QVERIFY(!m->assign("actionStop", QKeySequence(Qt::Key_F6)).ok);
        QVERIFY(m->assign("actionNextPanel", QKeySequence(Qt::Key_F6)).ok);
        // Panel shortcut: rebinding the Generators export inside its panel to a key another panel uses is fine.
        QVERIFY(m->assign("generators.export", QKeySequence(Qt::ALT | Qt::Key_J)).ok);
        QCOMPARE(m->find("generators.export")->key, QKeySequence(Qt::ALT | Qt::Key_J));
        auto* exportBtn = w.findChild<QPushButton*>("generatorExport");  // the visible label follows the binding
        QVERIFY(exportBtn);
#ifndef Q_OS_MACOS
        QVERIFY2(exportBtn->text().contains("Alt+J") && exportBtn->accessibleDescription().contains("Alt+J"), qPrintable(exportBtn->text()));
#else
        // MAC-TEST-022: native key text is the symbol form on macOS (⌥J).
        const QString nativeJ = QKeySequence(Qt::ALT | Qt::Key_J).toString(QKeySequence::NativeText);
        QVERIFY2(exportBtn->text().contains(nativeJ) && exportBtn->accessibleDescription().contains(nativeJ), qPrintable(exportBtn->text()));
#endif
        QVERIFY(!m->assign("generators.export", QKeySequence(Qt::ALT | Qt::Key_P)).ok);  // the panel's own Preview
    }
    void overridesPersistAndCorruptDataSkipped() {
        QTemporaryDir d;
        {
            MainWindow w(opts(d));
            QVERIFY(w.keyActionMap()->assign("actionPlay", QKeySequence(Qt::Key_F5)).ok);
            QVERIFY(w.keyActionMap()->clear("actionStop").ok);
        }
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            QCOMPARE(s.value("keymap/actionPlay").toString(), QString("F5"));
            QCOMPARE(s.value("keymap/actionStop").toString(), QString(""));
            QVERIFY(!s.contains("keymap/actionSave"));  // overrides only
        }
        {
            MainWindow w(opts(d));  // a second window with the same settings file stands in for a restart
            QCOMPARE(w.findChild<QAction*>("actionPlay")->shortcut(), QKeySequence(Qt::Key_F5));
            QVERIFY(w.findChild<QAction*>("actionStop")->shortcut().isEmpty());
        }
        {
            QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
            s.setValue("keymap/actionPlay", "Ctrl+S");          // conflicts with Save
            s.setValue("keymap/actionStop", "Tab");             // reserved
            s.setValue("keymap/actionUndo", "Ctrl+Bogus+Key");  // unparsable
            s.setValue("keymap/noSuchCommand", "F7");           // unknown
            s.sync();
        }
        MainWindow w(opts(d));
        QCOMPARE(w.findChild<QAction*>("actionPlay")->shortcut(), QKeySequence(Qt::Key_Space));
        QCOMPARE(w.findChild<QAction*>("actionStop")->shortcut(), QKeySequence(Qt::Key_Period));
        QCOMPARE(w.findChild<QAction*>("actionUndo")->shortcut(), QKeySequence(QKeySequence::Undo));
        const QStringList skipped = w.keyActionMap()->lastSkipped();
        QCOMPARE(skipped.size(), 4);
        QVERIFY2(w.statusBar()->currentMessage().contains("ignored"), qPrintable(w.statusBar()->currentMessage()));
        QVERIFY(w.keyActionMap()->conflicts().isEmpty());
    }
    void shortcutsDialog() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        KeyboardShortcutsDialog dlg(w.keyActionMap(), &w);
        QCOMPARE(dlg.objectName(), QString("keyboardShortcutsDialog"));
        QVERIFY(!dlg.accessibleName().isEmpty());
        auto* table = dlg.findChild<QTableWidget*>("keymapTable");
        auto* edit = dlg.findChild<QKeySequenceEdit*>("keymapEditor");
        auto* assign = dlg.findChild<QPushButton*>("keymapAssign");
        auto* clear = dlg.findChild<QPushButton*>("keymapClear");
        auto* reset = dlg.findChild<QPushButton*>("keymapReset");
        auto* status = dlg.findChild<QLabel*>("keymapStatus");
        QVERIFY(table && edit && assign && clear && reset && status);
        QCOMPARE(table->rowCount(), w.keyActionMap()->bindings().size() + fixedKeyRows().size());  // MG-1819
        for (QWidget* c : std::initializer_list<QWidget*>{table, edit, assign, clear, reset, status}) QVERIFY(!c->accessibleName().isEmpty());
        int row = -1;
        for (int i = 0; i < table->rowCount(); ++i)
            if (table->item(i, 0)->data(Qt::UserRole).toString() == "actionStop") row = i;
        QVERIFY(row >= 0);
        table->setCurrentCell(row, 0);
        edit->setKeySequence(QKeySequence(Qt::CTRL | Qt::Key_S));
        assign->click();
        QVERIFY2(status->text().contains("Save"), qPrintable(status->text()));
        QCOMPARE(w.findChild<QAction*>("actionStop")->shortcut(), QKeySequence(Qt::Key_Period));
        edit->setKeySequence(QKeySequence(Qt::Key_F8));
        assign->click();
        QCOMPARE(w.findChild<QAction*>("actionStop")->shortcut(), QKeySequence(Qt::Key_F8));
        QCOMPARE(table->item(row, 2)->text(), QKeySequence(Qt::Key_F8).toString(QKeySequence::NativeText));
        clear->click();
        QVERIFY(w.findChild<QAction*>("actionStop")->shortcut().isEmpty());
        reset->click();
        QCOMPARE(w.findChild<QAction*>("actionStop")->shortcut(), QKeySequence(Qt::Key_Period));
        // Reachable from the Tools menu by keyboard.
        QCOMPARE(w.keyActionMap()->find("actionKeyboardShortcuts")->accessPath, QString("Alt+T, K"));
    }
    // MG-1819: the dialog names the piano roll's guide and drum keys; they cannot be changed there.
    void rollKeysListed() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        KeyboardShortcutsDialog dlg(w.keyActionMap(), &w);
        auto* table = dlg.findChild<QTableWidget*>("keymapTable");
        auto* edit = dlg.findChild<QKeySequenceEdit*>("keymapEditor");
        auto* status = dlg.findChild<QLabel*>("keymapStatus");
        QVERIFY(table && edit && status);
        QStringList before;
        for (const auto& b : w.keyActionMap()->bindings()) before << b.id + "=" + b.key.toString();
        const QStringList wanted[] = {{"Follow the playback: resume, off, on", "F"},
                                      {"Move the playback position to the note cursor", "G"},
                                      {"Scale guide on or off", "K"},
                                      {"Chord guide on or off", "J"},
                                      {"Pitch view or drum lanes for percussion tracks", "Ctrl+Shift+D"}};
        for (const QStringList& want : wanted) {
            QList<int> found;
            for (int i = 0; i < table->rowCount(); ++i)
                if (table->item(i, 0)->text() == want[0]) found << i;
            QVERIFY2(found.size() == 1, qPrintable(want[0]));
            QCOMPARE(table->item(found[0], 2)->text(), want[1]);
            QCOMPARE(table->item(found[0], 1)->text(), QString("Piano roll (fixed key)"));
            table->setCurrentCell(found[0], 0);
            edit->setKeySequence(QKeySequence(Qt::Key_F8));
            for (const char* button : {"keymapAssign", "keymapClear"}) {
                status->clear();
                dlg.findChild<QPushButton*>(button)->click();
                QVERIFY2(status->text().contains("fixed"), button);
            }
        }
        QStringList after;
        for (const auto& b : w.keyActionMap()->bindings()) after << b.id + "=" + b.key.toString();
        QCOMPARE(after, before);
        // Every fixed row, also those for focus, is there and stays when the changeable keys are reset.
        for (int pass = 0; pass < 2; ++pass) {
            if (pass == 1) dlg.findChild<QPushButton*>("keymapReset")->click();
            const QList<KeyReferenceRow> fixed = fixedKeyRows();
            const int first = table->rowCount() - static_cast<int>(fixed.size());
            QCOMPARE(first, static_cast<int>(w.keyActionMap()->bindings().size()));
            for (int i = 0; i < fixed.size(); ++i) {
                QCOMPARE(table->item(first + i, 0)->text(), fixed[i].command);
                QCOMPARE(table->item(first + i, 1)->text(), fixed[i].section + " (fixed key)");
                QCOMPARE(table->item(first + i, 2)->text(), fixed[i].keys);
            }
        }
    }
    void trackListEnterSelectsTrack() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        showActive(w);
        gen::ComposeRequest r;
        r.preset = "synthwave";
        r.form = "verse:4";
        r.seed = 3;
        w.document()->setComposition(gen::composeSong(r).value(), "t");
        settle();
        const auto& tracks = w.document()->comp().tracks;
        QVERIFY(tracks.size() >= 2);
        TrackPanel* tp = w.trackPanel();
        tp->setFocus();
        tp->setCurrentCell(1, 0);
        QTest::keyClick(tp, Qt::Key_Return);
        settle();
        QCOMPARE(w.pianoRoll()->track(), tracks[1].id);
    }
    void referenceTableMatchesLiveMap() { compareTable(QString(), false); }
    // MG-393: the Studio 2.0 shell (--shell=studio2) has every classic binding plus the shell section of keyboard.md.
    void studio2TableMatchesLiveMap() { compareTable(QStringLiteral("studio2"), true); }

private:
    void compareTable(const QString& shellName, bool withShellSection) {
        QFile f(QString(MG_FIXTURE_DIR) + "/../../tools/repo_check/data/ux/keyboard.md");
        QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text), "tools/repo_check/data/ux/keyboard.md missing");
        QMap<QString, QStringList> rows;
        bool inShellSection = false;
        for (const QString& line : QString::fromUtf8(f.readAll()).split('\n')) {
            if (line.startsWith("## ")) inShellSection = line.startsWith("## Studio 2.0 shell");
            if (inShellSection && !withShellSection) continue;
            if (!line.startsWith("| `")) continue;
            QStringList cells = line.split('|');
            for (auto& c : cells) c = c.trimmed();
            // cells: "", id, command, scope, default key, keyboard path, ""
            if (cells.size() < 7) continue;
            QString id = cells[1];
            id.remove('`');
            rows[id] = {cells[3], cells[4], cells[5]};
        }
        QTemporaryDir d;
        MainWindow::Options o = opts(d);
        o.shell = shellName;
        MainWindow w(o);
        QCOMPARE(w.shellName(), shellName.isEmpty() ? QString("classic") : shellName);
        KeyActionMap* m = w.keyActionMap();
        QStringList live;
        for (const auto& b : m->bindings()) {
            live << b.id;
            QVERIFY2(rows.contains(b.id), qPrintable("keyboard.md lacks " + b.id));
            const auto& r = rows[b.id];
            QCOMPARE(r[0], b.scope);
            QCOMPARE(r[1], b.defaultKey.isEmpty() ? QString("none") : b.defaultKey.toString(QKeySequence::PortableText));
            QCOMPARE(r[2], m->keyboardPath(b.id));
        }
        for (const auto& id : rows.keys()) QVERIFY2(live.contains(id), qPrintable("keyboard.md lists unknown " + id));
    }
};

MG_QTEST_MAIN(test_keyboard_action_map, TestKeyboardActionMap)
#include "test_keyboard_action_map.moc"
