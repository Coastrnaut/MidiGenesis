// MG-598 catalogue-driven command palette in both shells (offscreen). The oracle is resources/ux/ia-catalogue.json
// read from the source tree (MG_SOURCE_DIR), independent of the embedded copy:
// - the embedded catalogue equals the source file (a stale build fails);
// - every inventory command of the shell (action items + covered actions, retired excluded; computed here by the
//   test's own loops) is reached by exactly one palette entry, and that entry can run it (live QAction or panel route);
// - every entry with a catalogue id shows that item's help text verbatim as its description;
// - every panel item and every non-transient settings action or dialog of the shell has an entry;
// - routes: "Open panel: Approvals" opens the AI composer on Approvals (studio2 default route); installed panel and
//   settings routes receive the catalogue id and section instead of the defaults; unavailable panels never run;
// - rows and spoken text carry category, name, description and keys; opening and searching store nothing and create
//   no network object.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QSet>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "command_palette.h"
#include "palette_routes.h"
#include "mainwindow.h"
#include "review_hub.h"
#include "settings_window.h"
#include "shell_presentation.h"
#include "studio_shell.h"
#include "midigenesis/core/json.h"
#include "midigenesis/shell/ia_catalogue.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shell) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    o.autosaveDebounceMs = 0;
    return o;
}

QByteArray sourceCatalogue() {
    QFile f(QStringLiteral(MG_SOURCE_DIR "/resources/ux/ia-catalogue.json"));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return f.readAll();
}

// The oracle, read with the core JSON parser but computed by plain loops here.
struct Oracle {
    QMap<QString, QString> help;                  // item id -> help
    QSet<QString> commands;                       // inventory commands of the shell
    QMap<QString, QString> commandHelp;           // command id -> owner help
    QStringList panels;                           // panel item ids of the shell
    QStringList settings;                         // non-transient settings action/dialog ids of the shell (action ids bare)
};

Oracle oracle(const QByteArray& text, const QString& shell) {
    Oracle o;
    auto parsed = Json::parse(std::string_view(text.constData(), static_cast<std::size_t>(text.size())));
    if (!parsed.ok()) return o;
    const Json& root = parsed.value();
    auto inShell = [&](const Json& it) {
        for (const Json& s : it["shells"].asArray())
            if (QString::fromStdString(s.asString()) == shell) return true;
        return false;
    };
    // owners: own item first, then covering items (catalogue order)
    QMap<QString, QString> coverHelp;
    for (const Json& it : root["items"].asArray()) {
        const QString id = QString::fromStdString(it["id"].asString());
        o.help.insert(id, QString::fromStdString(it["help"].asString()));
        if (!inShell(it) || it["home"]["type"].asString() == "retire") continue;
        const QString kind = QString::fromStdString(it["kind"].asString());
        const QString h = QString::fromStdString(it["help"].asString());
        if (kind == QLatin1String("action")) {
            o.commands.insert(id.mid(7));
            o.commandHelp.insert(id.mid(7), h);
        }
        for (const Json& c : it["covers"].asArray()) {
            const QString cid = QString::fromStdString(c.asString());
            if (!cid.startsWith(QLatin1String("action:"))) continue;
            o.commands.insert(cid.mid(7));
            if (!coverHelp.contains(cid.mid(7))) coverHelp.insert(cid.mid(7), h);
        }
        if (kind == QLatin1String("dock") || kind == QLatin1String("tab") || kind == QLatin1String("panel")) o.panels << id;
        if (it["home"]["type"].asString() == "settings") {
            if (kind == QLatin1String("action")) o.settings << id.mid(7);
            else if (kind == QLatin1String("dialog") && !id.startsWith(QLatin1String("dialog:QFileDialog")) &&
                     !id.startsWith(QLatin1String("dialog:QMessageBox")) && !id.startsWith(QLatin1String("dialog:QInputDialog")))
                o.settings << id;
        }
    }
    // The palette's own command is reached by Ctrl+K (it never lists itself; MG-401 rule).
    o.commands.remove(QStringLiteral("actionCommandPalette"));
    for (auto it = coverHelp.begin(); it != coverHelp.end(); ++it)
        if (!o.commandHelp.contains(it.key())) o.commandHelp.insert(it.key(), it.value());
    return o;
}

