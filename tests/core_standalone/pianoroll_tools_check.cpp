// Piano roll tools (MG-1503, MG-1556, MG-1560, MG-1566, MG-1575): folded drum rows, the time range, swing inside a range,
// velocity ramps by time and by note order, the length a new note takes over, going back through zoom steps and selections,
// the anchor of small zoom steps, and the reasons of a quantise preview. No window. One mode per run; no argument: all.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/navigation.h"
#include "midigenesis/pianoroll/render_cache.h"
#include "midigenesis/pianoroll/select.h"
#include "midigenesis/pianoroll/velocity.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;
using Kind = GestureResult::Kind;

namespace {

constexpr Tick kGrid = 120;  // 1/16 at 480 ticks per quarter

GridDivision noteValue(int denominator) {
    GridDivision d;
    d.denominator = denominator;
    return d;
}

Viewport view() {
    Viewport vp;
    vp.width = 1000;
    vp.height = 160;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};  // 4 ticks per pixel
    vp.scrollY = (127 - 76) * 8;
    return vp;
}

// One track whose notes are {start, length, pitch, velocity}.
struct Plain {
    Composition song;
    StableId track = 0;
    std::vector<StableId> ids;
    struct N { Tick start, length; int pitch, velocity; };
    explicit Plain(const std::vector<N>& notes) {
        Track& t = fxTrack(song, "A");
        track = t.id;
        for (const N& n : notes) {
            t.notes.push_back(fxNote(song, n.start, n.length, n.pitch));
            t.notes.back().velocity = n.velocity;
            ids.push_back(t.notes.back().id);
        }
    }
    Scene scene() const { return Scene::build(song).value(); }
    std::vector<NoteTarget> all() const {
        std::vector<NoteTarget> v;
        for (StableId id : ids) v.push_back({id, track});
        return v;
    }
};

