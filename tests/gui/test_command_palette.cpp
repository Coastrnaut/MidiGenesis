// MG-401 command palette in both shells: Ctrl+K opens it with focus in the query field; every window command of the
// keyboard action map is listed (the palette itself is not); availability equals the command's actual state over a
// matrix (no song, song, undo available, read-only workspace); keyboard-only search + Enter runs an available command
// exactly once through its own QAction; Enter on an unavailable command runs nothing and shows the reason; Escape runs
// nothing and returns focus; rows and fields have spoken names; nothing is stored and no network object is created.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QDockWidget>
#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <set>

#include "command_palette.h"
#include "document.h"
#include "editors.h"
#include "keymap.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shell, const QString& workspace = {}) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.workspaceDir = workspace;
    o.autosaveDebounceMs = 0;
    return o;
}
CommandPalette* openPalette(MainWindow& w) {
    w.activateWindow();
    w.setFocus();
    QTest::keyClick(&w, Qt::Key_K, Qt::ControlModifier);
    auto* p = w.findChild<CommandPalette*>(QStringLiteral("commandPalette"));
    return p && p->isVisible() ? p : nullptr;
}
int rowOf(CommandPalette* p, const QString& id) {
    // results are in match order; find the row whose entry id matches
    const auto matches = p->matches();
    for (int i = 0; i < static_cast<int>(matches.size()); ++i)
        if (QString::fromStdString(p->entries()[matches[static_cast<std::size_t>(i)].index].id) == id) return i;
    return -1;
}
Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestCommandPalette : public QObject {
    Q_OBJECT
private slots:
    void opensWithCtrlKInBothShells();
    void listsEveryWindowCommand();
    void availabilityMatchesState();
    void keyboardRunsOnceAndRefusesUnavailable();
    void escapeRunsNothing();
    void lockRefusalSameFromKeyAndSearch();
    void musicSynonymsListKeysAndTarget();  // MG-1650 backlog.cap_0234.ac03_palette_music_term_synonyms
    void historyRanksRecentAndPersists();   // MG-2789 backlog.r8_516.ac01
    void panelOpenFocusesPanelSongIntact(); // MG-2789 backlog.r8_516.ac02_panel_focus_song_intact
};

void TestCommandPalette::opensWithCtrlKInBothShells() {
    for (const QString& shell : {QString(), QStringLiteral("studio2")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QAction* a = w.findChild<QAction*>(QStringLiteral("actionCommandPalette"));
        QVERIFY(a);
        QCOMPARE(a->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_K));
        CommandPalette* p = openPalette(w);
        QVERIFY2(p, qPrintable(shell));
        QTRY_COMPARE(QApplication::focusWidget(), static_cast<QWidget*>(p->query()));
        QVERIFY(!p->query()->accessibleName().isEmpty() && !p->results()->accessibleName().isEmpty());
        QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
        QTest::keyClick(p->query(), Qt::Key_Escape);
        QVERIFY(!p->isVisible());
    }
}

void TestCommandPalette::listsEveryWindowCommand() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    const auto entries = paletteEntries(w);
    QSet<QString> ids;
    for (const auto& e : entries) ids.insert(QString::fromStdString(e.id));
    int window = 0;
    for (const KeyBinding& b : w.keyActionMap()->bindings()) {
        if (b.scope != QLatin1String("window")) continue;
        ++window;
        if (b.id == QLatin1String("actionCommandPalette")) {
            QVERIFY(!ids.contains(b.id));
            continue;
        }
        QVERIFY2(ids.contains(b.id), qPrintable(b.id));
    }
    QCOMPARE(static_cast<int>(entries.size()), window - 1);
    for (const auto& e : entries) {
        QVERIFY(!e.menuPath.empty() && !e.label.empty());
        QVERIFY2(e.menuPath.find(" > ") != std::string::npos, e.menuPath.c_str());
    }
}