CommandPalette* openPalette(MainWindow& w) {
    w.activateWindow();
    // MG-2789: an opened panel takes the focus, and a focused line edit keeps Ctrl+K for itself (delete to end of line),
    // so the window is given the focus back first, as a person would click outside the field
    if (QWidget* f = QApplication::focusWidget(); f && f != &w) f->clearFocus();
    w.setFocus();
    QTest::keyClick(&w, Qt::Key_K, Qt::ControlModifier);
    auto* p = w.findChild<CommandPalette*>(QStringLiteral("commandPalette"));
    return p && p->isVisible() ? p : nullptr;
}

int rowOf(CommandPalette* p, const QString& id) {
    const auto matches = p->matches();
    for (int i = 0; i < static_cast<int>(matches.size()); ++i)
        if (QString::fromStdString(p->entries()[matches[static_cast<std::size_t>(i)].index].id) == id) return i;
    return -1;
}

bool selectAndRun(CommandPalette* p, const QString& query, const QString& id) {
    QTest::keyClicks(p->query(), query);
    const int row = rowOf(p, id);
    if (row < 0) return false;
    while (p->results()->currentRow() < row) QTest::keyClick(p->query(), Qt::Key_Down);
    QTest::keyClick(p->query(), Qt::Key_Return);
    return true;
}
}  // namespace

class TestPaletteCatalogue : public QObject {
    Q_OBJECT
private slots:
    void embeddedEqualsSource();
    void everyInventoryCommandAndDescription();
    void openPanelApprovalsDefaultRoute();
    void installedRoutesReceiveIds();
    void settingEntriesWithCommandsReachSettings();
    void rowsSpeakCategoryDescriptionKeys();
    void everyAvailablePanelEntryOpens();  // MG-2789 backlog.r8_516.ac04_every_panel_entry_opens
    void studioCommandRunsOnceAsSearch();
    void settingOpensTheSettingsWindow();
};

void TestPaletteCatalogue::embeddedEqualsSource() {
    const QByteArray src = sourceCatalogue();
    QVERIFY(!src.isEmpty());
    const std::string_view emb = mg::shell::embeddedIaCatalogueText();
    QCOMPARE(QByteArray(emb.data(), static_cast<qsizetype>(emb.size())), src);
    QVERIFY(mg::shell::embeddedIaCatalogue().ok());
}

void TestPaletteCatalogue::everyInventoryCommandAndDescription() {
    const QByteArray src = sourceCatalogue();
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        CommandPalette* p = w.commandPalette();
        QVERIFY(p);
        p->open();
        const auto& entries = p->entries();
        const Oracle o = oracle(src, shell);
        QVERIFY(o.commands.size() > 50);
        // reachability: each inventory command reached by exactly one entry
        QMap<QString, int> reached;
        QSet<QString> ids;
        int differences = 0;
        for (const auto& e : entries) {
            ids.insert(QString::fromStdString(e.id));
            for (const auto& c : e.commandIds) reached[QString::fromStdString(c)] += 1;
            if (!e.catalogueId.empty()) {
                const QString want = o.help.value(QString::fromStdString(e.catalogueId));
                if (QString::fromStdString(e.description) != want) {
                    ++differences;
                    qWarning("%s: description '%s' differs from catalogue '%s'", e.id.c_str(), e.description.c_str(), qPrintable(want));
                }
            }
            QVERIFY2(e.id != "actionCommandPalette", "the palette lists itself");
        }
        QStringList missing, duplicated;
        for (const QString& c : o.commands) {
            if (!reached.contains(c)) missing << c;
            else if (reached.value(c) > 1) duplicated << c;
        }
        missing.sort();
        QVERIFY2(missing.isEmpty(), qPrintable(shell + " missing: " + missing.join(QLatin1Char(' '))));
        QVERIFY2(duplicated.isEmpty(), qPrintable(shell + " reached twice: " + duplicated.join(QLatin1Char(' '))));
        QCOMPARE(differences, 0);
        // a command entry for an inventory command shows the owner's help (also checked through catalogueId above)
        for (const auto& e : entries)
            if (e.kind != mg::shell::PaletteKind::Panel && e.commandIds.size() == 1 && o.commandHelp.contains(QString::fromStdString(e.id)))
                QCOMPARE(QString::fromStdString(e.description), o.commandHelp.value(QString::fromStdString(e.id)));
        // runnable: every reached command is a live QAction of this window (panel entries run it through the route)
        for (const auto& e : entries)
            for (const auto& c : e.commandIds) QVERIFY2(w.findChild<QAction*>(QString::fromStdString(c)), c.c_str());
        // panels and settings
        for (const QString& id : o.panels) QVERIFY2(ids.contains(id), qPrintable(shell + " panel " + id));
        for (const QString& id : o.settings) QVERIFY2(ids.contains(id), qPrintable(shell + " setting " + id));
        int uncatalogued = 0;
        for (const auto& e : entries)
            if (e.catalogueId.empty()) {
                ++uncatalogued;
                qInfo("uncatalogued live command: %s", e.id.c_str());
            }
        qInfo("palette catalogue %s: %d entries, %d missing, %d description differences, %d uncatalogued", qPrintable(shell),
              static_cast<int>(entries.size()), static_cast<int>(missing.size()), differences, uncatalogued);
        p->hide();
    }
}