int fold() {
    Composition c;
    Track& d = fxTrack(c, "Drums");
    d.channel = kPercussionChannel;
    const StableId drums = d.id;
    d.notes = {fxNote(c, 0, 120, 36), fxNote(c, 480, 120, 38), fxNote(c, 0, 120, 42), fxNote(c, 960, 120, 49)};
    Track& k = fxTrack(c, "Keys");
    k.notes = {fxNote(c, 0, 480, 60)};
    const std::string before = toJson(c).dump();
    const Scene sc = Scene::build(c).value();
    LayerOrder order = LayerOrder::fromScene(sc);
    CHECK((usedDrumRows(sc, order, {}) == std::vector<int>{49, 42, 38, 36}));  // not the key of the other track
    CHECK((usedDrumRows(sc, order, {46, 36, 200}) == std::vector<int>{49, 46, 42, 38, 36}));
    for (LayerView& l : order.layers)
        if (l.trackId == drums) l.visible = false;
    CHECK(usedDrumRows(sc, order, {}).empty());  // nothing to show: all rows

    Viewport all = view();
    all.rowHeight = 16;
    Viewport vp = all;
    vp.rows = {49, 46, 42, 38, 36};
    vp.scrollY = 0;
    for (std::size_t i = 0; i < vp.rows.size(); ++i) {
        CHECK(vp.yOfPitch(vp.rows[i]) == std::int64_t(i) * 16);
        CHECK(vp.pitchAtY(std::int64_t(i) * 16) == vp.rows[i] && vp.pitchAtY(std::int64_t(i) * 16 + 15) == vp.rows[i]);
    }
    CHECK(vp.pitchAtY(-1) == 128 && vp.pitchAtY(5 * 16) == -1);             // above and below the rows: no key
    CHECK(vp.dragPitchAtY(-1) == 49 && vp.dragPitchAtY(5 * 16) == 36);
    CHECK(vp.yOfPitch(60) + vp.rowHeight < 0);                              // a hidden key is out of sight
    CHECK(vp.shownPitch(40, true) == 42 && vp.shownPitch(40, false) == 38);
    CHECK(vp.shownPitch(50, true) == 49 && vp.shownPitch(20, false) == 36 && vp.shownPitch(42, true) == 42);
    vp.clampScroll();
    CHECK(vp.scrollY == 0);  // five rows of 16 fit into 160

    const DrumLaneLayout lanes = drumLaneLayout(vp);
    CHECK(lanes.rows.size() == 5);
    CHECK(lanes.rows[0].pitch == 49 && lanes.rows[4].pitch == 36);
    CHECK(lanes.rows[4].label == "36 Bass Drum 1");
    CHECK(lanes.rows[3].label == "38 Acoustic Snare");
    for (const auto& r : drumLaneLayout(all).rows)
        if (r.labelled) CHECK(r.label == laneLabel(r.pitch));  // unfolded labels as before

    Viewport odd = vp;  // a key without a drum name shows its number alone
    odd.rows = {42, 20};
    const DrumLaneLayout two = drumLaneLayout(odd);
    CHECK(two.rows.size() == 2 && two.rows[0].label == "42 " + laneLabel(42) && two.rows[1].label == "Note 20");

    // Drawn rows follow; the cached grid is not taken over from the other view.
    CHECK(!(gridCacheKey(vp, RenderTheme{}, &c.timeMap) == gridCacheKey(all, RenderTheme{}, &c.timeMap)));
    Viewport unfolded = vp;
    unfolded.rows.clear();
    unfolded.scrollY = all.scrollY;
    CHECK(unfolded == all);

    // Both tracks can be edited; the note of the other one has no row. No way of selecting reaches it.
    EditScope both;
    both.mode = EditMode::MultiTrack;
    both.tracks = {drums, c.tracks[1].id};
    const StableId hidden = c.tracks[1].notes[0].id;
    std::vector<StableId> seen, every;
    for (const Note& n : c.tracks[0].notes) seen.push_back(n.id);
    every = seen;
    every.push_back(hidden);
    const LayerOrder shown = LayerOrder::fromScene(sc);
    const auto hasHidden = [&](const std::vector<NoteTarget>& v) {
        return std::any_of(v.begin(), v.end(), [&](const NoteTarget& t) { return t.noteId == hidden; });
    };
    RollGesture g;
    g.setScope(both);
    (void)g.selectAll(sc);
    CHECK(g.selectedIds() == every);  // all rows: as before
    CHECK(g.setShownRows(&sc, vp.rows) && g.selectedIds() == seen);  // folding lets go of it
    CHECK(!g.setShownRows(&sc, vp.rows));
    (void)g.clearSelection();
    (void)g.selectAll(sc);
    CHECK(g.selectedIds() == seen);
    IdSelection report;
    (void)g.selectIds(sc, every, SelectMode::Replace, &report);
    CHECK(g.selectedIds() == seen && report.rejected.size() == 1 && report.rejected[0].reason == "hidden_row");
    (void)g.extendTimeRange(sc, 1);
    CHECK(!g.timeRange().empty() && g.selectedIds() == seen);
    CHECK(!hasHidden(notesInRect(sc, both, vp, {-100000, -100000, 200000, 200000})));
    (void)g.clearSelection();
    for (int i = 0; i < 6; ++i) (void)g.stepCursor(sc, CursorStep::Next, true);
    CHECK(g.selectedIds() == seen);
    (void)g.clearSelection();
    (void)g.extendCursorTo(sc, true);
    CHECK(!hasHidden(g.selection()) && !g.selection().empty());
    SelectionHistory h;
    h.record({{hidden, both.tracks[1]}});
    h.record({});
    CHECK(!h.back(sc, both, vp.rows));
    // Its velocity bar is not shown either, so a ramp or a drag in the lane cannot take it along.
    const auto barOfHidden = [&](const Viewport& v) {
        const std::vector<VelocityBar> bars = velocityBars(sc, shown, v, both, {});
        return std::any_of(bars.begin(), bars.end(), [&](const VelocityBar& b) { return b.noteId == hidden; });
    };
    CHECK(barOfHidden(all) && !barOfHidden(vp));
    // Another song with the same rows: what has no row any more is dropped, also when the rows did not change.
    Composition gone = c;
    gone.tracks[0].notes[0].pitch = 60;
    const Scene scGone = Scene::build(gone).value();
    (void)g.selectAll(sc);
    CHECK(g.setShownRows(&scGone, vp.rows) && g.selectedIds() == std::vector<StableId>(seen.begin() + 1, seen.end()));
    // With all rows again everything can be selected.
    (void)g.setShownRows(nullptr, {});
    (void)g.selectAll(sc);
    CHECK(g.selectedIds() == every);
    CHECK(toJson(c).dump() == before);
    return 0;
}

