// MG-395 Professional mode in the Studio 2.0 shell (--shell=studio2): the level switch (header toggle, Ctrl+Shift+L,
// View > Professional level) changes panels only - never the document, its history, revision, selection or transport;
// every catalogued panel (the 16 classic docks and the shell's arrangement docks) has a Professional home and opens from
// View > Panels at both levels; default layouts per workspace x level; the arrangement timeline above the layered roll
// and the velocity/expression lanes below it only at the Professional level; Save/Reset layout per workspace and level.
#include "mg_test_main.h"
#include <QAction>
#include <QDockWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <set>

#include "expression_lane.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/layout.h"
#include "midigenesis/shell/pages.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "timeline_view.h"
#include "velocity_lane.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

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
Composition song() {
    Composition c;
    c.title = "Pro";
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i % 7;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}
// Load-robust (chore C8, 2026-12-06): test_professional_mode failed under parallel ctest and build load and passed
// alone. The studio folds panel areas automatically (MG-402) 60 ms after a level or page change when the window is
// too small for them; on a quiet machine the checks ran before that debounced fold, under load after it, so the
// visible docks differed from the default layout (reproduced by a 150 ms wait in settle()). The window now has room
// for every area, so no automatic fold can change what the checks see, however late it runs.
void showRoomy(QWidget& w) {
    w.resize(2400, 1500);
    w.show();
}
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}
std::set<QString> visibleCatalogDocks(MainWindow& w) {
    std::set<QString> out;
    for (const auto& p : shell::panelCatalog()) {
        auto* d = w.findChild<QDockWidget*>(QString::fromUtf8(p.dock.data(), int(p.dock.size())));
        if (d && !d->isHidden()) out.insert(d->objectName());
    }
    return out;
}
std::set<QString> expected(MainWindow& w, Workspace ws, Level l) {
    std::set<QString> out;
    for (auto d : shell::defaultPanels(ws, l)) {
        const QString name = QString::fromUtf8(d.data(), int(d.size()));
        if (w.findChild<QDockWidget*>(name)) out.insert(name);  // the Library dock may be unavailable
    }
    return out;
}
}  // namespace

class TestProfessionalMode : public QObject {
    Q_OBJECT
private slots:
    void levelSwitchKeepsTheSameProject();
    void defaultLayoutsPerWorkspaceAndLevel();
    void everyPanelAvailableAtBothLevels();
    void professionalPartsOfTheEditPage();
    void savedLayoutRoundTripRestartAndReset();
};