void TestPaletteCatalogue::openPanelApprovalsDefaultRoute() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QVERIFY(selectAndRun(p, QStringLiteral("approvals"), QStringLiteral("tab:dockComposer/approvals")));
    QVERIFY(!p->isVisible());
    // MG-596 x MG-600: the Approvals tab lives in the Review page's hub; the palette opens it there.
    ReviewHub* hub = w.studioShell()->reviewHub();
    QVERIFY(hub);
    QTRY_COMPARE(hub->currentSection(), QStringLiteral("approvals"));
    QVERIFY(hub->viewHere(QStringLiteral("approvals")) && hub->view(QStringLiteral("approvals"))->isVisible());
    // A panel that is not placed in the window yet is listed, unavailable, with a reason, and never runs.
    p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("region locks"));
    const int row = rowOf(p, QStringLiteral("panel:RegionLockPanel"));
    QVERIFY(row >= 0);
    const auto matches = p->matches();
    const auto& e = p->entries()[matches[static_cast<std::size_t>(row)].index];
    if (!e.available) {
        QVERIFY(!e.reason.empty());
        while (p->results()->currentRow() < row) QTest::keyClick(p->query(), Qt::Key_Down);
        QTest::keyClick(p->query(), Qt::Key_Return);
        QVERIFY(p->isVisible());
        QVERIFY(p->status()->text().contains(QString::fromStdString(e.reason)));
    }
    QTest::keyClick(p->query(), Qt::Key_Escape);
}

void TestPaletteCatalogue::installedRoutesReceiveIds() {
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QStringList settingsCalls, panelCalls;
        CommandPalette* pal = w.commandPalette();
        pal->setSettingsRoute([&](const QString& section, const QString& id) {
            settingsCalls << section + QLatin1Char('|') + id;
            return true;
        });
        pal->setPanelRoute([&](const QString& id) {
            panelCalls << id;
            return true;
        });
        QAction* shortcuts = w.findChild<QAction*>(QStringLiteral("actionKeyboardShortcuts"));
        QVERIFY(shortcuts);
        QSignalSpy ran(shortcuts, &QAction::triggered);
        CommandPalette* p = openPalette(w);
        QVERIFY(p == pal);
        QVERIFY(selectAndRun(p, QStringLiteral("keyboard shortcuts"), QStringLiteral("actionKeyboardShortcuts")));
        QCOMPARE(settingsCalls, QStringList{QStringLiteral("keyboard|action:actionKeyboardShortcuts")});
        QCOMPARE(ran.count(), 0);  // the installed route replaced the default
        p = openPalette(w);
        QVERIFY(selectAndRun(p, QStringLiteral("tracks"), QStringLiteral("dock:dockTracks")));
        QCOMPARE(panelCalls, QStringList{QStringLiteral("dock:dockTracks")});
        pal->resetRoutes();
        // default panel route after reset: the Tracks dock is shown
        auto* tracks = w.findChild<QDockWidget*>(QStringLiteral("dockTracks"));
        QVERIFY(tracks);
        tracks->hide();
        p = openPalette(w);
        QVERIFY(selectAndRun(p, QStringLiteral("tracks"), QStringLiteral("dock:dockTracks")));
        QTRY_VERIFY(tracks->isVisible());
        QCOMPARE(panelCalls.size(), 1);
    }
}

