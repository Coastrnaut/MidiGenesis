// MG-1562 piano roll, musician: guard, through real widget input (offscreen).
// Isolation: I shows only the tracks and Shift+I only the bars of the selected notes; the selection stays, ghost notes keep their
// outline, an edit that would put a note out of sight is refused, and Escape gives back exactly the view from before. The
// view does not page while a note edge is held. In greyscale every ghost note has an outline that differs from its fill.
#include "mg_test_main.h"
#include <QAction>
#include <QSignalSpy>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "../core_standalone/pianoroll_multitrack_fixture.h"
#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "roll_resize_bar.h"

using namespace mg;
using namespace mg::roll;
namespace mtf = mg::roll::mtfx;

namespace {

// The shared four-track song (A, B active, C; D hidden) with more notes in bars 2 and 3.
struct Rig {
    mtf::MultiTrack f = mtf::multiTrack();
    gui::StudioDocument doc;
    gui::LayeredRollWidget view;
    std::unique_ptr<gui::LayeredRollEditor> editor;
    StableId bar1 = 0, bar2 = 0, bar3 = 0, ghostBar3 = 0;
    Rig() {
        Composition& c = f.song;
        bar1 = c.tracks[1].notes[0].id;
        c.tracks[1].notes.push_back(mtf::fxNote(c, 2000, 240, 67));
        bar2 = c.tracks[1].notes.back().id;
        c.tracks[1].notes.push_back(mtf::fxNote(c, 3840, 480, 60));
        bar3 = c.tracks[1].notes.back().id;
        c.tracks[0].notes.push_back(mtf::fxNote(c, 3900, 240, 62));
        ghostBar3 = c.tracks[0].notes.back().id;
        doc.setComposition(c, QStringLiteral("fixture"));
        view.resize(320, 120);
        editor = std::make_unique<gui::LayeredRollEditor>(&doc, &view);
        auto layers = editor->layers();
        (void)layers.setVisible(f.d, false);
        (void)layers.setActive(f.b);
        editor->setLayers(layers);
        view.setViewport(mtf::multiTrackView());
    }
    std::string json() const { return toJson(doc.comp()).dump(); }
    std::set<StableId> visible() const {
        std::set<StableId> v;
        for (const auto& l : view.layerOrder().layers)
            if (l.visible) v.insert(l.trackId);
        return v;
    }
    std::set<StableId> shownNotes() const {
        std::set<StableId> v;
        for (const auto& t : view.scene()->tracks())
            for (const auto& n : t.items) v.insert(n.noteId);
        return v;
    }
};

// Notes of the song that sound in [a, b).
void addNotesIn(const Composition& c, Tick a, Tick b, std::set<StableId>& out) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.start < b && n.start + n.duration > a) out.insert(n.id);
}

std::size_t ghostOutlines(const DrawList& dl) {
    std::size_t n = 0;
    for (const auto& b : dl.batches)
        if (b.layer == DrawLayer::GhostEdge && dl.styles[b.style].outline != Outline::None) n += b.rects.size();
    return n;
}

bool sameOrder(const LayerOrder& a, const LayerOrder& b) {
    return a.active == b.active && std::equal(a.layers.begin(), a.layers.end(), b.layers.begin(), b.layers.end(), [](const LayerView& x, const LayerView& y) {
        return x.trackId == y.trackId && x.visible == y.visible && x.editable == y.editable;
    });
}

double grey(Rgba c) { return 0.299 * c.r + 0.587 * c.g + 0.114 * c.b; }

}  // namespace

class TestLayeredRollIsolation : public QObject {
    Q_OBJECT
private slots:
    void isolateAndRestoreExact();
    void isolationEndsWhenItMust();
    void isolateFromTheMenu();
    void noPagingDuringTrim();
    void ghostOutlineInGreyscale();
};