int timeRange() {
    Plain p({{0, 240, 60, 90}, {480, 240, 62, 90}, {3840, 240, 64, 90}});  // bar 2 is empty
    const Scene sc = p.scene();
    RollGesture g;
    g.setScope(focusScope(p.song, LayerOrder::fromScene(sc)));
    g.setSnap({true, noteValue(16)}, &p.song.timeMap);
    GestureResult r = g.extendTimeRange(sc, 1);
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.no_time_range" && g.timeRange().empty());
    g.selectIds(sc, {p.ids[0], p.ids[1]}, SelectMode::Replace);
    g.extendTimeRange(sc, 1);
    CHECK((g.timeRange() == TickRange{0, 720 + kGrid}));
    // Through the empty bars, one grid step each, until the note of bar 3 belongs to it.
    for (Tick want = 720 + 2 * kGrid; want <= 3840 + kGrid; want += kGrid) {
        r = g.extendTimeRange(sc, 1);
        CHECK(r.kind != Kind::Refused && r.kind != Kind::Edit);
        CHECK(g.timeRange().begin == 0 && g.timeRange().end == want);
        CHECK(g.selection().size() == (want > 3840 ? 3u : 2u));
    }
    g.extendTimeRange(sc, -1);
    CHECK(g.timeRange().end == 3840 && g.selection().size() == 2);
    g.extendTimeRange(sc, -1000);  // never shorter than one step
    CHECK((g.timeRange() == TickRange{0, kGrid}) && g.selection().size() == 1);
    g.extendTimeRange(sc, 1);
    g.setSnap({false, noteValue(16)}, &p.song.timeMap);  // without snapping one beat
    g.extendTimeRange(sc, 1);
    CHECK(g.timeRange().end == 2 * kGrid + 480);
    g.clearSelection();
    CHECK(g.timeRange().empty() && g.selection().empty());
    return 0;
}

int swing() {
    // Eighths of two bars; the second half is played a little early or late.
    std::vector<Plain::N> notes;
    for (int i = 0; i < 16; ++i) notes.push_back({Tick(i) * 240 + (i == 13 ? 10 : 0), 100, 42, 90});
    Plain p(notes);
    QuantizeOptions o;
    o.division = noteValue(8);
    o.swingPercent = 60;
    o.window = {1920, 3840};
    auto r = quantizePreview(p.song, p.all(), o);
    CHECK(r.ok());
    const QuantizePreview& q = r.value();
    CHECK(q.outside == 8 && q.unchanged == 4 && q.changes.size() == 4);
    for (const QuantizeChange& c : q.changes) {
        CHECK(c.oldStart >= 1920);
        CHECK((c.newStart - 1920) % 480 == 288);  // 60 % of a quarter
    }
    CHECK(q.summary() == "4 notes move, 4 already on the grid, 8 outside the time range");
    CHECK(quantizeEdit(q, "").targets.size() == q.changes.size());
    // Applied twice it changes nothing more.
    for (const QuantizeChange& c : q.changes)
        for (Note& n : p.song.tracks[0].notes)
            if (n.id == c.noteId) n.start = c.newStart;
    auto again = quantizePreview(p.song, p.all(), o);
    CHECK(again.ok() && again.value().changes.empty() && again.value().unchanged == 8);
    // 50 % is the straight grid.
    o.swingPercent = 50;
    auto straight = quantizePreview(p.song, p.all(), o);
    o.swingPercent = 0;
    auto none = quantizePreview(p.song, p.all(), o);
    CHECK(straight.ok() && none.ok() && straight.value().changes.size() == none.value().changes.size());
    for (std::size_t i = 0; i < none.value().changes.size(); ++i)
        CHECK(straight.value().changes[i].newStart == none.value().changes[i].newStart);
    for (int bad : {-1, 1, 49, 76, 100}) {
        o.swingPercent = bad;
        auto f = quantizePreview(p.song, p.all(), o);
        CHECK(!f.ok() && f.error().code == "pianoroll.quantize_bad_swing");
    }
    return 0;
}