void TestCommandPalette::availabilityMatchesState() {
    QTemporaryDir d, d2;
    const QString ws = d.filePath("pal.mgworkspace");
    MainWindow w(opts(d, QStringLiteral("studio2"), ws));
    auto check = [&](MainWindow& win, const char* state) {
        std::vector<QAction*> actions;
        const auto entries = paletteEntries(win, &actions);
        for (std::size_t i = 0; i < entries.size(); ++i) {
            const bool actual = actions[i]->isEnabled() && actions[i]->isVisible() &&
                                (!win.presentation()->dispatcher().has(entries[i].id) || win.presentation()->dispatcher().isEnabled(entries[i].id));
            if (entries[i].available != actual) {
                qWarning("%s: %s available=%d actual=%d", state, entries[i].id.c_str(), int(entries[i].available), int(actual));
                return false;
            }
            if (!entries[i].available && entries[i].reason.empty()) return false;
        }
        return true;
    };
    QVERIFY(check(w, "no song"));
    w.document()->setComposition(song(), "seed");
    QVERIFY(check(w, "song"));
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks.front().notes.front().pitch += 1; return okStatus(); }));
    QVERIFY(check(w, "undo available"));
    MainWindow ro(opts(d2, QStringLiteral("studio2"), ws));
    QVERIFY(ro.document()->workspaceReadOnly());
    QVERIFY(check(ro, "read-only"));
}

void TestCommandPalette::keyboardRunsOnceAndRefusesUnavailable() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    // available: View > Dark theme via a music-free query, keyboard only
    QAction* dark = w.findChild<QAction*>(QStringLiteral("actionThemeDark"));
    QSignalSpy ran(dark, &QAction::triggered);
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("night mode"));
    const int row = rowOf(p, QStringLiteral("actionThemeDark"));
    QVERIFY(row >= 0);
    for (int i = 0; i < row; ++i) QTest::keyClick(p->query(), Qt::Key_Down);
    QCOMPARE(p->results()->currentRow(), row);
    QTest::keyClick(p->query(), Qt::Key_Return);
    QCOMPARE(ran.count(), 1);
    QVERIFY(!p->isVisible());
    // unavailable: Retry save while no save has failed
    QAction* undo = w.findChild<QAction*>(QStringLiteral("actionRetrySave"));
    QVERIFY(!undo->isEnabled());
    QSignalSpy undone(undo, &QAction::triggered);
    p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("retry save"));
    const int urow = rowOf(p, QStringLiteral("actionRetrySave"));
    QVERIFY(urow >= 0);
    QVERIFY(p->results()->item(urow)->text().contains(QStringLiteral("Unavailable")));
    QVERIFY(p->results()->item(urow)->data(Qt::AccessibleTextRole).toString().contains(QStringLiteral("unavailable")));
    while (p->results()->currentRow() < urow) QTest::keyClick(p->query(), Qt::Key_Down);
    QTest::keyClick(p->query(), Qt::Key_Return);
    QCOMPARE(undone.count(), 0);
    QVERIFY(p->isVisible());
    QVERIFY(p->status()->text().contains(QStringLiteral("No failed save to retry")));
    QTest::keyClick(p->query(), Qt::Key_Escape);
}

void TestCommandPalette::escapeRunsNothing() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.setFocus();  // the focus openPalette() leaves before Ctrl+K
    QWidget* before = QApplication::focusWidget();
    QAction* light = w.findChild<QAction*>(QStringLiteral("actionThemeLight"));
    QSignalSpy ran(light, &QAction::triggered);
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("light theme"));
    QTest::keyClick(p->query(), Qt::Key_Escape);
    QCOMPARE(ran.count(), 0);
    QVERIFY(!p->isVisible());
    if (before) QTRY_COMPARE(QApplication::focusWidget(), before);
    QTest::keyClicks(p->query(), QStringLiteral("zzzz"));  // closed palette: nothing listed, nothing run
    QCOMPARE(ran.count(), 0);
    // keyboard navigation over the full list (empty query): End, Home, Page Down, Page Up; Ctrl+End with a query
    p = openPalette(w);
    QVERIFY(p);
    const int rows = p->results()->count();
    QVERIFY(rows > 16);
    QTest::keyClick(p->query(), Qt::Key_End);
    QCOMPARE(p->results()->currentRow(), rows - 1);
    QTest::keyClick(p->query(), Qt::Key_Home);
    QCOMPARE(p->results()->currentRow(), 0);
    QTest::keyClick(p->query(), Qt::Key_PageDown);
    QCOMPARE(p->results()->currentRow(), 8);
    QTest::keyClick(p->query(), Qt::Key_PageUp);
    QCOMPARE(p->results()->currentRow(), 0);
    QTest::keyClicks(p->query(), QStringLiteral("e"));
    QTest::keyClick(p->query(), Qt::Key_End, Qt::ControlModifier);
    QCOMPARE(p->results()->currentRow(), p->results()->count() - 1);
    QTest::keyClick(p->query(), Qt::Key_Escape);
    QCOMPARE(ran.count(), 0);
}

