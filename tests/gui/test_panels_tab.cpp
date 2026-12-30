// MG-597 Panels tab: the second top-level tab beside Studio (Ctrl+Tab or one click; accessible tab bar).
// - every catalogued panel (ia-catalogue.json item with a Panels group) has an anchor in its group, with the catalogue
//   name, purpose and help line shown on top when opened;
// - opening a panel there MOVES its content (same widget, same state); its dock shows "Show here"; opening it from its
//   page (showPanel, the View > Panels mirror, the placeholder, Show on its page) moves it back;
// - switching tabs never changes the song, revision, selection, locks or transport (playing);
// - Studio docks are hidden while Panels is shown and come back exactly; F6 still works; Reset layout returns panels;
// - the anchor() seam; the classic shell has no top-level tabs.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>
#include <cmath>
#include <set>

#include "keymap.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"
#include "panel_help.h"
#include "panels_tab.h"
#include "review_hub.h"
#include "studio_pages.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::TopTab;
using mg::shell::Workspace;

namespace {
MainWindow::Options opts(QTemporaryDir& d, const QString& shellName = QStringLiteral("studio2")) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shellName;
    return o;
}
Composition song() {
    Composition c;
    c.title = "Panels";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k ? "Bass" : "Lead";
        t.role = k ? TrackRole::Bass : TrackRole::Lead;
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = (k ? 40 : 64) + i % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::string canon(const Composition& c) { return toJson(c).dump(); }
QString q(const std::string& s) { return QString::fromStdString(s); }
std::set<QString> openDocks(MainWindow& w) {
    std::set<QString> out;
    for (auto* d : w.findChildren<QDockWidget*>())
        if (!d->isHidden() && !d->objectName().isEmpty()) out.insert(d->objectName());
    return out;
}
}  // namespace

class TestPanelsTab : public QObject {
    Q_OBJECT
private slots:
    void topTabsAndKey();
    void everyCataloguedPanelAnchored();
    void openMovesContentAndKeepsState();
    void openFromPageMovesBack();
    void tabAnchorSelectsItsTab();
    void switchingKeepsSongSelectionTransport();
    void switchingKeepsLoopSelectionAndUnsavedValues();
    void studioDocksComeBack();
    void resetLayoutReturnsPanels();
    void anchorSeam();
    void paletteRouteOpensPageOrAnchor();
    void classicHasNoTopTabs();
};

void TestPanelsTab::topTabsAndKey() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowActive(&w));
    StudioShell* s = w.studioShell();
    QTabBar* top = s->topTabs();
    QVERIFY(top);
    QCOMPARE(top->objectName(), QString("studioPanelsTabs"));
    QCOMPARE(top->count(), 2);
    QCOMPARE(top->tabText(0), QString("Studio"));
    QCOMPARE(top->tabText(1), QString("Panels"));
    QVERIFY(!top->accessibleName().isEmpty());
    QCOMPARE(top->accessibleTabName(1), QString("Panels tab"));
    QVERIFY(top->tabToolTip(1).contains("Ctrl+Tab"));
    auto* a = w.findChild<QAction*>(q(std::string(shell::kTopTabActionId)));
    QVERIFY(a);
    QCOMPARE(a->shortcut(), QKeySequence("Ctrl+Tab"));
    QVERIFY(w.keyActionMap()->find(a->objectName()));  // in the keyboard action map
    QCOMPARE(s->topTab(), TopTab::Studio);
    QTest::keyClick(&w, Qt::Key_Tab, Qt::ControlModifier);
    settle();
    QCOMPARE(s->topTab(), TopTab::Panels);
    QCOMPARE(top->currentIndex(), 1);
    QVERIFY(s->panelsTab()->isVisible());
    QVERIFY(!s->pages()->isVisible());
    QVERIFY(!s->workspaceTabs()->isVisible());  // the page tabs belong to the Studio tab
    QTest::keyClick(&w, Qt::Key_Tab, Qt::ControlModifier);
    settle();
    QCOMPARE(s->topTab(), TopTab::Studio);
    QVERIFY(s->pages()->isVisible());
    // one click
    QTest::mouseClick(top, Qt::LeftButton, {}, top->tabRect(1).center());
    settle();
    QCOMPARE(s->topTab(), TopTab::Panels);
    // a page key from the Panels tab returns to the Studio tab on that page
    QTest::keyClick(&w, Qt::Key_2, Qt::ControlModifier);
    settle();
    QCOMPARE(s->topTab(), TopTab::Studio);
    QCOMPARE(s->workspace(), Workspace::Edit);
    // F6 region jumps still work in both tabs
    QVERIFY(w.findChild<QAction*>("actionNextPanel"));
    QCOMPARE(w.findChild<QAction*>("actionNextPanel")->shortcut(), QKeySequence(Qt::Key_F6));
}