void TestLayeredRollIsolation::isolateAndRestoreExact() {
    Rig r;
    const std::string song = r.json();
    // Nothing selected: there are no bars to isolate.
    QSignalSpy refused(&r.view, &gui::LayeredRollWidget::editRefused);
    QTest::keyClick(&r.view, Qt::Key_I, Qt::ShiftModifier);
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.at(0).at(0).toString(), QStringLiteral("pianoroll.isolate_no_selection"));
    QVERIFY(!r.view.isolated());

    r.view.adoptSelection({r.bar1, r.bar3});
    const std::vector<StableId> selection = r.view.gesture().selectedIds();
    QCOMPARE(selection.size(), std::size_t(2));
    const LayerOrder order = r.view.layerOrder();
    const TrackLayerModel stored = r.editor->layers();
    const std::string picture = r.view.currentDrawList().digest();
    const std::set<StableId> allNotes = r.shownNotes();
    const std::uint64_t fingerprint = r.view.sceneFingerprint();
    QCOMPARE(r.visible(), (std::set<StableId>{r.f.a, r.f.b, r.f.c}));
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);

    // Tracks.
    QTest::keyClick(&r.view, Qt::Key_I);
    QCOMPARE(r.visible(), std::set<StableId>{r.f.b});
    QCOMPARE(r.view.gesture().selectedIds(), selection);
    QCOMPARE(r.view.isolationText(), QStringLiteral("Isolated: track 2 B. Press Escape to show everything."));
    QVERIFY(r.view.accessibleDescription().contains(r.view.isolationText()));
    QVERIFY(r.view.currentDrawList().digest().find(r.view.isolationText().toStdString()) != std::string::npos);
    QVERIFY(r.editor->layers() == stored);  // what is saved with the view does not change
    QTest::keyClick(&r.view, Qt::Key_I);
    QVERIFY(sameOrder(r.view.layerOrder(), order));
    QCOMPARE(r.view.currentDrawList().digest(), picture);

    // Two separate bars: ghost notes of those bars stay, with outline; everything else is hidden.
    QTest::keyClick(&r.view, Qt::Key_I, Qt::ShiftModifier);
    std::set<StableId> expected;
    addNotesIn(r.doc.comp(), 0, 1920, expected);
    addNotesIn(r.doc.comp(), 3840, 5760, expected);
    QCOMPARE(r.shownNotes(), expected);
    QVERIFY(!expected.count(r.bar2) && expected.count(r.ghostBar3));
    QCOMPARE(r.visible(), (std::set<StableId>{r.f.a, r.f.b, r.f.c}));
    QVERIFY(ghostOutlines(r.view.currentDrawList()) > 0);
    QCOMPARE(r.view.gesture().selectedIds(), selection);
    QCOMPARE(r.view.isolationText(), QStringLiteral("Isolated: bars 1, 3. Press Escape to show everything."));
    QCOMPARE(r.view.sceneFingerprint(), fingerprint);  // a proposal made for this song still fits

    // Both together.
    QTest::keyClick(&r.view, Qt::Key_I);
    QCOMPARE(r.view.isolationText(), QStringLiteral("Isolated: track 2 B; bars 1, 3. Press Escape to show everything."));
    QCOMPARE(r.visible(), std::set<StableId>{r.f.b});
    QCOMPARE(changed.count(), 0);
    QCOMPARE(r.json(), song);

    // One bar later both notes would be out of sight.
    NoteEdit move;
    move.kind = EditKind::Move;
    move.targets = r.view.gesture().selection();
    move.deltaTick = 1920;
    move.scopeToken = r.view.gesture().scope().token();
    refused.clear();
    r.view.submitEdit(move);
    QCOMPARE(refused.count(), 1);
    QCOMPARE(refused.at(0).at(0).toString(), QStringLiteral("pianoroll.outside_isolation"));
    QVERIFY(refused.at(0).at(1).toString().contains(QStringLiteral("Escape")));
    QCOMPARE(r.json(), song);
    // An edit inside is one step as always, and the isolation stays.
    QTest::keyClick(&r.view, Qt::Key_Up);
    QCOMPARE(changed.count(), 1);
    QVERIFY(r.json() != song);
    QVERIFY(r.view.isolated());
    r.doc.undo();
    QCOMPARE(r.json(), song);

    // Escape: all as before, the selection kept; the next one clears the selection.
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(!r.view.isolated());
    QVERIFY(sameOrder(r.view.layerOrder(), order));
    QVERIFY(r.editor->layers() == stored);
    QCOMPARE(r.shownNotes(), allNotes);
    QCOMPARE(r.view.gesture().selectedIds(), selection);
    QCOMPARE(r.view.currentDrawList().digest(), picture);
    QCOMPARE(r.json(), song);
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(r.view.gesture().selectedIds().empty());
}