// docs/lab/macos.md MAC-RUN-012: a Settings entry that absorbed window commands (for example "AI setup (Models)" and
// "Provider studio") is routed to its settings place, not refused because no QAction carries the setting's id.
void TestPaletteCatalogue::settingEntriesWithCommandsReachSettings() {
    std::size_t total = 0;
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QStringList settingsCalls;
        CommandPalette* pal = w.commandPalette();
        pal->setSettingsRoute([&](const QString& section, const QString& id) {
            settingsCalls << section + QLatin1Char('|') + id;
            return true;
        });
        CommandPalette* p = openPalette(w);
        QVERIFY(p == pal);
        std::vector<mg::shell::PaletteEntry> cases;
        for (const auto& e : p->entries())
            if (e.kind == mg::shell::PaletteKind::Setting && !e.commandIds.empty() && e.available &&
                !w.findChild<QAction*>(QString::fromStdString(e.id)))
                cases.push_back(e);
        QTest::keyClick(p->query(), Qt::Key_Escape);
        total += cases.size();
        for (const auto& e : cases) {
            settingsCalls.clear();
            p = openPalette(w);
            const QString label = QString::fromStdString(e.label);
            QVERIFY2(selectAndRun(p, label, QString::fromStdString(e.id)), qPrintable(label));
            QVERIFY2(!p->isVisible(), qPrintable(label + QStringLiteral(": ") + p->status()->text()));
            QCOMPARE(settingsCalls, QStringList{QString::fromStdString(e.section + "|" + e.catalogueId)});
        }
        pal->resetRoutes();
    }
    QVERIFY(total > 0);  // the shells list such entries (AI setup, Provider studio)
}

void TestPaletteCatalogue::rowsSpeakCategoryDescriptionKeys() {
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    QFile settings(d.filePath("settings.ini"));
    const QByteArray before = settings.open(QIODevice::ReadOnly) ? settings.readAll() : QByteArray();
    settings.close();
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QTest::keyClicks(p->query(), QStringLiteral("undo"));
    const int row = rowOf(p, QStringLiteral("actionUndo"));
    QVERIFY(row >= 0);
    const auto* undo = mg::shell::embeddedIaCatalogue().value().find("action:actionUndo");
    QVERIFY(undo);
    const QString help = QString::fromStdString(undo->help);
    const QString text = p->results()->item(row)->text();
    const QString spoken = p->results()->item(row)->data(Qt::AccessibleTextRole).toString();
    QVERIFY2(text.startsWith(QStringLiteral("Edit: Undo")), qPrintable(text));
    QVERIFY2(text.contains(help) && text.contains(QStringLiteral("Ctrl+Z")), qPrintable(text));
    QVERIFY2(spoken.startsWith(QStringLiteral("Edit: Undo")) && spoken.contains(help) && spoken.contains(QStringLiteral("Ctrl+Z")), qPrintable(spoken));
    // an "Open panel" row
    p->query()->clear();
    QTest::keyClicks(p->query(), QStringLiteral("track mixer"));
    const int mrow = rowOf(p, QStringLiteral("dock:trackMixerDock"));
    QVERIFY(mrow >= 0);
    QVERIFY(p->results()->item(mrow)->text().startsWith(QStringLiteral("Open panel: Track mixer")));
    QTest::keyClick(p->query(), Qt::Key_Escape);
    QVERIFY(w.findChildren<QNetworkAccessManager*>().isEmpty());
    const QByteArray after = settings.open(QIODevice::ReadOnly) ? settings.readAll() : QByteArray();
    QCOMPARE(after, before);
}