void TestPanelsTab::everyCataloguedPanelAnchored() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    PanelsTab* p = w.studioShell()->panelsTab();
    QVERIFY(p);
    const auto& cat = shell::iaCatalogue();
    const auto panels = cat.panels("studio2");
    QVERIFY(panels.size() >= 67);
    QStringList missing;
    for (const shell::IaItem* it : panels) {
        const PanelsTab::Anchor* a = p->findAnchor(q(it->id));
        if (!a) { missing << q(it->id); continue; }
        QCOMPARE(a->group, q(it->panelsGroup));
        QCOMPARE(a->name, q(it->name));
        QCOMPARE(a->help, q(it->help));
        QVERIFY2(w.findChild<QDockWidget*>(a->dock) || a->dock == "dockLibrary" || (!a->hubView.isEmpty() && w.studioShell()->reviewHub()->view(a->hubView)),
                 qPrintable(a->id + " dock " + a->dock));
    }
    QVERIFY2(missing.isEmpty(), qPrintable(missing.join(", ")));
    // the tree shows the eight groups in catalogue order, each panel under its group
    QTreeWidget* tree = p->tree();
    QCOMPARE(tree->topLevelItemCount(), int(cat.panelsGroups.size()));
    int leaves = 0;
    for (int g = 0; g < tree->topLevelItemCount(); ++g) {
        QCOMPARE(tree->topLevelItem(g)->text(0), q(cat.panelsGroups[std::size_t(g)].name));
        leaves += tree->topLevelItem(g)->childCount();
        for (int i = 0; i < tree->topLevelItem(g)->childCount(); ++i)
            QVERIFY(!tree->topLevelItem(g)->child(i)->toolTip(0).isEmpty());  // the one-line purpose
    }
    QCOMPARE(leaves, int(panels.size()));
    QVERIFY(!tree->accessibleName().isEmpty());
}

void TestPanelsTab::openMovesContentAndKeepsState() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    PanelsTab* p = s->panelsTab();
    auto* dock = w.findChild<QDockWidget*>("dockMgl");
    QVERIFY(dock);
    QWidget* content = dock->widget();
    // some state inside the panel: text typed in its first line edit or text edit
    auto* field = content->findChild<QWidget*>();
    QVERIFY(field);
    content->setProperty("mgTestState", 42);
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(p->open("dock:dockMgl"));
    settle();
    QCOMPARE(p->currentPanel(), QString("dock:dockMgl"));
    QVERIFY(p->host()->isAncestorOf(content));  // the same widget moved here
    QVERIFY(dock->widget() != content);
    QVERIFY(dock->findChild<QPushButton*>("panelsShowHere"));
    QCOMPARE(content->property("mgTestState").toInt(), 42);
    const shell::IaItem* it = shell::iaCatalogue().find("dock:dockMgl");
    QCOMPARE(p->titleLabel()->text(), q(it->name));
    QVERIFY(p->purposeLabel()->text().contains(q(it->purpose)));
    // MG-599 reuse: the dock's own help header moved here with the content; exactly one help line for the panel
    QVERIFY(p->helpHeader());
    QCOMPARE(p->helpHeader()->helpText(), q(it->help));
    QVERIFY(p->host()->isAncestorOf(p->helpHeader()));
    QCOMPARE(p->findChildren<PanelHelpHeader*>().size(), qsizetype(1));
    QVERIFY(p->introLabel()->isHidden());
    // it stays across tab switches
    QVERIFY(s->showTopTab(TopTab::Studio));
    QVERIFY(s->showTopTab(TopTab::Panels));
    QCOMPARE(p->currentPanel(), QString("dock:dockMgl"));
    QVERIFY(p->host()->isAncestorOf(content));
    // opening another panel returns the first one to its dock
    QVERIFY(p->open("dock:dockGenerators"));
    QCOMPARE(dock->widget(), content);
    QCOMPARE(content->property("mgTestState").toInt(), 42);
    QVERIFY(!p->open("dock:nope"));
    QVERIFY(!p->lastMessage().isEmpty());
}