// MG-1562 FR-011: "Regenerate selection" on a locked track is refused in the same words from its key and from here.
void TestCommandPalette::lockRefusalSameFromKeyAndSearch() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    Composition c = song();
    c.tracks.front().name = "Lead";
    c.tracks.front().locked = true;
    const StableId track = c.tracks.front().id;
    w.document()->setComposition(c, "seed");
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    w.pianoRoll()->setTrack(track);
    w.timeline()->setSelection(0, w.document()->comp().timeMap.barToTick(1));
    const std::string before = toJson(w.document()->comp()).dump();
    QSignalSpy ran(w.findChild<QAction*>(QStringLiteral("actionRegenerate")), &QAction::triggered);

    w.setFocus();
    w.statusBar()->clearMessage();
    QTest::keyClick(&w, Qt::Key_R, Qt::ControlModifier);
    QCOMPARE(ran.count(), 1);
    const QString fromKey = w.statusBar()->currentMessage();
    QVERIFY2(fromKey.contains(QStringLiteral("locked")), qPrintable(fromKey));
    QCOMPARE(toJson(w.document()->comp()).dump(), before);

    w.statusBar()->clearMessage();
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("regenerate selection"));
    const int row = rowOf(p, QStringLiteral("actionRegenerate"));
    QVERIFY(row >= 0);
    while (p->results()->currentRow() < row) QTest::keyClick(p->query(), Qt::Key_Down);
    QTest::keyClick(p->query(), Qt::Key_Return);
    QCOMPARE(ran.count(), 2);
    QCOMPARE(w.statusBar()->currentMessage(), fromKey);
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
}

