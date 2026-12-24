// MG-3030 (CAP gui-studio, AC-1; specs/3030-mg-3030-cap-gui-studio-studio-screen-eng) backlog.cap_3030.ac01_two_panels_docked:
// the two panels that no one could open are docks of the studio window (offscreen, professional level):
//   - Boundary cadences on the Arrange page, tabbed with the Harmony lane; Punch joins on the Edit page, tabbed with the
//     Section inspector; both reached from the Panels tab by keyboard and listed in the command palette;
//   - a three-section song lists three boundaries, and choosing one moves the song position to its bar;
//   - Punch joins follows the shared selection: a range on one track shows both joins, no range says what to do;
//   - at the simple level both are hidden; a layout saved before the docks existed opens with both hidden;
//   - PF-4: a studio built without the Punch joins dock fails the same checks.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QtTest>

#include "boundary_cadence_panel.h"
#include "command_palette.h"
#include "mainwindow.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/range.h"
#include "panels_tab.h"
#include "punch_join_panel.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::Level;
using mg::shell::Workspace;

namespace {

constexpr Tick kBeat = 480;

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
void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

// Three two-bar sections (A, B, C) closing with cadences, one piano track (id 7), as test_boundary_cadence_panels.
Composition song() {
    Composition c;
    c.title = "Docks";
    Track t;
    t.id = 7;
    t.name = "piano";
    auto chord = [&t](int beat, int beats, const std::vector<int>& pitches) {
        for (int p : pitches) {
            Note n;
            n.id = 1000 + t.notes.size();
            n.start = beat * kBeat;
            n.duration = beats * kBeat;
            n.pitch = p;
            t.notes.push_back(n);
        }
    };
    const std::vector<int> C = {48, 60, 64, 67, 72}, G = {43, 59, 62, 67, 74}, F = {41, 60, 65, 69, 77};
    auto cad = [&](int bar, const std::vector<int>& a, const std::vector<int>& b, const std::vector<int>& d) {
        chord(bar * 4, 4, a);
        chord(bar * 4 + 4, 2, b);
        chord(bar * 4 + 6, 2, d);
    };
    cad(0, C, G, C);
    cad(2, F, G, C);
    cad(4, C, F, C);
    c.tracks.push_back(t);
    for (auto [label, start] : {std::pair{"A", 0}, std::pair{"B", 2}, std::pair{"C", 4}}) {
        Section x;
        x.label = label;
        x.type = "custom";
        x.startBar = start;
        x.bars = 2;
        c.sections.push_back(x);
    }
    return c;
}

// What a person needs to reach both panels; empty when nothing is missing.
QString reachProblems(MainWindow& w) {
    QStringList out;
    struct Want {
        const char* dock;
        const char* title;
        const char* neighbour;
        Workspace page;
    };
    for (const Want& x : {Want{"dockBoundaryCadences", "Boundary cadences", "dockHarmonyLane", Workspace::Arrange},
                          Want{"dockPunchJoins", "Punch joins", "dockSectionEdit", Workspace::Edit}}) {
        if (!w.studioShell()->switchTo(x.page)) out << QStringLiteral("%1: its page does not open").arg(x.dock);
        QApplication::processEvents();  // Qt names the tab group of a dock only while the dock is on the page
        auto* dock = w.findChild<QDockWidget*>(QString::fromLatin1(x.dock));
        if (!dock) {
            out << QStringLiteral("%1: no dock").arg(x.dock);
            continue;
        }
        if (dock->accessibleName() != QLatin1String(x.title)) out << QStringLiteral("%1: spoken name '%2'").arg(x.dock, dock->accessibleName());
        auto* neighbour = w.findChild<QDockWidget*>(QString::fromLatin1(x.neighbour));
        if (!neighbour || !w.tabifiedDockWidgets(neighbour).contains(dock)) out << QStringLiteral("%1: not tabbed with %2").arg(x.dock, x.neighbour);
        if (!w.studioShell()->panelsTab()->findAnchor(QStringLiteral("dock:%1").arg(x.dock)))
            out << QStringLiteral("%1: not in the Panels tab").arg(x.dock);
    }
    return out.join(QStringLiteral("; "));
}

QTreeWidgetItem* treeItem(QTreeWidget* tree, const QString& id) {
    for (int g = 0; g < tree->topLevelItemCount(); ++g)
        for (int i = 0; i < tree->topLevelItem(g)->childCount(); ++i)
            if (tree->topLevelItem(g)->child(i)->data(0, Qt::UserRole + 1).toString() == id) return tree->topLevelItem(g)->child(i);
    return nullptr;
}

}  // namespace

class TestStudioDocksMg3030 : public QObject {
    Q_OBJECT
private slots:
    void twoPanelsDocked() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        StudioShell* s = w.studioShell();
        w.document()->setComposition(song(), QStringLiteral("load"));
        const QString before = QString::fromStdString(toJson(w.document()->comp()).dump());
        QVERIFY(s->setLevel(Level::Professional));
        const QString problems = reachProblems(w);
        QVERIFY2(problems.isEmpty(), qPrintable(problems));

        // Arrange: Boundary cadences is on the page; three boundaries; choosing one moves the song position.
        QVERIFY(s->switchTo(Workspace::Arrange));
        settle();
        auto* bd = w.findChild<QDockWidget*>("dockBoundaryCadences");
        QVERIFY(!bd->isHidden());
        auto* cadences = w.findChild<BoundaryCadencePanel*>();
        QVERIFY(cadences);
        QCOMPARE(cadences->rowCount(), 3);
        QVERIFY(cadences->selectBoundary(1));
        QVERIFY2(w.statusBar()->currentMessage() == QStringLiteral("Bar 5"), qPrintable(w.statusBar()->currentMessage()));