void TestPanelsTab::openFromPageMovesBack() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    PanelsTab* p = s->panelsTab();
    auto* dock = w.findChild<QDockWidget*>("dockTracks");
    QWidget* content = dock->widget();
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(p->open("dock:dockTracks"));
    QVERIFY(p->holds("dockTracks"));
    // the View > Panels mirror (opened from its page): back in its dock, the Studio tab in front
    w.findChild<QAction*>("actionShowTracks")->trigger();
    settle();
    QCOMPARE(s->topTab(), TopTab::Studio);
    QCOMPARE(dock->widget(), content);
    QVERIFY(!dock->isHidden());
    QVERIFY(p->currentPanel().isEmpty());
    // the placeholder's Show here button
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(p->open("dock:dockTracks"));
    QVERIFY(s->showTopTab(TopTab::Studio));
    auto* here = dock->findChild<QPushButton*>("panelsShowHere");
    QVERIFY(here);
    here->click();
    settle();
    QCOMPARE(dock->widget(), content);
    // Show on its page: back on the page that shows it (Edit), the Studio tab in front
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(p->open("dock:dockTracks"));
    QVERIFY(p->showOnPageButton()->isEnabled());
    p->showOnPageButton()->click();
    settle();
    QCOMPARE(s->topTab(), TopTab::Studio);
    QCOMPARE(dock->widget(), content);
    QVERIFY(!dock->isHidden());
    QVERIFY(shell::stepsToPanel(s->currentPage(), s->level(), "dockTracks") == 0);
}

void TestPanelsTab::tabAnchorSelectsItsTab() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    PanelsTab* p = s->panelsTab();
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(p->open("tab:dockComposer/plan_card"));
    auto* tabs = p->host()->findChild<QTabWidget*>("composerTabs");
    QVERIFY(tabs);
    QCOMPARE(tabs->currentWidget()->property("mgTab").toString(), QString("plan_card"));
    QVERIFY(p->open("tab:dockComposer/brief"));  // same dock: stays here, other tab
    QCOMPARE(tabs->currentWidget()->property("mgTab").toString(), QString("brief"));
    QVERIFY(p->host()->isAncestorOf(tabs));
    settle();  // the dock help follows the tab in front (queued)
    QVERIFY(p->helpHeader());
    QCOMPARE(p->helpHeader()->tabId(), QString("tab:dockComposer/brief"));
    QCOMPARE(p->helpHeader()->tabHelpText(), q(shell::iaCatalogue().find("tab:dockComposer/brief")->help));
    QVERIFY(p->open("tab:dockCompare/diff"));  // held by the MG-600 Review hub: taken from it, the hub shows "Show here"
    QVERIFY(w.findChild<QDockWidget*>("dockComposer")->isAncestorOf(tabs));  // the composer went back
    ReviewHub* hub = s->reviewHub();
    QVERIFY(hub && !hub->viewHere("compare"));
    QVERIFY(p->host()->isAncestorOf(hub->view("compare")));
    QCOMPARE(p->heldDock(), QString("review:compare"));
    QVERIFY(p->returnToPage("dockCompare"));
    QVERIFY(hub->viewHere("compare"));
}

void TestPanelsTab::switchingKeepsSongSelectionTransport() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    const std::string music = canon(w.document()->comp());
    const QString rev = w.document()->revisionToken();
    QVERIFY(s->selection().selectTrack(w.document()->comp().tracks[0].id));
    const auto selSerial = s->selection().serial();
    QVERIFY(s->switchTo(Workspace::Arrange));
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    double last = w.transport()->snapshot().position;
    for (int round = 0; round < 4; ++round) {
        s->toggleTopTab(shell::CommandSource::Shortcut);
        settle();
        if (round % 2 == 0) QVERIFY(s->panelsTab()->open(round == 0 ? "dock:dockTracks" : "tab:dockRoles/catalog"));
        QVERIFY2(w.transport()->isPlaying(), "switching stopped playback");
        const double pos = w.transport()->snapshot().position;
        QVERIFY2(pos >= last, "switching rewound the playhead");
        last = pos;
        QCOMPARE(canon(w.document()->comp()), music);  // tracks, notes, locks
        QCOMPARE(w.document()->revisionToken(), rev);
        QCOMPARE(s->selection().serial(), selSerial);
        QCOMPARE(s->workspace(), Workspace::Arrange);  // the Studio page is remembered
    }
    w.findChild<QAction*>("actionStop")->trigger();
}

