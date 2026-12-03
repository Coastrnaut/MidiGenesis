// Qt-free layered piano roll grid and snap check (MG-417): links only mg_core; runs in every preset.
// Acceptance: exact tick positions; no snapping drift.
// - positions: every grid position equals an independent exact oracle (barStart + floor(k * whole * normal * dot /
//   (den * actual * dotDen)), restarted at each bar of a variable meter 4/4, 7/8, 3/4, 5/16, 6/8, 4/4) for straight,
//   dotted and tuplet divisions including non-integer steps (7:4 at 1/16 = 480/7 ticks); bar starts are positions;
// - snapping: nearest position, ties to the earlier one (brute force over the bar's positions), idempotent; 10,000
//   snap/move cycles never drift; gridFloor/gridNext bracket t;
// - validation and labels; the override inverts snapping; a snapped drag puts the pressed note's start (resize: end)
//   on a grid position computed from the total displacement (no drift over 2,000 intermediate moves); keyboard nudge
//   moves by one grid position;
// - quantize preview: starts/ends/strength, unchanged count, read-only; its Timing edit applies exactly, refuses stale
//   or locked targets, and undoes through the core UndoHistory.
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/snap.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

TimeMap variableMeter() {
    TimeMap tm(480);
    tm.setMeter(0, 4, 4);
    tm.setMeter(1, 7, 8);
    tm.setMeter(2, 3, 4);
    tm.setMeter(3, 5, 16);
    tm.setMeter(4, 6, 8);
    tm.setMeter(5, 4, 4);
    return tm;
}

std::int64_t fdiv(std::int64_t a, std::int64_t b) { return a / b - ((a % b != 0) && ((a < 0) != (b < 0))); }

// Independent oracle: all grid positions of `bar`, ascending, from the definition.
std::vector<Tick> oraclePositions(const GridDivision& d, const TimeMap& tm, int bar) {
    const Tick bs = tm.barToTick(bar), be = tm.barToTick(bar + 1);
    std::int64_t num = 0, den = 1;
    if (d.kind == GridDivision::Kind::Bar) { num = be - bs; den = 1; }
    else if (d.kind == GridDivision::Kind::Beat) { num = 4 * 480 / tm.meterAtBar(bar).denominator; den = 1; }
    else {
        num = 4 * 480 * std::int64_t(d.tupletNormal) * (d.dotted ? 3 : 1);
        den = std::int64_t(d.denominator) * d.tupletActual * (d.dotted ? 2 : 1);
    }
    std::vector<Tick> out;
    for (std::int64_t k = 0;; ++k) {
        const Tick p = bs + fdiv(k * num, den);
        if (p >= be) break;
        if (out.empty() || out.back() != p) out.push_back(p);
    }
    return out;
}

std::vector<GridDivision> divisions() {
    std::vector<GridDivision> v = {barDivision(), beatDivision()};
    for (int den : {1, 2, 4, 8, 16, 32, 64}) v.push_back(noteDivision(den));
    for (int den : {4, 8, 16, 32}) v.push_back(noteDivision(den, 3, 2));
    v.push_back(noteDivision(16, 5, 4));
    v.push_back(noteDivision(16, 7, 4));   // 480/7-tick steps: non-integer
    v.push_back(noteDivision(8, 7, 8));
    v.push_back(noteDivision(32, 9, 8));
    GridDivision dotted = noteDivision(8);
    dotted.dotted = true;
    v.push_back(dotted);
    return v;
}

int positions() {
    const TimeMap tm = variableMeter();
    int checked = 0;
    for (const GridDivision& d : divisions()) {
        CHECK(d.validate().ok());
        for (int bar = 0; bar < 8; ++bar) {
            const std::vector<Tick> want = oraclePositions(d, tm, bar);
            CHECK(!want.empty() && want.front() == tm.barToTick(bar));  // bar start always a grid position
            for (std::size_t k = 0; k < want.size(); ++k) {
                CHECK(gridPosition(d, tm, bar, std::int64_t(k)) == want[k]);  // no duplicates at 480 PPQ
                ++checked;
            }
            // Brute force over every tick of the bar: floor/next/snap against the oracle positions.
            const Tick bs = tm.barToTick(bar), be = tm.barToTick(bar + 1);
            std::vector<Tick> all = want;
            all.push_back(be);  // next bar start
            for (Tick t = bs; t < be; ++t) {
                Tick lo = all.front(), hi = be;
                for (Tick p : all) {
                    if (p <= t) lo = p;
                    if (p > t) { hi = p; break; }
                }
                CHECK(gridFloor(t, d, tm) == lo);
                CHECK(gridNext(t, d, tm) == hi);
                const Tick near = (t - lo) <= (hi - t) ? lo : hi;
                CHECK(snapTick(t, d, tm) == near);
                CHECK(snapTick(near, d, tm) == near);  // idempotent
                ++checked;
            }
        }
    }
    std::printf("grid positions/ticks checked: %d\n", checked);
    return 0;
}