        // Edit: Punch joins follows the shared selection.
        QVERIFY(s->switchTo(Workspace::Edit));
        settle();
        auto* pd = w.findChild<QDockWidget*>("dockPunchJoins");
        QVERIFY(!pd->isHidden());
        auto* punch = w.findChild<PunchJoinPanel*>();
        QVERIFY(punch);
        QCOMPARE(punch->joinText(), QStringLiteral("Select a range on one track to see its joins."));
        const Composition& c = w.document()->comp();
        auto timeline = tl::Timeline::build(c);
        QVERIFY(timeline.ok());
        auto range = tl::selectTicks(timeline.value(), c, 2 * kBeat, 4 * kBeat, {StableId(7)});
        QVERIFY(range.ok());
        QVERIFY(s->selection().setRange(std::move(range.value())));
        settle();
        QVERIFY2(punch->joinText().contains("In join:") && punch->joinText().contains("Out join:"), qPrintable(punch->joinText()));
        QVERIFY(s->selection().clearRange());
        QCOMPARE(punch->joinText(), QStringLiteral("Select a range on one track to see its joins."));

        // The Panels tab opens each by keyboard (Return on its row); the palette lists both by name.
        QVERIFY(s->showTopTab(shell::TopTab::Panels));
        settle();
        QTreeWidget* tree = s->panelsTab()->tree();
        for (const QString id : {QStringLiteral("dock:dockBoundaryCadences"), QStringLiteral("dock:dockPunchJoins")}) {
            QTreeWidgetItem* row = treeItem(tree, id);
            QVERIFY2(row, qPrintable(id));
            tree->setFocus();
            tree->setCurrentItem(row);
            QTest::keyClick(tree, Qt::Key_Return);
            settle();
            QVERIFY2(s->panelsTab()->currentPanel() == id, qPrintable(s->panelsTab()->currentPanel() + " " + s->panelsTab()->lastMessage()));
        }
        QVERIFY(s->showTopTab(shell::TopTab::Studio));
        settle();
        CommandPalette* palette = w.commandPalette();
        palette->open();
        QStringList labels;
        for (const auto& e : palette->entries())
            if (e.available) labels << QString::fromStdString(e.label);
        QVERIFY2(labels.contains("Boundary cadences") && labels.contains("Punch joins"), qPrintable(labels.join(", ")));
        QTest::keyClick(palette->query(), Qt::Key_Escape);
        settle();

        // Simple level: hidden on both pages.
        QVERIFY(s->setLevel(Level::Simple));
        for (Workspace ws : {Workspace::Arrange, Workspace::Edit}) {
            QVERIFY(s->switchTo(ws));
            settle();
            QVERIFY(bd->isHidden() && pd->isHidden());
        }
        // Read only: nothing above changed the song.
        QCOMPARE(QString::fromStdString(toJson(w.document()->comp()).dump()), before);
        // US1/AC4: the same notes without sections: the list is empty and the panel says what to do.
        Composition bare = song();
        bare.sections.clear();
        w.document()->setComposition(bare, QStringLiteral("load"));
        settle();
        QCOMPARE(cadences->rowCount(), 0);
        auto* detail = cadences->findChild<QPlainTextEdit*>("boundaryCadenceDetail");
        QVERIFY(detail);
        QCOMPARE(detail->toPlainText(), QStringLiteral("No sections yet: add sections in the Section inspector."));
    }

    // FR-007: a layout saved by a studio without the two docks opens with both hidden; the person can still show them.
    void oldLayoutKeepsThemHidden() {
        QTemporaryDir d;
        {
            MainWindow old(opts(d));
            StudioShell* s = old.studioShell();
            QVERIFY(s->setLevel(Level::Professional));
            QVERIFY(s->switchTo(Workspace::Arrange));
            settle();
            // The studio before MG-3030. Qt keeps the name of a deleted dock in the saved layout, so the name goes first.
            for (const char* name : {"dockBoundaryCadences", "dockPunchJoins"}) {
                auto* dock = old.findChild<QDockWidget*>(QString::fromLatin1(name));
                QVERIFY(dock);
                dock->setObjectName(QStringLiteral("dockNotKnown"));
                delete dock;
            }
            s->saveCurrentLayout();
        }
        MainWindow w(opts(d));
        StudioShell* s = w.studioShell();
        QVERIFY(s->setLevel(Level::Professional));
        QVERIFY(s->switchTo(Workspace::Arrange));
        settle();
        auto* bd = w.findChild<QDockWidget*>("dockBoundaryCadences");
        QVERIFY(bd && bd->isHidden());
        QVERIFY(!w.findChild<QDockWidget*>("dockHarmonyLane")->isHidden());  // the saved arrangement still applies
        w.showPanel(QStringLiteral("dockBoundaryCadences"));
        settle();
        QVERIFY(!bd->isHidden());
        // A layout saved with the dock shown keeps it shown.
        s->saveCurrentLayout();
        QVERIFY(s->switchTo(Workspace::Edit));
        QVERIFY(s->switchTo(Workspace::Arrange));
        settle();
        QVERIFY(!bd->isHidden());
    }

    // PF-4: the same checks fail for a studio without the Punch joins dock.
    void plantedMissingDock() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        delete w.findChild<QDockWidget*>("dockPunchJoins");
        const QString problems = reachProblems(w);
        QVERIFY2(problems.contains("dockPunchJoins: no dock"), qPrintable(problems));
    }
};

MG_QTEST_MAIN(test_studio_docks_mg3030, TestStudioDocksMg3030)
#include "test_studio_docks_mg3030.moc"
