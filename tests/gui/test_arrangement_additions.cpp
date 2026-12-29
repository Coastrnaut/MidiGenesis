// MG-2967: the five additions around the timeline, in the real studio window (offscreen, offline): section inspector with
// preview then commit, track manager, harmony lane, motif lane and energy curve. One slot per addition, so a failure names
// it; each slot works from the keyboard and checks the names of the panel's controls.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "editors.h"
#include "energy_curve_panel.h"
#include "harmony_lane_panel.h"
#include "mainwindow.h"
#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/timeline/hierarchy.h"
#include "motif_lane_panel.h"
#include "section_edit_panel.h"
#include "studio_shell.h"
#include "timeline_view.h"
#include "track_manager_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string json(const Composition& c) { return toJson(c).dump(); }

// verse bars 1-4, chorus bars 5-8; bass and a lead that plays the stored motif in bar 1 and, inverted, in bar 5.
Composition song() {
    Composition c;
    c.title = "Arrange";
    c.sections = {Section{"verse", "verse", 0, 4, 0.4, 0.5, false}, Section{"chorus", "chorus", 4, 4, 0.6, 0.5, false}};
    const auto chord = [](Tick at, int root, std::vector<int> pcs, const char* symbol) {
        ChordEvent e;
        e.start = at;
        e.duration = 1920;
        e.root = root;
        e.pitchClasses = std::move(pcs);
        e.symbol = symbol;
        return e;
    };
    c.chords = {chord(0, 0, {0, 4, 7}, "C"), chord(1920, 9, {9, 0, 4}, "Am")};
    for (const char* name : {"Bass", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = c.tracks.empty() ? TrackRole::Bass : TrackRole::Lead;
        t.channel = int(c.tracks.size());
        c.tracks.push_back(t);
    }
    for (int b = 0; b < 8; ++b) c.tracks[0].notes.push_back({c.allocateId(), b * 1920, 960, 36, 90});
    gen::Motif m;
    m.id = "theme";
    m.degrees = {0, 2, 1, 4};
    m.durations = {480, 480, 240, 960};
    m.velocities = {90, 90, 90, 90};
    c.motifs.push_back(gen::toMotifDef(m, "test fixture"));
    gen::Context ctx;
    for (Tick at : {Tick(0), Tick(4 * 1920)})
        for (Note n : gen::placeMotif(at == 0 ? m : gen::invert(m), at, ctx, 60)) {
            n.id = c.allocateId();
            c.tracks[1].notes.push_back(n);
        }
    return c;
}

struct Rig {
    QTemporaryDir dir;
    std::unique_ptr<MainWindow> w;
    std::string before;
    Rig() {
        MainWindow::Options o;
        o.settingsFile = dir.filePath("settings.ini");
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        w = std::make_unique<MainWindow>(o);
        w->resize(1600, 1000);
        w->show();
        (void)QTest::qWaitForWindowActive(w.get());
        (void)w->studioShell()->setLevel(shell::Level::Professional);
        (void)w->studioShell()->switchTo(shell::Workspace::Arrange);
        doc()->loadSong(song(), QStringLiteral("fixture"));
        before = json(doc()->comp());
    }
    StudioDocument* doc() const { return w->document(); }
    // Opens the panel's dock as View > Panels does; the panel must be visible in it and have good names.
    template <class Panel>
    Panel* open(const char* dock) {
        w->showPanel(QString::fromLatin1(dock));
        QCoreApplication::processEvents();
        auto* d = w->findChild<QDockWidget*>(QString::fromLatin1(dock));
        auto* panel = w->findChild<Panel*>();
        if (!d || !panel || !d->isAncestorOf(panel) || !panel->isVisible()) return nullptr;
        const auto defects = namingDefects(panel);
        for (const auto& x : defects) qWarning() << x.rule << x.path << x.name << x.detail;
        return defects.isEmpty() ? panel : nullptr;
    }
    int undoDepth() const {
        int n = 0;
        while (doc()->canUndo()) { doc()->undo(); ++n; }
        for (int i = 0; i < n; ++i) doc()->redo();
        return n;
    }
};

template <class W>
W* child(QWidget* p, const char* name) { return p->findChild<W*>(QString::fromLatin1(name)); }

void press(QPushButton* b) {
    b->setFocus();
    QTest::keyClick(b, Qt::Key_Space);
}

void type(QLineEdit* e, const char* text) {
    e->setFocus();
    e->selectAll();
    QTest::keyClicks(e, QString::fromLatin1(text));
}
}  // namespace