int specifics() {
    TimeMap tm(480);
    CHECK(gridStep(noteDivision(16), tm, 0) == (TickStep{120, 1}));
    CHECK(gridStep(noteDivision(8, 3, 2), tm, 0) == (TickStep{160, 1}));
    CHECK(gridStep(noteDivision(16, 7, 4), tm, 0) == (TickStep{480, 7}));
    GridDivision dotted = noteDivision(4);
    dotted.dotted = true;
    CHECK(gridStep(dotted, tm, 0) == (TickStep{720, 1}));
    CHECK(gridPosition(noteDivision(16, 7, 4), tm, 0, 1) == 68);   // floor(480/7)
    CHECK(gridPosition(noteDivision(16, 7, 4), tm, 0, 7) == 480);  // exact again at the beat
    CHECK(snapTick(-50, noteDivision(16), tm) == 0);
    CHECK(snapTick(60, noteDivision(16), tm) == 0);    // tie -> earlier
    CHECK(snapTick(61, noteDivision(16), tm) == 120);
    // labels and validation
    CHECK(noteDivision(16).label() == "1/16");
    CHECK(noteDivision(8, 3, 2).label() == "1/8 triplet");
    CHECK(noteDivision(16, 5, 4).label() == "1/16 5:4");
    CHECK(dotted.label() == "1/4 dotted");
    CHECK(barDivision().label() == "Bar" && beatDivision().label() == "Beat");
    for (GridDivision bad : {noteDivision(12), noteDivision(128), noteDivision(0), noteDivision(16, 3, 1), noteDivision(16, 16, 15),
                             noteDivision(16, 0, 2)}) {
        Status s = bad.validate();
        CHECK(!s.ok() && s.error().code == "pianoroll.grid_bad_division");
    }
    GridDivision dt = noteDivision(8, 3, 2);
    dt.dotted = true;
    CHECK(!dt.validate().ok());
    // override inverts
    SnapSettings s;
    CHECK(snapActive(s, false) && !snapActive(s, true));
    s.enabled = false;
    CHECK(!snapActive(s, false) && snapActive(s, true));
    return 0;
}

int noDrift() {
    const TimeMap tm = variableMeter();
    Lcg rng{0x417};
    for (const GridDivision& d : divisions()) {
        // Snapping a snapped tick, or moving by a whole number of positions and back, returns the same tick.
        Tick t = snapTick(Tick(rng.range(0, 30000)), d, tm);
        const Tick start = t;
        for (int i = 0; i < 10000 / int(divisions().size()) + 1; ++i) {
            const Tick nxt = gridNext(t, d, tm);
            CHECK(snapTick(nxt, d, tm) == nxt);
            CHECK(gridFloor(nxt - 1, d, tm) == t);  // the previous position of nxt is t
            t = snapTick(nxt, d, tm);
        }
        // Walk back with gridFloor(t - 1) to the start: exact reverse.
        int guard = 0;
        while (t > start && guard++ < 20000) t = gridFloor(t - 1, d, tm);
        CHECK(t == start);
    }
    return 0;
}

struct DragFx {
    Composition c;
    StableId A = 0, n1 = 0, n2 = 0;
};

DragFx dragFixture() {
    DragFx f;
    f.c.timeMap = variableMeter();
    Track& a = fxTrack(f.c, "A");
    f.A = a.id;
    a.notes = {fxNote(f.c, 130, 200, 60), fxNote(f.c, 1000, 333, 64)};
    f.n1 = a.notes[0].id;
    f.n2 = a.notes[1].id;
    return f;
}

