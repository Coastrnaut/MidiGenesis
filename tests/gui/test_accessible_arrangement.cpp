// MG-531 accessible arrangement (offscreen). Every pointer action of the arrangement timeline is done once with the
// pointer and once with keys, on two views (each with its own shared selection) of the same song; the end states are
// compared (focused section, active and selected tracks, range, viewport/follow for navigation, last notification).
// The spoken status names the active track and section with the stored AI work of that cell; Ctrl+L gives the whole
// arrangement as text; the agent overlay panel speaks each cell with its track and section and a keyboard cell change
// lists the same ids as a click; docs/lab/engineering/rounds/round3/ux/keyboard.md lists exactly the parity table; Tab leaves the view.
#include "mg_test_main.h"
#include <QFile>
#include <QSignalSpy>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QWheelEvent>
#include <QtTest>

#include "agent_overlay_panel.h"
#include "document.h"
#include "midigenesis/arrange/accessible_arrangement.h"
#include "midigenesis/timeline/lanes.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "timeline_view.h"

using namespace mg;
using mg::gui::AgentOverlayPanel;
using mg::gui::ArrangementTimelineView;
using mg::gui::StudioDocument;

namespace {

Composition fixture() {
    Composition c;
    c.title = "Accessible arrangement fixture";
    c.sections = {Section{"Intro", "intro", 0, 4, 0.3, 0.3, false}, Section{"Verse", "verse", 4, 4, 0.5, 0.5, false},
                  Section{"Chorus", "chorus", 8, 4, 0.9, 0.6, false}};
    const char* names[] = {"Lead", "Bass", "Pad"};
    for (int t = 0; t < 3; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = names[t];
        tr.channel = t;
        for (int bar = 0; bar < 12; ++bar) tr.notes.push_back({c.allocateId(), Tick(bar) * 1920 + t * 30, 400, 48 + 5 * t, 80});
        c.tracks.push_back(tr);
    }
    return c;
}

struct Pair {
    StudioDocument doc;
    tl::SharedSelection selA, selB;
    std::unique_ptr<ArrangementTimelineView> a, b;  // a: pointer, b: keyboard
    explicit Pair(const Composition& c) {
        doc.setComposition(c, "fixture");
        a = std::make_unique<ArrangementTimelineView>(&doc);
        b = std::make_unique<ArrangementTimelineView>(&doc);
        for (auto* v : {a.get(), b.get()}) v->resize(760, 220);
        a->setSelectionModel(&selA);
        b->setSelectionModel(&selB);
    }
    QPoint marker(std::size_t i) const {
        const auto cv = a->layout().canvasViewport(a->viewport());
        return {int(a->layout().headerWidth + cv.xOfTick(a->markers()[i].begin) + 2), a->layout().markerRowY() + a->layout().markerRowHeight / 2};
    }
    QPoint header(std::size_t lane) const { return {20, tl::laneTop(a->layout(), int(lane)) + 5}; }
    QPoint bar(std::size_t lane, int barIndex) const {
        const auto cv = a->layout().canvasViewport(a->viewport());
        return {int(a->layout().headerWidth + cv.xOfTick(doc.comp().timeMap.barToTick(barIndex)) + 3), tl::laneTop(a->layout(), int(lane)) + 5};
    }
    bool sameSelection() const {
        return selA.activeTrack() == selB.activeTrack() && selA.tracks() == selB.tracks() && selA.range() == selB.range();
    }
};

void key(QWidget* w, Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier, int times = 1) {
    for (int i = 0; i < times; ++i) QTest::keyClick(w, k, m);
}

bool tickVisible(const ArrangementTimelineView& v, Tick t) {
    const auto cv = v.layout().canvasViewport(v.viewport());
    const auto x = cv.xOfTick(t);
    return x >= 0 && x < cv.width;
}

}  // namespace