void TestLayeredRollIsolation::isolationEndsWhenItMust() {
    Rig r;
    // Another track becomes active.
    QTest::keyClick(&r.view, Qt::Key_I);
    QCOMPARE(r.editor->isolatedTracks(), std::vector<StableId>{r.f.b});
    QVERIFY(r.editor->setActiveTrack(r.f.a).ok());
    QVERIFY(!r.view.isolated());
    QCOMPARE(r.visible(), (std::set<StableId>{r.f.a, r.f.b, r.f.c}));
    // A visibility change made meanwhile is seen afterwards.
    QTest::keyClick(&r.view, Qt::Key_I);
    auto layers = r.editor->layers();
    QVERIFY(layers.setVisible(r.f.c, false).ok());
    r.editor->setLayers(layers);
    QCOMPARE(r.visible(), std::set<StableId>{r.f.a});
    // Escape during a drag ends the drag only.
    const Note& a = r.doc.comp().tracks[0].notes[0];
    const QPoint on(int(r.view.viewport().xOfTick(a.start)) + 20, int(r.view.viewport().yOfPitch(a.pitch)) + 3);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, on);
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QVERIFY(!r.view.gesture().pressed());
    QVERIFY(r.view.isolated());
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, on);
    QTest::keyClick(&r.view, Qt::Key_Escape);
    QCOMPARE(r.visible(), (std::set<StableId>{r.f.a, r.f.b}));
    // The only isolated track is deleted.
    QTest::keyClick(&r.view, Qt::Key_I);
    QVERIFY(r.view.isolated());
    QVERIFY(r.doc.apply(QStringLiteral("delete A"), [](Composition& c) {
        c.tracks.erase(c.tracks.begin());
        return okStatus();
    }));
    QVERIFY(!r.view.isolated());
    // The edit mode changes.
    QTest::keyClick(&r.view, Qt::Key_I);
    QVERIFY(r.view.isolated());
    r.editor->setMultiTrack({r.f.b});
    QVERIFY(!r.view.isolated());
    // Another song takes the place of this one, here with the same track and note ids; a result for the same song does not.
    r.view.adoptSelection({r.bar1});
    QTest::keyClick(&r.view, Qt::Key_I, Qt::ShiftModifier);
    QVERIFY(r.view.isolated());
    r.doc.setComposition(r.doc.comp(), QStringLiteral("a result for this song"));
    QVERIFY(r.view.isolated());
    r.doc.loadSong(r.doc.comp(), QStringLiteral("Import MIDI"));
    QVERIFY(!r.view.isolated());
    QVERIFY(r.editor->isolatedBars().empty());
}