int ramp() {
    // Three chords of three notes, given in mixed order.
    Plain p({{960, 240, 67, 100}, {0, 240, 64, 70}, {0, 240, 60, 40}, {480, 240, 72, 60}, {0, 240, 67, 70},
             {480, 240, 65, 60}, {960, 240, 60, 80}, {480, 240, 69, 60}, {960, 240, 64, 80}});
    const Scene sc = p.scene();
    std::map<StableId, NoteItem> item;
    for (StableId id : p.ids) item[id] = *sc.findNote(id);
    const auto byTime = rampSelection(sc, p.all());
    std::map<Tick, int> atStart;
    for (const NoteVelocity& v : byTime) {
        const auto [it, added] = atStart.emplace(item[v.noteId].start, v.velocity);
        CHECK(added || it->second == v.velocity);  // notes that start together are equally loud
    }
    CHECK(atStart.size() == 3);
    const auto byNote = rampByNoteOrder(sc, p.all());
    CHECK(byNote.size() == 9);
    CHECK(byNote.front().velocity == 40 && byNote.back().velocity == 100);  // lowest of the first, highest of the last chord
    for (std::size_t i = 1; i < byNote.size(); ++i) {
        const NoteItem &a = item[byNote[i - 1].noteId], &b = item[byNote[i].noteId];
        CHECK(a.start < b.start || (a.start == b.start && a.pitch < b.pitch));
        const int step = byNote[i].velocity - byNote[i - 1].velocity;
        CHECK(step == 7 || step == 8);  // 60 over 8 steps
    }
    CHECK(rampByNoteOrder(sc, {}).empty());
    CHECK(rampByNoteOrder(sc, {p.all()[0]}).front().velocity == 100);

    const NoteEdit e = velocityEdit(sc, p.all(), byNote, "x");
    const auto lines = velocityChangeLines(sc, e);
    CHECK(lines.size() == e.targets.size() && lines.size() == 7);  // the two ends keep their value
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const NoteItem& n = item[e.velocities[i].noteId];
        CHECK(lines[i] == pitchName(n.pitch) + ": " + std::to_string(n.velocity) + " to " + std::to_string(e.velocities[i].velocity));
    }
    return 0;
}

int length() {
    Plain p({{0, 240, 60, 90}, {480, 480, 62, 90}});
    const Scene sc = p.scene();
    const EditScope scope = focusScope(p.song, LayerOrder::fromScene(sc));
    const Viewport vp = view();
    const auto drawAt = [&](RollGesture& g, std::int64_t toX) {
        g.setTool(RollTool::Draw);
        const std::int64_t y = vp.yOfPitch(70) + 2;
        g.press(sc, LayerOrder::fromScene(sc), vp, 400, y);
        GestureResult r = g.release(sc, vp, toX, y);
        g.setTool(RollTool::Select);
        return r.kind == Kind::Edit && r.edit.creations.size() == 1 ? r.edit.creations[0].duration : Tick(-1);
    };
    RollGesture g;
    g.setScope(scope);
    g.setActiveTrack(p.track);
    g.setSnap({true, noteValue(16)}, &p.song.timeMap);
    CHECK(g.lastLength() == 0 && drawAt(g, 400) == kGrid);  // nothing edited yet: one grid step
    g.selectIds(sc, {p.ids[0]}, SelectMode::Replace);
    CHECK(g.resizeEdge(sc, RollGesture::Edge::End, 2).kind == Kind::Edit);
    CHECK(g.lastLength() == 240 + 2 * kGrid);
    CHECK(drawAt(g, 400) == 480);
    CHECK(drawAt(g, 400 + 180) == 720);  // dragged 720 ticks far: the pointer decides
    CHECK(g.resizeEdge(sc, RollGesture::Edge::Start, 1).kind == Kind::Edit);
    CHECK(g.lastLength() == 240 - kGrid && drawAt(g, 400) == kGrid);
    g.selectIds(sc, {p.ids[1]}, SelectMode::Replace);
    CHECK(g.nudge(sc, kGrid, 0).kind == Kind::Edit);  // a moved note counts too
    CHECK(g.lastLength() == 480);
    const GestureResult c = g.createAtCursor(sc, vp);
    CHECK(c.kind == Kind::Edit && c.edit.creations.size() == 1 && c.edit.creations[0].duration == 480);
    return 0;
}