int snappedDrag() {
    DragFx f = dragFixture();
    const Scene scene = Scene::build(f.c).value();
    const LayerOrder order = LayerOrder::fromScene(scene);
    Viewport vp = multiTrackView();
    vp.zoom = {1, 4};  // 4 ticks per pixel
    vp.width = 2000;
    vp.scrollX = 0;
    RollGesture g;
    g.setScope(focusScope(f.c, order));
    SnapSettings s{true, noteDivision(16)};
    g.setSnap(s, &f.c.timeMap);
    const NoteItem* n1 = scene.findNote(f.n1);
    CHECK(n1);
    // + 6: inside the body (MG-421 made the first 4 px of a note its start handle).
    const std::int64_t px = vp.xOfTick(n1->start) + 6, py = vp.yOfPitch(60) + 2;
    CHECK(g.press(scene, order, vp, px, py).kind != GestureResult::Kind::Refused);
    // Many intermediate moves, then release: the result depends only on the final displacement.
    Lcg rng{7};
    for (int i = 0; i < 2000; ++i) g.move(scene, vp, px + rng.range(-100, 300), py);
    GestureResult r = g.release(scene, vp, px + 100, py);  // +400 ticks -> 530 -> nearest 1/16 = 480
    CHECK(r.kind == GestureResult::Kind::Edit);
    CHECK(r.edit.kind == EditKind::Move);
    CHECK(130 + r.edit.deltaTick == snapTick(130 + 400, noteDivision(16), f.c.timeMap));
    CHECK(130 + r.edit.deltaTick == 480);
    // Override held: no snapping.
    g.setSnapOverride(true);
    CHECK(g.press(scene, order, vp, px, py).kind != GestureResult::Kind::Refused);
    r = g.release(scene, vp, px + 100, py);
    CHECK(r.kind == GestureResult::Kind::Edit && r.edit.deltaTick == 400);
    g.setSnapOverride(false);
    // Resize snaps the end: n2 ends at 1333; dragging the end by +40 px (+160 ticks) -> 1493 -> nearest 1/16 in bar 0
    // (4/4, 0..1920) = 1440.
    const NoteItem* n2 = scene.findNote(f.n2);
    const std::int64_t ex = vp.xOfTick(n2->end()) - 1, ey = vp.yOfPitch(64) + 2;
    GestureResult p = g.press(scene, order, vp, ex, ey);
    CHECK(p.kind != GestureResult::Kind::Refused);
    r = g.release(scene, vp, ex + 40, ey);
    CHECK(r.kind == GestureResult::Kind::Edit && r.edit.kind == EditKind::Resize);
    CHECK(n2->end() + r.edit.deltaDuration == 1440);
    // Shrinking past the start keeps at least one grid step: end snaps to gridNext(start) = 1080.
    p = g.press(scene, order, vp, ex, ey);
    r = g.release(scene, vp, ex - 300, ey);
    CHECK(r.kind == GestureResult::Kind::Edit);
    CHECK(n2->end() + r.edit.deltaDuration == gridNext(n2->start, noteDivision(16), f.c.timeMap));
    // Keyboard nudge by grid: Right moves the anchor (first selected note) to the next grid position.
    g.cancel();
    CHECK(g.selectAll(scene).kind == GestureResult::Kind::SelectionChanged);  // anchor = earliest start (n1)
    r = g.nudgeGrid(scene, +1);
    CHECK(r.kind == GestureResult::Kind::Edit && 130 + r.edit.deltaTick == 240);
    r = g.nudgeGrid(scene, -1);
    CHECK(r.kind == GestureResult::Kind::Edit && 130 + r.edit.deltaTick == 120);
    return 0;
}

int divisionLinesCheck() {
    const TimeMap tm = variableMeter();
    int drawn = 0, omitted = 0;
    for (const GridDivision& d : divisions()) {
        for (std::int64_t den : {1, 2, 4, 8, 16, 64, 1024}) {
            for (std::int64_t sx : {std::int64_t(0), std::int64_t(37), std::int64_t(500)}) {
                Viewport vp;
                vp.width = 600;
                vp.height = 100;
                vp.zoom = {1, den};
                vp.scrollX = sx;
                const DivisionLines dv = divisionLines(vp, tm, d);
                CHECK(dv.sub.size() <= std::size_t(vp.width / 4 + 1));  // bounded by the width
                std::int64_t last = -1000;
                std::set<std::int64_t> beatXs;
                for (const auto& l : dv.base.lines) beatXs.insert(l.x);
                for (std::int64_t x : dv.sub) {
                    CHECK(x >= 0 && x < vp.width);
                    CHECK(x - last >= 4);  // at least 4 px apart
                    last = x;
                    const Tick t = vp.firstTickAtX(x);
                    // Each line is a grid position of `d` that is not a bar or beat position.
                    Tick p = t;
                    while (vp.xOfTick(p) == x && snapTick(p, d, tm) != p) ++p;
                    CHECK(vp.xOfTick(p) == x && snapTick(p, d, tm) == p);
                    const int bar = tm.tickToBar(p).bar;
                    CHECK((p - tm.barToTick(bar)) % tm.ticksPerBeat(bar) != 0);
                }
                if (d.kind != GridDivision::Kind::Note) CHECK(dv.sub.empty());
                drawn += int(dv.sub.size());
                omitted += dv.subOmitted ? 1 : 0;
            }
        }
    }
    CHECK(drawn > 1000 && omitted > 0);  // both regimes exercised
    std::printf("division lines checked: %d drawn, %d dense views omitted\n", drawn, omitted);
    return 0;
}