class TestArrangementAdditions : public QObject {
    Q_OBJECT
private slots:
    void sectionInspector() {  // FR-001
        Rig r;
        auto* panel = r.open<SectionEditPanel>("dockSectionEdit");
        QVERIFY(panel);
        const int depth = r.undoDepth();
        // The chorus is activated on the timeline with the arrow keys.
        auto* tl = r.w->studioShell()->arrangeTimeline();
        tl->setFocus();
        QTest::keyClick(tl, Qt::Key_Right);
        QTest::keyClick(tl, Qt::Key_Right);
        QCOMPARE(child<QComboBox>(panel, "sectionEditSection")->currentIndex(), 1);
        auto* operation = child<QComboBox>(panel, "sectionEditOperation");
        QVERIFY(operation->focusPolicy() & Qt::TabFocus);
        operation->setFocus();
        QTest::keyClick(operation, Qt::Key_Down);
        QCOMPARE(operation->currentIndex(), 1);  // duplicate after itself
        press(child<QPushButton>(panel, "sectionEditPreview"));
        QVERIFY2(panel->hasValidPreview(), qPrintable(panel->summaryText()));
        QVERIFY(!panel->summaryText().isEmpty());
        QCOMPARE(json(r.doc()->comp()), r.before);
        const auto expected = arrange::previewSectionEdit(r.doc()->comp(), panel->request());
        QVERIFY(expected.ok());
        press(child<QPushButton>(panel, "sectionEditCommit"));
        QCOMPARE(json(r.doc()->comp()), json(expected->result));
        QCOMPARE(r.doc()->comp().sections.size(), std::size_t(3));
        QCOMPARE(r.undoDepth(), depth + 1);
        r.doc()->undo();
        QCOMPARE(json(r.doc()->comp()), r.before);
    }

    void trackManager() {  // FR-002
        Rig r;
        auto* panel = r.open<TrackManagerPanel>("dockTrackManager");
        QVERIFY(panel);
        const int depth = r.undoDepth();
        const StableId bass = r.doc()->comp().tracks[0].id, lead = r.doc()->comp().tracks[1].id;
        auto* list = child<QListWidget>(panel, "trackManagerList");
        list->setFocus();
        QTest::keyClick(list, Qt::Key_End);
        QCOMPARE(panel->selectedTrack(), lead);
        type(child<QLineEdit>(panel, "trackManagerName"), "Solo");
        press(child<QPushButton>(panel, "trackManagerRename"));
        QCOMPARE(r.undoDepth(), depth + 1);
        press(child<QPushButton>(panel, "trackManagerUp"));
        QCOMPARE(r.undoDepth(), depth + 2);
        const auto& tracks = r.doc()->comp().tracks;
        QCOMPARE(tracks[0].id, lead);
        QCOMPARE(tracks[0].name, std::string("Solo"));
        QCOMPARE(tracks[1].id, bass);
        const auto* shown = r.w->studioShell()->arrangeTimeline()->timeline();
        QVERIFY(shown && shown->lanes().size() == 2);
        QCOMPARE(shown->lanes()[0].trackId, lead);
        QCOMPARE(shown->lanes()[0].name, std::string("Solo"));
        r.doc()->undo();
        r.doc()->undo();
        QCOMPARE(json(r.doc()->comp()), r.before);
    }