int zoomHistory() {
    Viewport vp = view();
    vp.scrollX = 100;
    const Viewport start = vp;
    ZoomHistory h;
    h.record(vp, vp);
    CHECK(h.size() == 0 && !h.back(vp));  // nothing changed, nothing to go back to
    std::vector<Viewport> seen;
    for (int i = 0; i < 3; ++i) {
        seen.push_back(vp);
        const Viewport next = zoomHorizontal(vp, 1, 300 + 50 * i);
        h.record(vp, next);
        vp = next;
    }
    vp = panBy(vp, 400, 16);  // a scroll is no step
    for (int i = 2; i >= 0; --i) {
        const auto b = h.back(vp);
        CHECK(b && *b == seen[std::size_t(i)]);
        vp = *b;
    }
    CHECK(vp == start && !h.back(vp));
    // Another window size meanwhile stays.
    h.record(start, zoomHorizontal(start, 2, 0));
    Viewport wide = zoomHorizontal(start, 2, 0);
    wide.width = 1500;
    wide.height = 240;
    const auto b = h.back(wide);
    CHECK(b && b->width == 1500 && b->height == 240 && b->zoom == start.zoom);
    // A step from a view that showed only some rows: the time goes back, the rows stay where they are.
    Viewport folded = start;
    folded.rows = {46, 42, 38, 36};
    folded.rowHeight = 32;
    folded.scrollY = 0;
    Viewport now = zoomHorizontal(start, 1, 0);
    now.scrollY = 60 * now.rowHeight;
    h.clear();
    h.record(folded, now);
    const auto f = h.back(now);
    CHECK(f && f->zoom == start.zoom && f->rows.empty() && f->rowHeight == now.rowHeight && f->scrollY == now.scrollY);
    h.clear();
    for (std::size_t i = 0; i < ZoomHistory::kCapacity + 20; ++i) h.record(start, wide);
    CHECK(h.size() == ZoomHistory::kCapacity);
    h.clear();
    CHECK(h.size() == 0);
    return 0;
}

int trackpad() {
    // Many small movements, one pointer position: the tick that was there first stays within one pixel at every level.
    for (std::int64_t anchor : {0, 137, 333, 999}) {
        Viewport vp = view();
        vp.scrollX = 5000;
        WheelNavigator n;
        const Tick keep = vp.firstTickAtX(anchor);
        int levels = 0;
        for (int dir : {1, -1, 1}) {
            for (int i = 0; i < 60; ++i) {
                const Zoom was = vp.zoom;
                vp = n.apply(vp, 0, 15 * dir, true, false, false, anchor, 40);
                if (vp.zoom == was) continue;
                ++levels;
                if (vp.scrollX > 0) CHECK(std::llabs(vp.xOfTick(keep) - anchor) <= 1);
            }
        }
        CHECK(levels >= 6);
    }
    // After a scroll the place under the pointer is another one.
    Viewport vp = view();
    vp.scrollX = 5000;
    WheelNavigator n;
    vp = n.apply(vp, 0, 120, true, false, false, 500, 40);
    vp = panBy(vp, 300, 0);
    const Tick keep = vp.firstTickAtX(500);
    vp = n.apply(vp, 0, 120, true, false, false, 500, 40);
    CHECK(std::llabs(vp.xOfTick(keep) - 500) <= 1);
    return 0;
}