void TestProfessionalMode::levelSwitchKeepsTheSameProject() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showRoomy(w);
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch += 2; return okStatus(); }));
    QVERIFY(w.document()->apply("second edit", [](Composition& c) { c.tracks[0].notes[0].pitch += 2; return okStatus(); }));
    w.document()->undo();
    QVERIFY(w.document()->canUndo() && w.document()->canRedo());
    QVERIFY(s->selection().selectTrack(w.document()->comp().tracks[0].id));
    w.findChild<QAction*>("actionPlay")->trigger();
    QVERIFY(w.transport()->isPlaying());
    w.transport()->seek(1.0);  // without an audio device the position moves only when it is set
    const double position = w.transport()->snapshot().position;
    QVERIFY(position > 0.0);
    StudioDocument* doc = w.document();
    const QString rev = doc->revisionToken();
    const std::string text = toJson(doc->comp()).dump();
    const bool dirty = doc->dirty();
    const auto selSerial = s->selection().serial();
    auto* toggle = w.findChild<QAction*>("actionToggleLevel");
    QVERIFY(toggle);
    QCOMPARE(toggle->shortcut(), QKeySequence("Ctrl+Shift+L"));
    int switches = 0;
    for (Workspace ws : shell::kWorkspaces) {
        QVERIFY(s->switchTo(ws));
        for (int k = 0; k < 2; ++k) {
            if (k == 0) toggle->trigger();
            else QTest::mouseClick(s->levelToggle(), Qt::LeftButton);
            settle();
            ++switches;
            QCOMPARE(w.document(), doc);  // no new project
            QCOMPARE(doc->revisionToken(), rev);
            QCOMPARE(toJson(doc->comp()).dump(), text);
            QVERIFY(doc->canUndo());
            QVERIFY(doc->canRedo());
            QCOMPARE(doc->dirty(), dirty);
            QCOMPARE(s->selection().serial(), selSerial);
            QVERIFY(w.transport()->isPlaying());
            QCOMPARE(w.transport()->snapshot().position, position);
        }
    }
    QCOMPARE(switches, 10);
    // and back the other way through the keyboard shortcut
    for (Workspace ws : shell::kWorkspaces) {
        QVERIFY(s->switchTo(ws));
        QTest::keyClick(&w, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
        settle();
        QTest::keyClick(&w, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
        settle();
        switches += 2;
        QCOMPARE(doc->revisionToken(), rev);
        QCOMPARE(toJson(doc->comp()).dump(), text);
    }
    QCOMPARE(switches, 20);
    // undo still undoes the edit made before all the switches
    w.findChild<QAction*>("actionStop")->trigger();
    w.findChild<QAction*>("actionUndo")->trigger();
    QCOMPARE(doc->comp().tracks[0].notes[0].pitch, song().tracks[0].notes[0].pitch);
}

void TestProfessionalMode::defaultLayoutsPerWorkspaceAndLevel() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showRoomy(w);
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    for (Level l : {Level::Simple, Level::Professional}) {
        QVERIFY(s->setLevel(l));
        for (Workspace ws : shell::kWorkspaces) {
            QVERIFY(s->switchTo(ws));
            settle();
            QVERIFY2(visibleCatalogDocks(w) == expected(w, ws, l),
                     qPrintable(QString("%1/%2").arg(QString::fromUtf8(shell::workspaceId(ws).data()), QString::fromUtf8(shell::levelId(l).data()))));
        }
    }
    QCOMPARE(w.presentation()->model().level(), Level::Professional);
    QVERIFY(w.findChild<QAction*>("actionToggleLevel")->isChecked());
}

void TestProfessionalMode::everyPanelAvailableAtBothLevels() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showRoomy(w);
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    int opened = 0;
    for (Level l : {Level::Simple, Level::Professional}) {
        QVERIFY(s->setLevel(l));
        for (const auto& p : shell::panelCatalog()) {
            const QString name = QString::fromUtf8(p.dock.data(), int(p.dock.size()));
            auto* dock = w.findChild<QDockWidget*>(name);
            if (!dock) {
                QCOMPARE(name, QString("dockLibrary"));  // only the library may be unavailable (no database)
                continue;
            }
            QVERIFY(s->switchTo(Workspace::Compose));
            settle();
            // the View > Panels command of this dock
            QAction* show = nullptr;
            static const QStringList viewPanelCommands{"actionInstrumentPreview", "actionInstrumentBrowser", "actionTrackMixer",
                                                       "actionComposerWorkbench"};
            for (auto* a : w.findChildren<QAction*>()) {
                if (!a->objectName().startsWith("actionShow") && !viewPanelCommands.contains(a->objectName())) continue;
                dock->hide();
                a->trigger();
                settle();
                if (!dock->isHidden()) { show = a; break; }
            }
            // MG-596: the four built panels hosted on their pages have no View > Panels mirror; their page shows them.
            bool built = false;
            for (const auto& b : shell::builtPanelDocks()) built = built || b.dock == p.dock;
            if (!show && built) {
                const auto bp = std::find_if(shell::builtPanelDocks().begin(), shell::builtPanelDocks().end(), [&](const auto& b) { return b.dock == p.dock; });
                QVERIFY(s->setLevel(Level::Professional));
                QVERIFY(s->switchTo(bp->page == shell::StudioPage::Review ? Workspace::History : shell::workspaceForPage(bp->page)));
                settle();
                QVERIFY2(!dock->isHidden(), qPrintable(name + " not on its page"));
                QVERIFY(s->setLevel(l));
                ++opened;
                continue;
            }
            // MG-596 x MG-600: a dock whose content the Review hub adopted opens in Review (the dock keeps "Moved to Review").
            if (!show && shell::reviewHubDock(p.dock)) {
                w.showPanel(name);
                settle();
                QCOMPARE(s->currentPage(), shell::StudioPage::Review);
                QVERIFY2(s->reviewHub() && s->reviewHub()->viewHere(StudioShell::reviewViewFor(name)), qPrintable(name));
                ++opened;
                continue;
            }
            QVERIFY2(show, qPrintable("no View > Panels command opens " + name));
            ++opened;
        }
    }
    QVERIFY(opened >= 40);
    // every panel has a professional home on a page, or (MG-596) its only anchor is the Panels tab
    std::set<std::string> homes;
    for (Workspace ws : shell::kWorkspaces)
        for (auto dname : shell::defaultPanels(ws, Level::Professional)) homes.insert(std::string(dname));
    for (const auto& p : shell::panelCatalog()) QVERIFY(homes.count(std::string(p.dock)) == 1 || shell::panelsTabOnlyDock(p.dock) || shell::reviewHubDock(p.dock));
}