// MG-2573 (R8-300 AC-1): while the song plays in a loop, switching the top tab, the workspace page and the place of a
// panel keeps the loop, the selected notes and track, the playhead (still in the loop) and values typed but not applied.
void TestPanelsTab::switchingKeepsLoopSelectionAndUnsavedValues() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    settle();
    QVERIFY(s->setLevel(Level::Professional));
    QVERIFY(s->switchTo(Workspace::Edit));
    const QString rev = w.document()->revisionToken();
    const Track lead = w.document()->comp().tracks[0];
    QVERIFY(s->selection().selectTrack(lead.id));
    QVERIFY(s->selection().setNotes({lead.notes[2].id, lead.notes[5].id}));
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    w.transport()->setLoop(1.0, 5.0);
    w.transport()->seek(2.0);
    // typed or chosen, not applied: the track name and the program of the Track manager
    auto* name = w.findChild<QLineEdit*>("trackManagerName");
    auto* program = w.findChild<QSpinBox*>("trackManagerProgram");
    QVERIFY(name && program);
    name->setText("Half-typed name");
    program->setValue(program->value() + 7);
    const int wantProgram = program->value();
    const auto notes = s->selection().notes();
    const auto tracks = s->selection().tracks();
    auto kept = [&](const QString& after) {
        settle();
        const auto t = w.transport()->snapshot();
        QString bad;
        if (!w.transport()->isPlaying()) bad += " not playing;";
        if (t.loopStart != 1.0 || t.loopEnd != 5.0) bad += QStringLiteral(" loop %1-%2;").arg(t.loopStart).arg(t.loopEnd);
        // Without an audio device nothing is read from the song, so the playhead stays at 2.0 while it plays: any other place is a reset.
        if (std::abs(t.position - 2.0) > 1e-6) bad += QStringLiteral(" position %1;").arg(t.position);
        if (s->selection().notes() != notes) bad += " selected notes;";
        if (s->selection().tracks() != tracks || s->selection().activeTrack() != lead.id) bad += " selected track;";
        if (name->text() != "Half-typed name") bad += " typed name '" + name->text() + "';";
        if (program->value() != wantProgram) bad += " chosen program;";
        if (w.document()->revisionToken() != rev) bad += " the song changed;";
        return bad.isEmpty() ? QString() : after + ":" + bad;
    };
    QCOMPARE(kept("start"), QString());
    QVERIFY(s->showTopTab(TopTab::Panels));
    QCOMPARE(kept("Panels tab"), QString());
    QVERIFY(s->panelsTab()->open("dock:dockTrackManager"));
    QVERIFY(s->panelsTab()->host()->isAncestorOf(name));
    name->setFocus();
    QCOMPARE(kept("panel moved to the Panels tab"), QString());
    QVERIFY(s->panelsTab()->open("dock:dockTracks"));
    QCOMPARE(kept("another panel in the Panels tab"), QString());
    QVERIFY(s->showTopTab(TopTab::Studio));
    QCOMPARE(kept("Studio tab"), QString());
    w.showPanel("dockTrackManager");
    QCOMPARE(kept("panel back on its page"), QString());
    for (Workspace ws : {Workspace::Arrange, Workspace::Analyze, Workspace::Compose, Workspace::Edit}) {
        QVERIFY(s->switchTo(ws));
        QCOMPARE(kept(q("page " + std::string(shell::workspaceId(ws)))), QString());
    }
    // stopped: the playhead stays exactly where it is
    w.transport()->pause();
    const double at = w.transport()->snapshot().position;
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(s->showTopTab(TopTab::Studio));
    settle();
    QCOMPARE(w.transport()->snapshot().position, at);
    QCOMPARE(w.transport()->snapshot().loopEnd, 5.0);
}