int reasons() {
    Plain p({{10, 240, 60, 90}, {480, 240, 62, 90}, {1920 + 470, 240, 61, 90}, {1920 + 961, 240, 64, 90}});
    QuantizeOptions o;
    o.division = noteValue(4);
    auto r = quantizePreview(p.song, p.all(), o);
    CHECK(r.ok());
    const auto lines = quantizeReasons(r.value(), p.song, o);
    CHECK(lines.size() == r.value().changes.size() && lines.size() == 3);
    CHECK(lines[0] == "C4 in bar 1: 10 ticks earlier, to the nearest grid line");
    CHECK(lines[1] == "C#4 in bar 2: 10 ticks later, to the nearest grid line");
    CHECK(lines[2] == "E4 in bar 2: 1 tick earlier, to the nearest grid line");
    CHECK(r.value().unchanged == 1);  // D4 is counted, not listed
    o.swingPercent = 66;
    o.strengthPercent = 50;
    r = quantizePreview(p.song, p.all(), o);
    CHECK(r.ok() && !r.value().changes.empty());
    for (const std::string& l : quantizeReasons(r.value(), p.song, o))
        CHECK(l.find("50 % of the way to the nearest line of the grid with 66 % swing") != std::string::npos);
    return 0;
}

int selectionHistory() {
    Plain p({{0, 240, 60, 90}, {480, 240, 62, 90}, {960, 240, 64, 90}});
    const auto t = p.all();
    const Scene sc = p.scene();
    const EditScope scope = focusScope(p.song, LayerOrder::fromScene(sc));
    const std::string before = toJson(p.song).dump();
    SelectionHistory h;
    CHECK(!h.back(sc, scope));
    h.record({t[0]});
    h.record({t[0]});  // unchanged: no step
    h.record({t[0], t[1]});
    h.record({});
    h.record({t[2]});
    auto b = h.back(sc, scope);
    CHECK((b && *b == std::vector<NoteTarget>{t[0], t[1]}));  // the empty one is skipped
    h.record(*b);  // what the view reports after taking it over is no new step
    b = h.back(sc, scope);
    CHECK((b && *b == std::vector<NoteTarget>{t[0]}));
    CHECK(!h.back(sc, scope));
    CHECK(toJson(p.song).dump() == before);
    // Notes that are gone or locked are left out; a step without any left is skipped.
    h.clear();
    h.record({t[0], t[1]});
    h.record({t[1]});
    h.record({t[2]});
    Composition less = p.song;
    less.tracks[0].notes.erase(less.tracks[0].notes.begin() + 1);
    const Scene sl = Scene::build(less).value();
    b = h.back(sl, focusScope(less, LayerOrder::fromScene(sl)));
    CHECK((b && *b == std::vector<NoteTarget>{t[0]}));
    h.clear();
    h.record({t[0]});
    h.record({t[2]});
    Composition locked = p.song;
    locked.tracks[0].notes[0].locked = true;
    const Scene sk = Scene::build(locked).value();
    CHECK(!h.back(sk, focusScope(locked, LayerOrder::fromScene(sk))));
    // So are notes of a track that cannot be edited now.
    h.clear();
    h.record({t[0]});
    h.record({t[2]});
    CHECK(!h.back(sc, EditScope{}));
    return 0;
}

const std::vector<std::pair<std::string, std::function<int()>>> kModes = {
    {"fold", fold},         {"time_range", timeRange},     {"swing", swing},       {"ramp", ramp},       {"length", length},
    {"zoom_history", zoomHistory}, {"trackpad", trackpad}, {"reasons", reasons},   {"selection_history", selectionHistory}};

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_tools_check, int argc, char** argv) {
    const std::string want = argc > 1 ? argv[1] : "";
    bool found = want.empty();
    for (const auto& [name, run] : kModes) {
        if (!want.empty() && name != want) continue;
        found = true;
        if (run() != 0) return 1;
    }
    if (!found) {
        std::fprintf(stderr, "unknown mode: %s\n", want.c_str());
        return 2;
    }
    std::printf("pianoroll_tools_check %s: OK\n", want.empty() ? "all" : want.c_str());
    return 0;
}