// MG-2789 AC-4/AC-5: a count of catalogue entries cannot show that a panel opens, so every "Open panel" entry the
// palette lists as available is run through the palette's default route in both shells, and its panel must be visible.
void TestPaletteCatalogue::everyAvailablePanelEntryOpens() {
    std::size_t opened = 0;
    QStringList failures;
    // a covered command must never leave a modal dialog open; close any that appears so a failure is reported, not hung
    QTimer closer;
    QObject::connect(&closer, &QTimer::timeout, [&] {
        if (QWidget* m = QApplication::activeModalWidget()) {
            failures << QStringLiteral("modal dialog opened: ") + QString::fromLatin1(m->metaObject()->className());
            m->close();
        }
    });
    closer.start(200);
    const auto& cat = mg::shell::embeddedIaCatalogue();
    QVERIFY(cat.ok());
    for (const QString& shell : {QStringLiteral("studio2"), QStringLiteral("classic")}) {
        QTemporaryDir d;
        MainWindow w(opts(d, shell));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        CommandPalette* p = openPalette(w);
        QVERIFY(p);
        std::vector<mg::shell::PaletteEntry> panels;
        for (const auto& e : p->entries())
            if (e.kind == mg::shell::PaletteKind::Panel && e.available) panels.push_back(e);
        QTest::keyClick(p->query(), Qt::Key_Escape);
        QVERIFY2(!panels.empty(), qPrintable(shell));
        for (const auto& e : panels) {
            const QString id = QString::fromStdString(e.id);
            p = openPalette(w);
            QVERIFY2(p, qPrintable(id));
            int row = -1;
            for (int i = 0; i < static_cast<int>(p->matches().size()); ++i)
                if (p->entries()[p->matches()[static_cast<std::size_t>(i)].index].id == e.id) row = i;
            if (row < 0) {
                failures << shell + QStringLiteral(": not listed: ") + id;
                QTest::keyClick(p->query(), Qt::Key_Escape);
                continue;
            }
            p->results()->setCurrentRow(row);
            const bool ran = p->runSelected();
            const auto* item = cat.value().find(e.catalogueId);
            QWidget* panel = item ? panelWidget(w, *item) : nullptr;
            QTest::qWait(1);
            if (!ran) failures << shell + QStringLiteral(": route refused: ") + id;
            else if (!panel) failures << shell + QStringLiteral(": no panel widget: ") + id;
            else if (!QTest::qWaitFor([&] { return panel->isVisible(); }, 2000)) failures << shell + QStringLiteral(": not visible: ") + id;
            else if (!QTest::qWaitFor([&] { QWidget* f = QApplication::focusWidget(); return f && (f == panel || panel->isAncestorOf(f)); }, 2000))
                failures << shell + QStringLiteral(": no focus in the panel: ") + id + QStringLiteral(" (focus on %1)").arg(QApplication::focusWidget() ? QString::fromLatin1(QApplication::focusWidget()->metaObject()->className()) + QLatin1Char(' ') + QApplication::focusWidget()->objectName() : QStringLiteral("nothing"));
            else ++opened;
            if (p->isVisible()) QTest::keyClick(p->query(), Qt::Key_Escape);
        }
    }
    qInfo("palette panels opened: %d", static_cast<int>(opened));
    // Both shells open every available panel entry (studio2: the Panels-tab-only docks and the Roles tabs too).
    QVERIFY2(failures.isEmpty(), qPrintable(failures.join(QLatin1Char('\n'))));
    QVERIFY(opened > 0);
}

// MG-401 FR-005: in the Studio shell a command chosen in the palette goes through the shell's dispatcher, once, and is
// recorded as coming from the search.
void TestPaletteCatalogue::studioCommandRunsOnceAsSearch() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    const auto& log = w.presentation()->dispatcher().log();
    const std::size_t before = log.size();
    const auto level = w.studioShell()->level();
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QVERIFY(selectAndRun(p, QStringLiteral("professional level"), QStringLiteral("actionToggleLevel")));
    QVERIFY(w.studioShell()->level() != level);
    std::vector<mg::shell::CommandSource> ran;
    for (std::size_t i = before; i < log.size(); ++i)
        if (log[i].id == "actionToggleLevel" && log[i].code.empty()) ran.push_back(log[i].source);
    QCOMPARE(ran.size(), std::size_t(1));
    QVERIFY(ran.front() == mg::shell::CommandSource::Search);
    QVERIFY(w.studioShell()->setLevel(level));
}

// MG-601 FR-007: the window's own route: a setting chosen in the palette opens the Settings window at its section.
void TestPaletteCatalogue::settingOpensTheSettingsWindow() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    SettingsWindow* settings = settingsWindowFor(&w);
    QVERIFY(settings && !settings->isVisible());
    CommandPalette* p = openPalette(w);
    QVERIFY(p);
    QVERIFY(selectAndRun(p, QStringLiteral("keyboard shortcuts"), QStringLiteral("actionKeyboardShortcuts")));
    QVERIFY(settings->isVisible());
    QCOMPARE(settings->currentSection(), QStringLiteral("keyboard"));
    settings->close();
}

MG_QTEST_MAIN(test_palette_catalogue, TestPaletteCatalogue)
#include "test_palette_catalogue.moc"