// MG-1650: each music synonym finds its command in the first three results (in every shell that has the command), the
// row shows the keys when the entry has any, and every keyboard move of the selection names the exact target in the
// status line.
void TestCommandPalette::musicSynonymsListKeysAndTarget() {
    const std::vector<std::pair<QString, std::string>> synonyms = {
        {QStringLiteral("riff"), "actionShowMotifLane"},       {QStringLiteral("hook"), "actionShowMotifLane"},
        {QStringLiteral("changes"), "actionShowHarmonyLane"},  {QStringLiteral("progression"), "actionShowHarmonyLane"},
        {QStringLiteral("dynamics"), "actionShowEnergyCurve"}, {QStringLiteral("build up"), "actionShowEnergyCurve"},
        {QStringLiteral("verse"), "actionShowSectionEdit"},    {QStringLiteral("song structure"), "actionShowSectionEdit"},
        {QStringLiteral("smf"), "actionImportMidi"},           {QStringLiteral("load midi"), "actionImportMidi"},
        {QStringLiteral("temperament"), "actionSongTuning"},   {QStringLiteral("concert pitch"), "actionSongTuning"},
        {QStringLiteral("cycle"), "actionTransportLoop"},      {QStringLiteral("rewind"), "actionReturnToStart"},
    };
    std::set<std::string> foundSomewhere;
    for (const QString& shell : {QString(), QStringLiteral("studio2")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        for (const auto& [term, want] : synonyms) {
            CommandPalette* p = openPalette(w);
            QVERIFY2(p, qPrintable(shell));
            const auto reaches = [&](const mg::shell::PaletteEntry& e) {
                return e.id == want || std::find(e.commandIds.begin(), e.commandIds.end(), want) != e.commandIds.end();
            };
            bool present = false;
            for (const auto& e : p->entries()) present = present || reaches(e);
            if (!present) {  // the command is not in this shell
                QTest::keyClick(p->query(), Qt::Key_Escape);
                continue;
            }
            QTest::keyClicks(p->query(), term);
            const auto matches = p->matches();
            int row = -1;
            for (int i = 0; i < static_cast<int>(matches.size()) && i < 3; ++i)
                if (reaches(p->entries()[matches[static_cast<std::size_t>(i)].index])) row = i;
            QVERIFY2(row >= 0, qPrintable(shell + QStringLiteral(": '") + term + QStringLiteral("' did not list its command in the first three")));
            foundSomewhere.insert(want);
            const auto& e = p->entries()[matches[static_cast<std::size_t>(row)].index];
            if (!e.keyPath.empty()) QVERIFY(p->results()->item(row)->text().contains(QString::fromStdString(e.keyPath)));
            // Keyboard moves: each one names the selected entry's exact target.
            const auto selectedNamed = [&] {
                const int r = p->results()->currentRow();
                const auto& sel = p->entries()[matches[static_cast<std::size_t>(r)].index];
                return p->status()->text().contains(QStringLiteral("Selected: ") + QString::fromStdString(mg::shell::paletteTargetText(sel)));
            };
            QVERIFY2(selectedNamed(), qPrintable(p->status()->text()));
            while (p->results()->currentRow() < row) QTest::keyClick(p->query(), Qt::Key_Down);
            QVERIFY2(selectedNamed(), qPrintable(p->status()->text()));
            QTest::keyClick(p->query(), Qt::Key_End, Qt::ControlModifier);
            QVERIFY(selectedNamed());
            QTest::keyClick(p->query(), Qt::Key_Up);
            QVERIFY(selectedNamed());
            QTest::keyClick(p->query(), Qt::Key_Escape);
        }
    }
    for (const auto& [term, want] : synonyms) QVERIFY2(foundSomewhere.count(want), want.c_str());
}

namespace {
QByteArray fileBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
QString firstRowId(CommandPalette* p) {
    return p->matches().empty() ? QString() : QString::fromStdString(p->entries()[p->matches().front().index].id);
}
bool runRow(CommandPalette* p, const QString& query, const QString& id) {
    QTest::keyClicks(p->query(), query);
    const int row = rowOf(p, id);
    if (row < 0) return false;
    while (p->results()->currentRow() < row) QTest::keyClick(p->query(), Qt::Key_Down);
    QTest::keyClick(p->query(), Qt::Key_Return);
    return true;
}
}  // namespace

// MG-2789 AC-1: the palette remembers what ran and ranks by recency (empty query) and use (ties); stored only on a run,
// kept across windows sharing the settings file; a corrupt stored value is ignored.
void TestCommandPalette::historyRanksRecentAndPersists() {
    QTemporaryDir d;
    const QString settings = d.filePath("settings.ini");
    const QString mixer = QStringLiteral("dock:trackMixerDock");
    const QString dark = QStringLiteral("actionThemeDark");
    {
        MainWindow w(opts(d, QString()));
        w.document()->setComposition(song(), "seed");
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        CommandPalette* p = openPalette(w);
        QVERIFY(p);
        const QString fresh = firstRowId(p);
        QVERIFY(p->history().recent.empty());
        // with no history the order is the MG-401/MG-598 order
        const auto base = mg::shell::searchPalette(p->entries(), "");
        QCOMPARE(p->matches().size(), base.size());
        for (std::size_t i = 0; i < base.size(); ++i) QCOMPARE(p->matches()[i].index, base[i].index);
        // opening and Escape store nothing
        const QByteArray before = fileBytes(settings);
        QTest::keyClick(p->query(), Qt::Key_Escape);
        QCOMPARE(fileBytes(settings), before);
        QVERIFY(!QSettings(settings, QSettings::IniFormat).contains(QStringLiteral("palette/history")));

        p = openPalette(w);
        QVERIFY(p && runRow(p, QStringLiteral("dark theme"), dark));
        p = openPalette(w);
        QVERIFY(p && runRow(p, QStringLiteral("track mixer"), mixer));
        p = openPalette(w);
        QVERIFY(p);
        QCOMPARE(firstRowId(p), mixer);  // most recent first
        QCOMPARE(QString::fromStdString(p->entries()[p->matches()[1].index].id), dark);
        QVERIFY(fresh != mixer);
        QTest::keyClick(p->query(), Qt::Key_Escape);
        // a second run of the theme command makes it the most used and the most recent
        p = openPalette(w);
        QVERIFY(p && runRow(p, QStringLiteral("dark theme"), dark));
    }
    const QString stored = QSettings(settings, QSettings::IniFormat).value(QStringLiteral("palette/history")).toString();
    QCOMPARE(stored, QStringLiteral("v1;r=actionThemeDark,dock:trackMixerDock;u=actionThemeDark:2,dock:trackMixerDock:1"));
    {
        MainWindow w(opts(d, QString()));  // same settings file: the history persists
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        CommandPalette* p = openPalette(w);
        QVERIFY(p);
        QCOMPARE(firstRowId(p), dark);
        QCOMPARE(QString::fromStdString(p->entries()[p->matches()[1].index].id), mixer);
        QTest::keyClick(p->query(), Qt::Key_Escape);
    }
    {
        QSettings s(settings, QSettings::IniFormat);
        s.setValue(QStringLiteral("palette/history"), QStringLiteral("v1;r=actionThemeDark;u=actionThemeDark:not-a-number"));
    }
    {
        MainWindow w(opts(d, QString()));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        CommandPalette* p = openPalette(w);
        QVERIFY(p);
        QVERIFY(p->history().recent.empty() && p->history().uses.empty());
        const auto base = mg::shell::searchPalette(p->entries(), "");
        QCOMPARE(p->matches().front().index, base.front().index);
        QTest::keyClick(p->query(), Qt::Key_Escape);
    }
}

// MG-2789 AC-2: a panel opened from the palette gets the keyboard focus, and the song (content and revision) is
// untouched; the keyboard reference stays on F1 (AC-3).
void TestCommandPalette::panelOpenFocusesPanelSongIntact() {
    {
        QTemporaryDir d;
        MainWindow w(opts(d, QString()));
        w.document()->setComposition(song(), "seed");
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QAction* reference = w.findChild<QAction*>(QStringLiteral("actionKeyboardReference"));
        QVERIFY(reference);
        QCOMPARE(reference->shortcut(), QKeySequence(Qt::Key_F1));
        auto* dock = w.findChild<QDockWidget*>(QStringLiteral("trackMixerDock"));
        QVERIFY(dock);
        dock->hide();
        const std::string song0 = toJson(w.document()->comp()).dump();
        const QString rev0 = w.document()->revisionToken();
        CommandPalette* p = openPalette(w);
        QVERIFY(p && runRow(p, QStringLiteral("track mixer"), QStringLiteral("dock:trackMixerDock")));
        QTRY_VERIFY(dock->isVisible());
        QTRY_VERIFY2(QApplication::focusWidget() && dock->isAncestorOf(QApplication::focusWidget()),
                     qPrintable(QApplication::focusWidget() ? QApplication::focusWidget()->objectName() : QStringLiteral("(none)")));
        QCOMPARE(toJson(w.document()->comp()).dump(), song0);
        QCOMPARE(w.document()->revisionToken(), rev0);
    }
    {
        QTemporaryDir d;
        MainWindow w(opts(d, QStringLiteral("studio2")));
        w.document()->setComposition(song(), "seed");
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        const std::string song0 = toJson(w.document()->comp()).dump();
        const QString rev0 = w.document()->revisionToken();
        CommandPalette* p = openPalette(w);
        QVERIFY(p && runRow(p, QStringLiteral("approvals"), QStringLiteral("tab:dockComposer/approvals")));
        ReviewHub* hub = w.studioShell()->reviewHub();
        QVERIFY(hub);
        QTRY_COMPARE(hub->currentSection(), QStringLiteral("approvals"));
        QTRY_VERIFY2(QApplication::focusWidget() && hub->isAncestorOf(QApplication::focusWidget()),
                     qPrintable(QApplication::focusWidget() ? QApplication::focusWidget()->objectName() : QStringLiteral("(none)")));
        QCOMPARE(toJson(w.document()->comp()).dump(), song0);
        QCOMPARE(w.document()->revisionToken(), rev0);
    }
}

MG_QTEST_MAIN(test_command_palette, TestCommandPalette)
#include "test_command_palette.moc"