void TestPanelsTab::studioDocksComeBack() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.resize(1600, 1000);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    QVERIFY(s->setLevel(Level::Professional));
    QVERIFY(s->switchTo(Workspace::Edit));
    settle();
    const auto before = openDocks(w);
    QVERIFY(!before.empty());
    QVERIFY(s->showTopTab(TopTab::Panels));
    settle();
    QVERIFY(openDocks(w).empty());  // the Panels tab shows panels in one place, without the Studio docks around it
    QVERIFY(s->showTopTab(TopTab::Studio));
    settle();
    const auto after = openDocks(w);
    // Same check as comparing the two sets; the message names the docks that differ (QCOMPARE prints no std::set).
    QStringList missing, extra;
    for (const auto& n : before)
        if (!after.count(n)) missing << n;
    for (const auto& n : after)
        if (!before.count(n)) extra << n;
    QVERIFY2(after == before, qPrintable("docks not back: missing [" + missing.join(", ") + "], extra [" + extra.join(", ") + "]"));
    QCOMPARE(s->workspace(), Workspace::Edit);
}

void TestPanelsTab::resetLayoutReturnsPanels() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    auto* dock = w.findChild<QDockWidget*>("dockTracks");
    QWidget* content = dock->widget();
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(s->panelsTab()->open("dock:dockQuality"));  // a Review hub view
    QVERIFY(!s->reviewHub()->viewHere("quality"));
    w.findChild<QAction*>("actionResetLayout")->trigger();
    settle();
    QVERIFY(s->reviewHub()->viewHere("quality"));
    QVERIFY(s->showTopTab(TopTab::Panels));
    QVERIFY(s->panelsTab()->open("dock:dockTracks"));
    w.findChild<QAction*>("actionResetLayout")->trigger();
    settle();
    QCOMPARE(dock->widget(), content);
    QVERIFY(s->panelsTab()->currentPanel().isEmpty());
    QCOMPARE(s->topTab(), TopTab::Studio);
}

void TestPanelsTab::anchorSeam() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    PanelsTab* p = w.studioShell()->panelsTab();
    auto* dock = new QDockWidget(QStringLiteral("Seam"), &w);
    dock->setObjectName(QStringLiteral("dockTestSeam"));
    dock->setWidget(new QLabel(QStringLiteral("seam")));
    w.addDockWidget(Qt::RightDockWidgetArea, dock);
    QVERIFY(!p->anchor("dock:dockTestSeam", "nogroup", "dockTestSeam"));
    QVERIFY(!p->anchor("", "edit", "dockTestSeam"));
    QVERIFY(p->anchor("dock:dockTestSeam", "edit", "dockTestSeam"));
    QVERIFY(p->findAnchor("dock:dockTestSeam"));
    QVERIFY(p->open("dock:dockTestSeam"));
    QVERIFY(p->holds("dockTestSeam"));
    QVERIFY(p->returnToPage("dockTestSeam"));
    QVERIFY(!p->returnToPage("dockTestSeam"));
}

void TestPanelsTab::paletteRouteOpensPageOrAnchor() {
    // MG-598 seam: "Open panel: ..." goes to the panel's Studio page, or to its Panels-tab anchor when no page shows it.
    QTemporaryDir d;
    MainWindow w(opts(d));
    StudioShell* s = w.studioShell();
    QVERIFY(s->openCataloguePanel("dock:dockMgl"));  // anchored only in the Panels tab
    settle();
    QCOMPARE(s->topTab(), TopTab::Panels);
    QCOMPARE(s->panelsTab()->currentPanel(), QString("dock:dockMgl"));
    QVERIFY(s->openCataloguePanel("dock:dockTracks"));  // shown by the Edit page
    settle();
    QCOMPARE(s->topTab(), TopTab::Studio);
    QCOMPARE(s->workspace(), Workspace::Edit);
    QVERIFY(!w.findChild<QDockWidget*>("dockTracks")->isHidden());
    QVERIFY(s->panelsTab()->currentPanel() == QString("dock:dockMgl"));  // still held: opened from another page's panel
    QVERIFY(!s->openCataloguePanel("dock:nope"));
}

void TestPanelsTab::classicHasNoTopTabs() {
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("classic")));
    QVERIFY(!w.findChild<QTabBar*>("studioPanelsTabs"));
    QVERIFY(!w.findChild<QWidget*>("panelsTab"));
    QVERIFY(!w.findChild<QAction*>(q(std::string(shell::kTopTabActionId))));
}

MG_QTEST_MAIN(test_panels_tab, TestPanelsTab)
#include "test_panels_tab.moc"