void TestProfessionalMode::professionalPartsOfTheEditPage() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    showRoomy(w);
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    StudioShell* s = w.studioShell();
    w.document()->setComposition(song(), "seed");
    QVERIFY(s->switchTo(Workspace::Edit));
    QVERIFY(s->setLevel(Level::Simple));
    settle();
    QVERIFY(s->editTimeline()->isHidden());
    QVERIFY(s->velocityLane()->isHidden());
    QVERIFY(s->expressionLane()->isHidden());
    QVERIFY(s->setLevel(Level::Professional));
    settle();
    QVERIFY(!s->editTimeline()->isHidden());
    QVERIFY(!s->velocityLane()->isHidden());
    QVERIFY(!s->expressionLane()->isHidden());
    QCOMPARE(s->velocityLane()->roll(), s->layeredRoll());
    QVERIFY(!s->velocityLane()->bars().empty());  // lanes read the same song through the roll
    QVERIFY(s->page(Workspace::Edit)->isAncestorOf(s->editTimeline()));
}

void TestProfessionalMode::savedLayoutRoundTripRestartAndReset() {
    // MG-596: on the Edit page (the Analyze panels now live in the Review hub, not in a dock layout).
    QTemporaryDir d;
    {
        MainWindow w(opts(d));
        showRoomy(w);
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(Level::Professional));
        QVERIFY(s->switchTo(Workspace::Edit));
        settle();
        auto* eval = w.findChild<QDockWidget*>("dockChords");
        QVERIFY(!eval->isHidden());
        eval->hide();  // the musician closes a default panel
        w.findChild<QAction*>("actionSaveLayout")->trigger();
        QVERIFY(s->switchTo(Workspace::Arrange));
        settle();
        QVERIFY(s->switchTo(Workspace::Edit));
        settle();
        QVERIFY(eval->isHidden());                                             // round trip keeps it
        QVERIFY(!w.findChild<QDockWidget*>("dockTracks")->isHidden());
    }
    {
        MainWindow w(opts(d));  // restart with the same per-user settings
        showRoomy(w);
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioShell* s = w.studioShell();
        QCOMPARE(w.presentation()->model().level(), Level::Professional);  // level restored
        QCOMPARE(s->workspace(), Workspace::Edit);
        settle();
        auto* eval = w.findChild<QDockWidget*>("dockChords");
        QVERIFY(eval->isHidden());
        w.findChild<QAction*>("actionResetLayout")->trigger();
        settle();
        QVERIFY(!eval->isHidden());  // default again
        QSettings st(d.filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(!st.contains("shell/layout/edit/professional"));
    }
}

MG_QTEST_MAIN(test_professional_mode, TestProfessionalMode)
#include "test_professional_mode.moc"