int quantize() {
    DragFx f = dragFixture();
    Track& a = f.c.tracks[0];
    a.notes.push_back(fxNote(f.c, 240, 120, 67));  // already on the 1/16 grid
    const StableId onGrid = a.notes.back().id;
    const std::string before = toJson(f.c).dump();
    std::vector<NoteTarget> targets = {{f.n1, f.A}, {f.n2, f.A}, {onGrid, f.A}};
    QuantizeOptions o;
    o.division = noteDivision(16);
    auto p = quantizePreview(f.c, targets, o);
    CHECK(p.ok());
    CHECK(toJson(f.c).dump() == before);  // preview is read-only
    CHECK(p.value().changes.size() == 2 && p.value().unchanged == 1);
    CHECK(p.value().changes[0].noteId == f.n1 && p.value().changes[0].newStart == 120 && p.value().changes[0].newDuration == 200);
    CHECK(p.value().changes[1].newStart == 960 && p.value().changes[1].newDuration == 333);
    CHECK(p.value().summary() == "2 notes move, 1 already on the grid");
    // ends + strength 50: n1 130 -> 125 (half of -10 rounded toward the grid = -5); end 330 -> 360 grid, half = +15 -> 345.
    o.ends = true;
    o.strengthPercent = 50;
    auto q = quantizePreview(f.c, targets, o);
    CHECK(q.ok());
    CHECK(q.value().changes[0].newStart == 125 && q.value().changes[0].newStart + q.value().changes[0].newDuration == 345);
    o.strengthPercent = 0;
    CHECK(!quantizePreview(f.c, targets, o).ok());
    o.strengthPercent = 100;
    CHECK(!quantizePreview(f.c, {{999999, f.A}}, o).ok());
    // Apply through the edit path as one undo step.
    const EditScope scope = focusScope(f.c, LayerOrder::fromScene(Scene::build(f.c).value()));
    o.ends = false;
    NoteEdit e = quantizeEdit(quantizePreview(f.c, targets, o).value(), scope.token());
    CHECK(e.kind == EditKind::Timing && e.targets.size() == 2 && e.timings.size() == 2);
    CHECK(e.label() == "Quantize 2 notes");
    UndoHistory h;
    Composition c = f.c;
    h.push(c, "start");
    CHECK(applyEdit(c, e, scope).ok());
    h.push(c, e.label());
    for (const Note& n : c.tracks[0].notes) {
        if (n.id == f.n1) CHECK(n.start == 120 && n.duration == 200);
        if (n.id == f.n2) CHECK(n.start == 960 && n.duration == 333);
        if (n.id == onGrid) CHECK(n.start == 240);
    }
    Status again = validateEdit(c, e, scope);
    CHECK(!again.ok() && again.error().code == "pianoroll.edit_noop");  // already applied
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    // Locked note refused as a whole, song unchanged.
    Composition locked = f.c;
    locked.tracks[0].notes[1].locked = true;
    const std::string lockedBefore = toJson(locked).dump();
    Status s = applyEdit(locked, e, scope);
    CHECK(!s.ok() && s.error().code == "pianoroll.note_locked");
    CHECK(toJson(locked).dump() == lockedBefore);
    // Bad timing ranges refused.
    NoteEdit badEdit = e;
    badEdit.timings[0].duration = 0;
    CHECK(!validateEdit(f.c, badEdit, scope).ok());
    badEdit = e;
    badEdit.timings.pop_back();
    Status mm = validateEdit(f.c, badEdit, scope);
    CHECK(!mm.ok() && mm.error().code == "pianoroll.edit_timing_mismatch");
    badEdit = e;
    badEdit.timings[0].noteId = badEdit.timings[1].noteId;
    CHECK(!validateEdit(f.c, badEdit, scope).ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_snap_check) {
    if (specifics() != 0) return 1;
    if (positions() != 0) return 1;
    if (noDrift() != 0) return 1;
    if (snappedDrag() != 0) return 1;
    if (divisionLinesCheck() != 0) return 1;
    if (quantize() != 0) return 1;
    std::printf("pianoroll_snap_check: OK\n");
    return 0;
}