class TestAccessibleArrangement : public QObject {
    Q_OBJECT
private slots:
    void markerClickEqualsArrowsAndEnter() {
        Pair p(fixture());
        QSignalSpy sa(p.a.get(), &ArrangementTimelineView::sectionActivated), sb(p.b.get(), &ArrangementTimelineView::sectionActivated);
        QSignalSpy ra(p.a.get(), &ArrangementTimelineView::rangeSelected), rb(p.b.get(), &ArrangementTimelineView::rangeSelected);
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::NoModifier, p.marker(1));
        key(p.b.get(), Qt::Key_Right, Qt::NoModifier, 2);
        QVERIFY(!p.selB.range().has_value());  // browsing does not select
        key(p.b.get(), Qt::Key_Return);
        QCOMPARE(p.a->focusedMarker(), p.b->focusedMarker());
        QVERIFY(p.sameSelection());
        QVERIFY(p.selB.range().has_value() && p.selB.range()->tracks.size() == 3);
        QCOMPARE(sa.last(), sb.last());
        QCOMPARE(ra.count(), 1);
        QCOMPARE(rb.count(), 1);
        QCOMPARE(ra.last(), rb.last());
        // Space does the same on the next section.
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::NoModifier, p.marker(2));
        key(p.b.get(), Qt::Key_Right);
        key(p.b.get(), Qt::Key_Space);
        QVERIFY(p.sameSelection());
        // Tooltip equivalent: the focused marker's description is in the spoken text.
        QVERIFY(p.b->accessibleDescription().contains(QString::fromStdString(p.b->markers()[2].description)));
        // Esc clears in both.
        key(p.a.get(), Qt::Key_Escape);
        key(p.b.get(), Qt::Key_Escape);
        QVERIFY(!p.selA.range() && !p.selB.range());
    }

    void laneClicksEqualArrows() {
        Pair p(fixture());
        QSignalSpy ta(p.a.get(), &ArrangementTimelineView::trackActivated), tb(p.b.get(), &ArrangementTimelineView::trackActivated);
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::NoModifier, p.header(1));
        key(p.b.get(), Qt::Key_Down, Qt::NoModifier, 2);
        QVERIFY(p.sameSelection());
        QCOMPARE(ta.last(), tb.last());
        // Ctrl+click header == Ctrl+Down (additive)
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::ControlModifier, p.header(2));
        key(p.b.get(), Qt::Key_Down, Qt::ControlModifier);
        QVERIFY(p.sameSelection());
        QCOMPARE(p.selB.tracks().size(), std::size_t(2));
        QCOMPARE(ta.last(), tb.last());
        // Ctrl+Up back to lane 1: the same additive call as Ctrl+click on its header.
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::ControlModifier, p.header(1));
        key(p.b.get(), Qt::Key_Up, Qt::ControlModifier);
        QVERIFY(p.sameSelection());
    }

    void barClicksEqualCtrlAndShiftArrows() {
        Pair p(fixture());
        const StableId t1 = p.doc.comp().tracks[1].id;
        // Pointer: click bar 2 of lane 1, then Shift+click bar 5.
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::NoModifier, p.bar(1, 2));
        // Keys: lane 1, bar cursor starts at the first visible bar (0), then two steps to bar 2.
        key(p.b.get(), Qt::Key_Down, Qt::NoModifier, 2);
        key(p.b.get(), Qt::Key_Right, Qt::ControlModifier, 3);
        QVERIFY(p.sameSelection());
        QVERIFY(*p.selB.range() == tl::selectBars(*p.b->timeline(), p.doc.comp(), 2, 3, {t1}).value());
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::ShiftModifier, p.bar(1, 5));
        key(p.b.get(), Qt::Key_Right, Qt::ShiftModifier, 3);
        QVERIFY(p.sameSelection());
        QVERIFY(p.b->statusText().contains("selected: Bars 3-6"));
        // Shift+arrows without any earlier bar: start at the focused section's first bar.
        Pair q(fixture());
        key(q.b.get(), Qt::Key_Down);           // lane 0
        key(q.b.get(), Qt::Key_Right, Qt::NoModifier, 2);  // Verse (bars 5-8)
        key(q.b.get(), Qt::Key_Right, Qt::ShiftModifier);
        QVERIFY(q.selB.range().has_value());
        QVERIFY(*q.selB.range() == tl::selectBars(*q.b->timeline(), q.doc.comp(), 4, 6, {q.doc.comp().tracks[0].id}).value());
        // Clamped at the last bar.
        key(q.b.get(), Qt::Key_Right, Qt::ControlModifier, 40);
        QCOMPARE(q.selB.range()->end, q.b->timeline()->endTick());
        key(q.b.get(), Qt::Key_Left, Qt::ControlModifier, 80);
        QCOMPARE(q.selB.range()->begin, Tick(0));
    }

    void navigationEqualsOverviewAndWheel() {
        Pair p(fixture());
        roll::Viewport vp = p.a->viewport();
        vp.zoom = {1, 16};  // zoomed in so the song (12 bars) is about two views wide
        vp.scrollX = 0;
        p.a->setViewport(vp);
        p.b->setViewport(vp);
        const Tick target = p.a->timeline()->endTick() - 1;
        // Overview click near the end of the strip vs End key.
        const auto& lay = p.a->layout();
        QTest::mouseClick(p.a.get(), Qt::LeftButton, Qt::NoModifier, QPoint(lay.headerWidth + lay.canvasWidth() - 3, lay.minimapHeight / 2));
        key(p.b.get(), Qt::Key_End);
        QVERIFY(tickVisible(*p.a, target));
        QVERIFY(tickVisible(*p.b, target));
        QCOMPARE(p.a->followSuspended(), p.b->followSuspended());
        QVERIFY(p.b->followSuspended());
        // Wheel down vs PageDown from the start: both move forward and suspend follow.
        p.a->setViewport(vp);
        p.b->setViewport(vp);
        QWheelEvent wheel(QPointF(300, 100), p.a->mapToGlobal(QPointF(300, 100)), QPoint(), QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                          Qt::NoScrollPhase, false);
        QApplication::sendEvent(p.a.get(), &wheel);
        key(p.b.get(), Qt::Key_PageDown);
        QVERIFY(p.a->viewport().scrollX > 0 && p.b->viewport().scrollX > 0);
        // Ctrl+wheel up vs '+': one zoom step each.
        p.a->setViewport(vp);
        p.b->setViewport(vp);
        QWheelEvent zoom(QPointF(300, 100), p.a->mapToGlobal(QPointF(300, 100)), QPoint(), QPoint(0, 120), Qt::NoButton, Qt::ControlModifier,
                         Qt::NoScrollPhase, false);
        QApplication::sendEvent(p.a.get(), &zoom);
        key(p.b.get(), Qt::Key_Plus);
        QVERIFY(p.a->viewport().zoom == p.b->viewport().zoom);
        QVERIFY(!(p.b->viewport().zoom == vp.zoom));
    }

    void edgeSongsAreSafe() {
        Composition noSections = fixture();
        noSections.sections.clear();
        Pair p(noSections);
        key(p.b.get(), Qt::Key_Right);
        key(p.b.get(), Qt::Key_Return);
        QVERIFY(!p.selB.range().has_value());
        key(p.b.get(), Qt::Key_Down);
        key(p.b.get(), Qt::Key_Right, Qt::ControlModifier);
        QVERIFY(p.selB.range().has_value());  // bars still work
        Composition noTracks;
        noTracks.sections = fixture().sections;
        Pair e(noTracks);
        key(e.b.get(), Qt::Key_Down);
        key(e.b.get(), Qt::Key_Down, Qt::ControlModifier);
        key(e.b.get(), Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(e.selB.activeTrack(), StableId(0));
        QVERIFY(!e.selB.range().has_value());
        // A song whose timeline cannot be built (two tracks share an id): every new key is a safe no-op.
        Composition broken = fixture();
        broken.tracks[1].id = broken.tracks[0].id;
        Pair b(broken);
        QVERIFY(b.b->timeline() == nullptr);
        for (auto k : {Qt::Key_Return, Qt::Key_Space})
            key(b.b.get(), k);
        for (auto m : {Qt::ControlModifier, Qt::ShiftModifier}) {
            key(b.b.get(), Qt::Key_Right, m);
            key(b.b.get(), Qt::Key_Down, m);
        }
        key(b.b.get(), Qt::Key_L, Qt::ControlModifier);
        QVERIFY(!b.selB.range().has_value());
        QVERIFY(b.b->statusText().startsWith("Timeline unavailable"));
    }

    void statusNamesCellAndStoredWork() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = fixture();
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        auto head = svc->snapshot("main").value();
        Composition cand = head.envelope.score;
        cand.tracks[1].notes[5].pitch += 2;  // Bass, Verse
        auto env = ws::candidateEnvelope(head.envelope, cand, "candidate").value();
        auto saved = ws::saveCandidate(*svc, head, "workbench/a11y", env, "workbench", "a11y test");
        QVERIFY(saved.ok());
        AgentOverlayPanel panel(&doc);
        panel.refresh();
        tl::SharedSelection sel;
        ArrangementTimelineView view(&doc);
        view.resize(760, 220);
        view.setSelectionModel(&sel);
        // Without an overlay: the workspace sentence, never a status.
        key(&view, Qt::Key_Down, Qt::NoModifier, 2);  // Bass
        key(&view, Qt::Key_Right, Qt::NoModifier, 2);  // Verse
        QVERIFY2(view.statusText().contains(arrange::kNoOverlayText), qPrintable(view.statusText()));
        view.setAgentOverlay(&panel.overlay());
        const QString st = view.statusText();
        QVERIFY2(st.contains("Bass (track 2 of 3)") && st.contains("Verse") && st.contains("bars 5-8"), qPrintable(st));
        QVERIFY2(st.contains("workbench/a11y"), qPrintable(st));
        QCOMPARE(view.accessibleDescription(), st);
        QVERIFY(!st.contains('%'));
        key(&view, Qt::Key_Right);  // Chorus: nothing recorded
        QVERIFY(view.statusText().contains(arrange::kNoWorkText));
        // Ctrl+L: the full listing until the next key.
        key(&view, Qt::Key_L, Qt::ControlModifier);
        const QString listing = view.statusText();
        QCOMPARE(listing, QString::fromStdString(arrange::arrangementListing(doc.comp(), *view.timeline(), &panel.overlay())));
        QVERIFY(listing.contains("Lead") && listing.contains("Pad") && listing.contains("Intro") && listing.contains("Chorus"));
        QCOMPARE(view.accessibleDescription(), listing);
        key(&view, Qt::Key_Left);
        QVERIFY(view.statusText() != listing);
        // The panel: a cell speaks its track, section and work; keyboard selection lists the same ids as a click.
        auto* grid = panel.findChild<QTableWidget*>("agentOverlayGrid");
        QVERIFY(grid);
        const QString spoken = grid->item(1, 1)->data(Qt::AccessibleTextRole).toString();
        QVERIFY2(spoken.contains("Bass") && spoken.contains("Verse") && spoken.contains("workbench/a11y"), qPrintable(spoken));
        QVERIFY(grid->item(0, 0)->data(Qt::AccessibleTextRole).toString().contains(arrange::kNoWorkText));
        const QStringList clicked = panel.selectCell(1, 1);
        const QStringList clickedLines = panel.detailLines();
        panel.selectCell(0, 0);
        grid->setFocus();
        grid->setCurrentCell(0, 1);
        QTest::keyClick(grid, Qt::Key_Down);  // keyboard to (1, 1)
        QCOMPARE(grid->currentRow(), 1);
        QCOMPARE(panel.detailLines(), clickedLines);
        QVERIFY(!clicked.isEmpty());
        QCOMPARE(grid->accessibleDescription(), panel.arrangementListing());
    }

    void referenceEqualsParityTable() {
        QFile f(QString(MG_FIXTURE_DIR) + "/../../docs/lab/engineering/rounds/round3/ux/keyboard.md");
        QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString doc = QString::fromUtf8(f.readAll());
        const int start = doc.indexOf("## Arrangement timeline keys (MG-531)");
        QVERIFY(start >= 0);
        const int end = doc.indexOf("\n## ", start + 5);
        const QString section = doc.mid(start, end < 0 ? -1 : end - start);
        QStringList rows;
        for (const QString& line : section.split('\n'))
            if (line.startsWith("| `")) rows << line.trimmed();
        QStringList want;
        for (const auto& e : arrange::timelineKeyEquivalents())
            want << QString("| `%1` | %2 | %3 | %4 |").arg(QString::fromStdString(e.id), QString::fromStdString(e.pointer),
                                                       QString::fromStdString(e.keys), QString::fromStdString(e.endState));
        QCOMPARE(rows, want);
    }

    void tabLeavesTheView() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        QWidget host;
        auto* view = new ArrangementTimelineView(&doc, &host);
        auto* after = new QTableWidget(&host);
        after->setAccessibleName("after");
        view->setGeometry(0, 0, 600, 200);
        after->setGeometry(0, 210, 200, 60);
        host.show();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        host.activateWindow();
        view->setFocus(Qt::TabFocusReason);
        QTRY_VERIFY(view->hasFocus());
        key(view, Qt::Key_Right, Qt::ControlModifier);
        QTest::keyClick(view, Qt::Key_Tab);
        QTRY_VERIFY(after->hasFocus());
    }
};

MG_QTEST_MAIN(test_accessible_arrangement, TestAccessibleArrangement)
#include "test_accessible_arrangement.moc"