    void harmonyLane() {  // FR-003
        Rig r;
        auto* panel = r.open<HarmonyLanePanel>("dockHarmonyLane");
        QVERIFY(panel);
        QVERIFY2(panel->laneText().contains("bar 2 beat 1, Am"), qPrintable(panel->laneText()));
        const int depth = r.undoDepth();
        auto* list = child<QListWidget>(panel, "harmonyLaneList");
        QVERIFY(list->focusPolicy() & Qt::TabFocus);
        list->setFocus();
        QTest::keyClick(list, Qt::Key_Home);
        for (int i = 1; i < list->count() && !list->currentItem()->text().contains("Am"); ++i) QTest::keyClick(list, Qt::Key_Down);
        QVERIFY(list->currentItem()->text().contains("Am"));
        type(child<QLineEdit>(panel, "harmonySymbol"), "Am7");
        press(child<QPushButton>(panel, "harmonyPreview"));
        QVERIFY2(panel->hasValidPreview(), qPrintable(panel->statusText()));
        QCOMPARE(json(r.doc()->comp()), r.before);
        press(child<QPushButton>(panel, "harmonyCommit"));
        QCOMPARE(r.doc()->comp().chords[1].symbol, std::string("Am7"));
        QCOMPARE(r.doc()->comp().chords[0].symbol, std::string("C"));
        const Composition was = song();
        QCOMPARE(r.doc()->comp().tracks[0].notes, was.tracks[0].notes);
        QCOMPARE(r.doc()->comp().tracks[1].notes, was.tracks[1].notes);
        QCOMPARE(r.undoDepth(), depth + 1);
        r.doc()->undo();
        QCOMPARE(json(r.doc()->comp()), r.before);
    }

    void motifLane() {  // FR-004
        Rig r;
        auto* panel = r.open<MotifLanePanel>("dockMotifLane");
        QVERIFY(panel);
        QVERIFY(panel->laneText().contains("Motif 'theme'") && panel->laneText().contains("inverted"));
        const StableId bass = r.doc()->comp().tracks[0].id, lead = r.doc()->comp().tracks[1].id;
        emit r.w->trackPanel()->trackActivated(bass);
        auto& shared = r.w->studioShell()->selection();
        QCOMPARE(shared.activeTrack(), bass);
        auto* list = child<QListWidget>(panel, "motifLaneList");
        list->setFocus();
        list->setCurrentRow(0);  // the motif itself: no occurrence chosen
        QVERIFY(!shared.range());
        QTest::keyClick(list, Qt::Key_Down);
        QTest::keyClick(list, Qt::Key_Down);  // the second occurrence, from bar 5
        QCOMPARE(shared.activeTrack(), lead);
        QVERIFY(shared.range());
        QCOMPARE(shared.range()->begin, Tick(4 * 1920));
        QCOMPARE(shared.range()->end, Tick(4 * 1920 + 2160));
        QCOMPARE(shared.range()->tracks, std::vector<StableId>{lead});
        QCOMPARE(json(r.doc()->comp()), r.before);
    }

    void energyCurve() {  // FR-005
        Rig r;
        auto* panel = r.open<EnergyCurvePanel>("dockEnergyCurve");
        QVERIFY(panel);
        QVERIFY2(panel->curveText().contains("chorus: target 0.60, measured "), qPrintable(panel->curveText()));
        const int depth = r.undoDepth();
        auto* section = child<QComboBox>(panel, "energyTargetSection");
        section->setFocus();
        QTest::keyClick(section, Qt::Key_End);
        auto* value = child<QDoubleSpinBox>(panel, "energyTargetValue");
        value->setFocus();
        value->selectAll();
        QTest::keyClicks(value, value->locale().toString(0.85, 'f', 2));
        QTest::keyClick(value, Qt::Key_Enter);
        press(child<QPushButton>(panel, "energySetTarget"));
        QCOMPARE(r.doc()->comp().sections[1].energy, 0.85);
        QVERIFY(panel->curveText().contains("chorus: target 0.85, measured "));
        Composition same = r.doc()->comp();
        same.sections[1].energy = 0.6;
        QCOMPARE(json(same), r.before);
        QCOMPARE(r.undoDepth(), depth + 1);
        r.doc()->undo();
        QCOMPARE(json(r.doc()->comp()), r.before);
    }
};

MG_QTEST_MAIN(test_arrangement_additions, TestArrangementAdditions)
#include "test_arrangement_additions.moc"
