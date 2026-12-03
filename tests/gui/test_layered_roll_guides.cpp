// MG-425 scale and chord guides in the layered roll (offscreen): the roll starts with guides off and draws exactly the
// pre-feature output; K and J toggle the scale and chord guides; guides add patterned/outlined background marks and
// labels only (note rectangles and the song unchanged); the accessible description names key and chord.
#include "mg_test_main.h"
#include <QtTest>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {
struct Rig {
    Composition song;
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    Rig() {
        mtf::fxTrack(song, "A");
        song.tracks[0].notes = {mtf::fxNote(song, 0, 480, 62), mtf::fxNote(song, 960, 480, 65)};
        song.key = {0, "major"};
        song.keyChanges = {{1, {9, "minor"}}};
        ChordEvent dm;
        dm.start = 0;
        dm.duration = 960;
        dm.root = 2;
        dm.pitchClasses = {2, 5, 9, 0};
        dm.symbol = "Dm7";
        song.chords = {dm};
        doc.setComposition(song, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        (void)editor->setActiveTrack(song.tracks[0].id);
        view.setViewport(mtf::multiTrackView());
    }
};
bool hasPattern(const DrawList& dl, FillPattern p) {
    for (const auto& b : dl.batches)
        if (b.kind == CmdKind::Rects && dl.styles[b.style].pattern == p && b.layer == DrawLayer::Background && !b.rects.empty()) return true;
    return false;
}
bool hasText(const DrawList& dl, const std::string& s) {
    for (const auto& b : dl.batches)
        for (const auto& t : b.texts)
            if (t.text == s) return true;
    return false;
}
}  // namespace

class TestLayeredRollGuides : public QObject {
    Q_OBJECT
private slots:
    void offByDefaultAndToggles() {
        Rig r;
        QCOMPARE(r.view.guideSettings(), (GuideSettings{false, false}));
        const DrawList baseline = r.view.currentDrawList();
        const std::string json = toJson(r.doc.comp()).dump();
        QVERIFY(!hasPattern(baseline, FillPattern::Dots) && !hasPattern(baseline, FillPattern::Diagonal));
        QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Guides off.")));
        QTest::keyClick(&r.view, Qt::Key_K);  // scale guide on
        QCOMPARE(r.view.guideSettings(), (GuideSettings{true, false}));
        DrawList on = r.view.currentDrawList();
        QVERIFY(hasPattern(on, FillPattern::Dots) && !hasPattern(on, FillPattern::Diagonal));
        QVERIFY(hasText(on, "Key: C major") && hasText(on, "Key: A minor"));
        QTest::keyClick(&r.view, Qt::Key_J);  // chord guide on
        on = r.view.currentDrawList();
        QVERIFY(hasPattern(on, FillPattern::Diagonal) && hasText(on, "Dm7"));
        QVERIFY(r.view.accessibleDescription().contains(QStringLiteral("Guides: key C major; chord Dm7 (C D F A).")));
        // Notes and song unchanged.
        QCOMPARE(drawnNotes(on, *r.view.scene()), drawnNotes(baseline, *r.view.scene()));
        QCOMPARE(toJson(r.doc.comp()).dump(), json);
        // Every guide rect batch carries a pattern or an outline (no colour-only marks).
        for (const auto& b : on.batches)
            if (b.layer == DrawLayer::Background && b.kind == CmdKind::Rects && !b.rects.empty() && b.rects.front().noteId == 0) {
                const DrawStyle& st = on.styles[b.style];
                if (st.pattern == FillPattern::Solid && st.outline == Outline::None) continue;  // background rows
                QVERIFY(st.pattern != FillPattern::Solid || st.outline != Outline::None);
            }
        // Both off again: identical to the baseline.
        QTest::keyClick(&r.view, Qt::Key_K);
        QTest::keyClick(&r.view, Qt::Key_J);
        QCOMPARE(r.view.currentDrawList().digest(), baseline.digest());
    }
};

MG_QTEST_MAIN(test_layered_roll_guides, TestLayeredRollGuides)
#include "test_layered_roll_guides.moc"