void TestLayeredRollIsolation::isolateFromTheMenu() {
    Rig r;
    gui::RollResizeBar bar(&r.view);
    auto* button = bar.findChild<QToolButton*>(QStringLiteral("rollIsolate"));
    auto* tracks = bar.findChild<QAction*>(QStringLiteral("rollIsolateTracks"));
    auto* bars = bar.findChild<QAction*>(QStringLiteral("rollIsolateBars"));
    auto* end = bar.findChild<QAction*>(QStringLiteral("rollIsolateEnd"));
    QVERIFY(button && tracks && bars && end);
    QCOMPARE(button->focusPolicy(), Qt::TabFocus);
    QVERIFY(!end->isEnabled());
    const QString idle = button->text();
    r.view.adoptSelection({r.bar1});
    tracks->trigger();
    bars->trigger();
    QCOMPARE(r.editor->isolatedTracks(), std::vector<StableId>{r.f.b});
    QCOMPARE(r.editor->isolatedBars(), (std::vector<gui::LayeredRollEditor::BarRange>{{0, 1}}));
    QVERIFY(button->text() != idle);
    QCOMPARE(button->accessibleName(), button->text());
    QCOMPARE(button->accessibleDescription(), r.view.isolationText());
    QVERIFY(end->isEnabled());
    end->trigger();
    QVERIFY(!r.view.isolated());
    QCOMPARE(button->text(), idle);
    QVERIFY(!end->isEnabled());
}

void TestLayeredRollIsolation::noPagingDuringTrim() {
    Rig r;
    QSignalSpy changed(&r.doc, &gui::StudioDocument::changed);
    auto playAt = [&](Tick t) {
        PlayheadView p;
        p.visible = p.playing = true;
        p.tick = t;
        r.view.setPlayhead(p);
    };
    playAt(1000);
    const Viewport before = r.view.viewport();
    // The end edge of B's note 1200..1800 on pitch 62.
    const QPoint edge(int(before.xOfTick(1800)) - 2, int(before.yOfPitch(62)) + 3);
    QTest::mousePress(&r.view, Qt::LeftButton, {}, edge);
    QTest::mouseMove(&r.view, edge + QPoint(15, 0));
    QVERIFY(r.view.gesture().dragging());
    for (Tick t : {Tick(2400), Tick(2800), Tick(6000)}) {  // at the paging edge, past it, far outside
        playAt(t);
        QVERIFY(r.view.viewport() == before);
    }
    QTest::mouseRelease(&r.view, Qt::LeftButton, {}, edge + QPoint(15, 0));
    QCOMPARE(changed.count(), 1);
    QCOMPARE(r.doc.comp().tracks[1].notes[2].duration, Tick(720));  // 15 px = 120 ticks longer
    playAt(6010);
    QVERIFY(r.view.viewport().scrollX > before.scrollX);  // follows again
}

void TestLayeredRollIsolation::ghostOutlineInGreyscale() {
    Rig r;
    for (Theme theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
        r.view.setTrackPalette(TrackPalette::builtin(), theme);
        const DrawList dl = r.view.currentDrawList();
        const Rgba ground = r.view.theme().background;
        std::map<StableId, Rgba> fill, outline;
        std::size_t active = 0;
        for (const auto& b : dl.batches) {
            const DrawStyle& s = dl.styles[b.style];
            for (const auto& rect : b.rects) {
                if (b.layer == DrawLayer::Ghost) fill[rect.noteId] = blendOver(s.fill, ground);
                if (b.layer == DrawLayer::GhostEdge && s.outline != Outline::None) outline[rect.noteId] = s.stroke;
                if (b.layer == DrawLayer::Active) {
                    ++active;
                    QVERIFY(s.outline == Outline::None);  // the cue: only ghost notes are outlined
                }
            }
        }
        QVERIFY(fill.size() >= 6 && active >= 3);
        QCOMPARE(outline.size(), fill.size());
        for (const auto& [id, f] : fill) {
            QVERIFY(outline.count(id));
            const double step = std::abs(grey(outline[id]) - grey(f));
            QVERIFY2(step >= 8.0, qPrintable(QStringLiteral("theme %1 note %2: %3 steps").arg(int(theme)).arg(id).arg(step)));
        }
    }
}

MG_QTEST_MAIN(test_layered_roll_isolation, TestLayeredRollIsolation)
#include "test_layered_roll_isolation.moc"
