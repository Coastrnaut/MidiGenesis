// Qt-free layered piano roll move/resize check (MG-421): links only mg_core; runs in every preset.
// Acceptance: cancellation restores the original; lock and negative duration refused.
// - ResizeStart edit (start += d, length -= d, end fixed): validation, application, label, exact undo;
//   pianoroll.edit_nonpositive_length for Resize and ResizeStart (song unchanged); other ranges keep edit_out_of_range;
// - hit parts: start and end handles (4 px each) on notes >= 8 px wide, pre-existing rule for narrower notes, checked
//   against a brute-force oracle over every pixel of random notes;
// - Shift constraint: >= 2,000 random drags change only the dominant axis and equal the free move on that axis;
// - start handle: >= 2,000 random start drags keep every end fixed, lengths >= 1, snapped start on the grid unless a
//   clamp bound applies;
// - cancellation: >= 2,000 random presses/drags cancelled by cancel(), setScope, setTool or syncSelection restore the
//   pre-press selection, leave the song byte-identical and produce no edit;
// - locks and lengths: >= 2,000 random drags with random track/note locks and lock races: no applied edit changes a
//   locked note or track and no note ever ends shorter than one tick;
// - keyboard edge resizing equals a one-grid-step handle drag; refusals; preview descriptions.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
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
using Kind = GestureResult::Kind;

static_assert(kResizeHandlePx == 4);
static_assert(kStartHandleMinWidthPx == 2 * kResizeHandlePx);
static_assert(int(EditKind::ResizeStart) == 6);  // appended; earlier values unchanged
static_assert(int(EditKind::Create) == 5);
static_assert(int(HitPart::ResizeStart) == 3);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

Viewport view() {
    Viewport vp;
    vp.width = 1000;
    vp.height = 160;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};  // 4 ticks per pixel
    vp.scrollY = (127 - 76) * 8;
    return vp;
}

const Note* noteById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

int editPath() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");
    c.tracks[0].notes = {fxNote(c, 480, 480, 60), fxNote(c, 1920, 240, 62)};
    const StableId A = c.tracks[0].id;
    const StableId n0 = c.tracks[0].notes[0].id, n1 = c.tracks[0].notes[1].id;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));
    NoteEdit e;
    e.kind = EditKind::ResizeStart;
    e.targets = {{n0, A}, {n1, A}};
    e.deltaTick = 120;
    e.scopeToken = scope.token();
    CHECK(e.label() == "Resize start of 2 notes in 1 track");
    const std::string before = toJson(c).dump();
    UndoHistory h;
    Composition w = c;
    h.push(w, "start");
    CHECK(applyEdit(w, e, scope).ok());
    h.push(w, e.label());
    CHECK(noteById(w, n0)->start == 600 && noteById(w, n0)->duration == 360 && noteById(w, n0)->start + noteById(w, n0)->duration == 960);
    CHECK(noteById(w, n1)->start == 2040 && noteById(w, n1)->duration == 120);
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    auto refused = [&](const Composition& song, NoteEdit x, const char* code) {
        Composition t = song;
        const std::string b = toJson(t).dump();
        Status s = applyEdit(t, x, scope);
        return !s.ok() && s.error().code == code && toJson(t).dump() == b;
    };
    NoteEdit x = e;
    x.deltaTick = 240;  // n1 would become 0 ticks long
    CHECK(refused(c, x, "pianoroll.edit_nonpositive_length"));
    x.deltaTick = 1000;  // negative length
    CHECK(refused(c, x, "pianoroll.edit_nonpositive_length"));
    x.deltaTick = 239;  // exactly one tick left: allowed
    Composition ok = c;
    CHECK(applyEdit(ok, x, scope).ok() && noteById(ok, n1)->duration == 1);
    x.deltaTick = -481;  // n0 would start before 0
    CHECK(refused(c, x, "pianoroll.edit_out_of_range"));
    x.deltaTick = 0;
    CHECK(refused(c, x, "pianoroll.edit_noop"));
    NoteEdit r;
    r.kind = EditKind::Resize;
    r.targets = {{n1, A}};
    r.scopeToken = scope.token();
    r.deltaDuration = -240;
    CHECK(refused(c, r, "pianoroll.edit_nonpositive_length"));
    r.deltaDuration = -5000;
    CHECK(refused(c, r, "pianoroll.edit_nonpositive_length"));
    r.deltaDuration = kMaxTick;
    CHECK(refused(c, r, "pianoroll.edit_out_of_range"));
    // Locks and scope are checked for ResizeStart exactly as for the other kinds.
    Composition tl = c;
    tl.tracks[0].locked = true;
    CHECK(refused(tl, e, "pianoroll.track_locked"));
    Composition nl = c;
    nl.tracks[0].notes[1].locked = true;
    CHECK(refused(nl, e, "pianoroll.note_locked"));
    x = e;
    x.scopeToken = "focus:0";
    CHECK(refused(c, x, "pianoroll.scope_changed"));
    std::puts("edit path: OK");
    return 0;
}

HitPart oracle(const PixelRect& r, std::int64_t x) {
    if (r.w >= kStartHandleMinWidthPx) {
        if (x < r.x + kResizeHandlePx) return HitPart::ResizeStart;
        if (x >= r.x + r.w - kResizeHandlePx) return HitPart::ResizeEnd;
        return HitPart::Body;
    }
    const std::int64_t handle = std::min<std::int64_t>(kResizeHandlePx, r.w / 2);
    return r.w >= 2 && x >= r.x + r.w - handle ? HitPart::ResizeEnd : HitPart::Body;
}

int hitParts() {
    Lcg rng{0x421a};
    int pixels = 0, starts = 0;
    for (int i = 0; i < 400; ++i) {
        Composition c;
        fxTrack(c, "A");
        const Tick start = Tick(rng.range(0, 2000));
        const Tick dur = Tick(rng.range(1, 80));  // 1..20 px at 4 ticks per pixel
        c.tracks[0].notes = {fxNote(c, start, dur, 70)};
        const Scene sc = Scene::build(c).value();
        const LayerOrder order = LayerOrder::fromScene(sc);
        const Viewport vp = view();
        const PixelRect r = vp.noteRect(*sc.findNote(c.tracks[0].notes[0].id));
        const std::int64_t y = vp.yOfPitch(70) + 3;
        for (std::int64_t x = r.x; x < r.x + r.w; ++x) {
            const HitResult h = hitTest(sc, order, vp, x, y);
            CHECK(h.hit() && h.top.part == oracle(r, x));
            starts += h.top.part == HitPart::ResizeStart;
            ++pixels;
        }
    }
    std::printf("hit parts: %d pixels compared with the oracle, %d start-handle pixels\n", pixels, starts);
    CHECK(pixels > 2000 && starts > 100);
    return 0;
}

struct Song {
    Composition c;
    StableId a = 0;
};

Song randomSong(Lcg& rng, int notes) {
    Song s;
    fxTrack(s.c, "A");
    s.a = s.c.tracks[0].id;
    for (int i = 0; i < notes; ++i)
        s.c.tracks[0].notes.push_back(fxNote(s.c, Tick(rng.range(0, 30)) * 120, Tick(rng.range(2, 8)) * 60, int(rng.range(60, 72))));
    std::stable_sort(s.c.tracks[0].notes.begin(), s.c.tracks[0].notes.end(), [](const Note& x, const Note& y) {
        if (x.start != y.start) return x.start < y.start;
        if (x.pitch != y.pitch) return x.pitch < y.pitch;
        return x.id < y.id;
    });
    return s;
}

// Pixel of a note's body centre (always a Body part: notes here are >= 30 px wide).
void bodyPoint(const Viewport& vp, const NoteItem& n, std::int64_t& x, std::int64_t& y) {
    const PixelRect r = vp.noteRect(n);
    x = r.x + r.w / 2;
    y = r.y + r.h / 2;
}

// A note that is the only hit at its body centre (no overlap list).
const NoteItem* soleNote(const Scene& sc, const LayerOrder& order, const Viewport& vp, Lcg& rng, const Composition& c) {
    for (int tries = 0; tries < 20; ++tries) {
        const auto& notes = c.tracks[0].notes;
        const NoteItem* n = sc.findNote(notes[std::size_t(rng.range(0, std::int64_t(notes.size()) - 1))].id);
        std::int64_t x = 0, y = 0;
        bodyPoint(vp, *n, x, y);
        if (hitTest(sc, order, vp, x, y).candidates.size() == 1) return n;
    }
    return nullptr;
}

int constraint() {
    Lcg rng{0x421b};
    int drags = 0, timeOnly = 0, pitchOnly = 0;
    while (drags < 2400) {
        Song s = randomSong(rng, 4);
        const Scene sc = Scene::build(s.c).value();
        const LayerOrder order = LayerOrder::fromScene(sc);
        const Viewport vp = view();
        const NoteItem* n = soleNote(sc, order, vp, rng, s.c);
        if (!n) continue;
        const bool snap = rng.range(0, 1) == 1;
        RollGesture free, con;
        for (RollGesture* g : {&free, &con}) {
            g->setScope(focusScope(s.c, order));
            g->setSnap({snap, noteDivision(16)}, &s.c.timeMap);
            g->selectAll(sc);
        }
        std::int64_t x = 0, y = 0;
        bodyPoint(vp, *n, x, y);
        CHECK(free.press(sc, order, vp, x, y).kind != Kind::Refused);
        CHECK(con.press(sc, order, vp, x, y).kind != Kind::Refused);
        con.setConstrain(true);
        CHECK(con.constrained());
        const std::int64_t dx = rng.range(-200, 200), dy = rng.range(-60, 60);
        free.move(sc, vp, x + dx, y + dy);
        con.move(sc, vp, x + dx, y + dy);
        if (!free.dragging()) continue;
        const DragPreview& f = free.preview();
        const DragPreview& p = con.preview();
        CHECK(f.axis == Axis::None);
        if (std::abs(dx) >= std::abs(dy)) {
            CHECK(p.axis == Axis::Time && p.deltaPitch == 0 && p.deltaTick == f.deltaTick);
            ++timeOnly;
        } else {
            CHECK(p.axis == Axis::Pitch && p.deltaTick == 0 && p.deltaPitch == f.deltaPitch);
            ++pitchOnly;
        }
        // Releasing the modifier restores the free move from the same total displacement.
        con.setConstrain(false);
        con.move(sc, vp, x + dx, y + dy);
        CHECK(con.preview().axis == Axis::None && con.preview().deltaTick == f.deltaTick && con.preview().deltaPitch == f.deltaPitch);
        con.setConstrain(true);
        const GestureResult r = con.release(sc, vp, x + dx, y + dy);
        if (r.kind == Kind::Edit) {
            CHECK(r.edit.kind == EditKind::Move);
            CHECK(r.edit.deltaTick == 0 || r.edit.deltaPitch == 0);
        }
        free.cancel();
        ++drags;
    }
    std::printf("constraint: %d drags (%d time only, %d pitch only)\n", drags, timeOnly, pitchOnly);
    CHECK(timeOnly > 500 && pitchOnly > 300);
    return 0;
}

int startHandle() {
    Lcg rng{0x421c};
    int drags = 0, edits = 0, onGrid = 0;
    while (drags < 2400) {
        Song s = randomSong(rng, 3);
        const Scene sc = Scene::build(s.c).value();
        const LayerOrder order = LayerOrder::fromScene(sc);
        const Viewport vp = view();
        const NoteItem* n = soleNote(sc, order, vp, rng, s.c);
        if (!n) continue;
        const PixelRect rc = vp.noteRect(*n);
        const std::int64_t x = rc.x + 1, y = rc.y + rc.h / 2;
        const HitResult h = hitTest(sc, order, vp, x, y);
        if (h.candidates.size() != 1 || h.top.part != HitPart::ResizeStart) continue;
        const bool snap = rng.range(0, 1) == 1;
        RollGesture g;
        g.setScope(focusScope(s.c, order));
        g.setSnap({snap, noteDivision(16)}, &s.c.timeMap);
        g.selectAll(sc);
        CHECK(g.press(sc, order, vp, x, y).kind != Kind::Refused);
        const std::int64_t dx = rng.range(-300, 300);
        g.move(sc, vp, x + dx, y + rng.range(-20, 20));
        ++drags;
        if (g.dragging()) CHECK(g.preview().kind == EditKind::ResizeStart && g.preview().deltaPitch == 0);
        const GestureResult r = g.release(sc, vp, x + dx, y);
        if (r.kind != Kind::Edit) continue;
        CHECK(r.edit.kind == EditKind::ResizeStart && r.edit.targets.size() == s.c.tracks[0].notes.size());
        Composition w = s.c;
        CHECK(applyEdit(w, r.edit, focusScope(s.c, order)).ok());
        Tick minStart = kMaxTick, minDur = kMaxTick;
        for (const auto& o : s.c.tracks[0].notes) {
            minStart = std::min(minStart, o.start);
            minDur = std::min(minDur, o.duration);
            const Note* m = noteById(w, o.id);
            CHECK(m && m->start + m->duration == o.start + o.duration);  // end fixed
            CHECK(m->duration >= 1 && m->start >= 0 && m->pitch == o.pitch);
        }
        if (snap) {
            const Tick ns = n->start + r.edit.deltaTick;
            const bool grid = gridFloor(ns, noteDivision(16), s.c.timeMap) == ns;
            CHECK(grid || r.edit.deltaTick == -minStart || r.edit.deltaTick == minDur - 1);
            onGrid += grid;
        }
        ++edits;
    }
    std::printf("start handle: %d drags, %d edits, %d snapped starts on the grid\n", drags, edits, onGrid);
    CHECK(edits > 1500 && onGrid > 400);
    return 0;
}

int cancellation() {
    Lcg rng{0x421d};
    int cancelled = 0, restored = 0;
    std::map<int, int> byWay;
    while (cancelled < 2400) {
        Song s = randomSong(rng, 5);
        const Scene sc = Scene::build(s.c).value();
        const LayerOrder order = LayerOrder::fromScene(sc);
        const Viewport vp = view();
        const EditScope scope = focusScope(s.c, order);
        RollGesture g;
        g.setScope(scope);
        g.setSnap({rng.range(0, 1) == 1, noteDivision(8)}, &s.c.timeMap);
        // Random prior selection (possibly empty).
        std::vector<StableId> ids;
        for (const auto& n : s.c.tracks[0].notes)
            if (rng.range(0, 2) == 0) ids.push_back(n.id);
        g.selectIds(sc, ids, SelectMode::Replace);
        const std::vector<NoteTarget> pre = g.selection();
        const std::string songBefore = toJson(s.c).dump();
        const NoteItem* n = soleNote(sc, order, vp, rng, s.c);
        if (!n) continue;
        const PixelRect rc = vp.noteRect(*n);
        const int part = int(rng.range(0, 2));  // body, start handle, end handle
        const std::int64_t x = part == 0 ? rc.x + rc.w / 2 : part == 1 ? rc.x + 1 : rc.x + rc.w - 2;
        const std::int64_t y = rc.y + rc.h / 2;
        g.press(sc, order, vp, x, y);
        if (!g.pressed()) continue;
        const int moves = int(rng.range(0, 12));
        for (int m = 0; m < moves; ++m) {
            g.setConstrain(rng.range(0, 1) == 1);
            g.move(sc, vp, x + rng.range(-300, 300), y + rng.range(-80, 80));
        }
        const int way = int(rng.range(0, 3));
        ++byWay[way];
        if (way == 0) g.cancel();
        else if (way == 1) g.setScope(scope);
        else if (way == 2) g.setTool(RollTool::Select);
        else g.syncSelection(sc);
        CHECK(!g.pressed() && !g.dragging() && !g.preview().active);
        CHECK(g.selection() == pre);
        CHECK(g.release(sc, vp, x + 50, y).kind == Kind::None);
        CHECK(toJson(s.c).dump() == songBefore);
        ++cancelled;
        restored += g.selection() == pre;
    }
    std::printf("cancellation: %d cancelled presses/drags (cancel %d, scope %d, tool %d, sync %d), %d selections restored, 0 edits\n",
                cancelled, byWay[0], byWay[1], byWay[2], byWay[3], restored);
    CHECK(restored == cancelled);
    // cancel() reports whether the selection changed back.
    Song s = randomSong(rng, 2);
    const Scene sc = Scene::build(s.c).value();
    const LayerOrder order = LayerOrder::fromScene(sc);
    const Viewport vp = view();
    RollGesture g;
    g.setScope(focusScope(s.c, order));
    CHECK(!g.cancel());
    std::int64_t x = 0, y = 0;
    const NoteItem* n = soleNote(sc, order, vp, rng, s.c);
    CHECK(n);
    bodyPoint(vp, *n, x, y);
    g.press(sc, order, vp, x, y);  // selects the note
    CHECK(g.selection().size() == 1);
    CHECK(g.cancel() && g.selection().empty());
    return 0;
}

int locksAndLengths() {
    Lcg rng{0x421e};
    int drags = 0, applied = 0, lockRefused = 0, raceRefused = 0, pressRefused = 0;
    while (drags < 2400) {
        Composition c;
        fxTrack(c, "A");
        fxTrack(c, "B");
        for (auto& t : c.tracks) {
            t.locked = rng.range(0, 4) == 0;
            for (int i = 0; i < 3; ++i) {
                Note nn = fxNote(c, Tick(rng.range(0, 30)) * 120, Tick(rng.range(2, 8)) * 60, int(rng.range(60, 72)));
                nn.locked = rng.range(0, 3) == 0;
                t.notes.push_back(nn);
            }
        }
        const Scene sc = Scene::build(c).value();
        LayerOrder order = LayerOrder::fromScene(sc);
        order.active = c.tracks[std::size_t(rng.range(0, 1))].id;
        const bool multi = rng.range(0, 2) == 0;
        const EditScope scope = multi ? multiTrackScope(c, order, {c.tracks[0].id, c.tracks[1].id}) : focusScope(c, order);
        const Viewport vp = view();
        RollGesture g;
        g.setScope(scope);
        g.setSnap({rng.range(0, 1) == 1, noteDivision(16)}, &c.timeMap);
        g.selectAll(sc);
        // Press a random note at a random part.
        const Track& tr = c.tracks[std::size_t(rng.range(0, 1))];
        const NoteItem* n = sc.findNote(tr.notes[std::size_t(rng.range(0, 2))].id);
        const PixelRect rc = vp.noteRect(*n);
        const int part = int(rng.range(0, 2));
        const std::int64_t x = part == 0 ? rc.x + rc.w / 2 : part == 1 ? rc.x + 1 : rc.x + rc.w - 2;
        const std::int64_t y = rc.y + rc.h / 2;
        const GestureResult p = g.press(sc, order, vp, x, y);
        ++drags;
        if (p.kind == Kind::Refused) {
            ++pressRefused;
            CHECK(!g.pressed());
            continue;
        }
        if (!g.pressed()) continue;
        for (int m = 0; m < 6; ++m) g.move(sc, vp, x + rng.range(-500, 500), y + rng.range(-40, 40));
        const GestureResult r = g.release(sc, vp, x + rng.range(-500, 500), y);
        if (r.kind != Kind::Edit) continue;
        // The produced edit never names a locked note or track and never shortens below one tick.
        Composition w = c;
        const bool race = rng.range(0, 4) == 0;
        if (race) {
            if (rng.range(0, 1) == 0) {
                for (auto& t : w.tracks)
                    if (t.id == r.edit.targets.front().trackId) t.locked = true;
            } else {
                for (auto& t : w.tracks)
                    for (auto& nn : t.notes)
                        if (nn.id == r.edit.targets.back().noteId) nn.locked = true;
            }
        }
        const std::string b = toJson(w).dump();
        const Status st = applyEdit(w, r.edit, scope);
        if (race) {
            CHECK(!st.ok() && (st.error().code == "pianoroll.track_locked" || st.error().code == "pianoroll.note_locked"));
            CHECK(toJson(w).dump() == b);
            ++raceRefused;
            continue;
        }
        if (!st.ok()) {
            ++lockRefused;
            CHECK(toJson(w).dump() == b);
            continue;
        }
        ++applied;
        for (std::size_t ti = 0; ti < w.tracks.size(); ++ti) {
            for (const auto& o : c.tracks[ti].notes) {
                const Note* m = noteById(w, o.id);
                CHECK(m && m->duration >= 1 && m->start >= 0);
                if (o.locked || c.tracks[ti].locked) CHECK(*m == o);
            }
        }
    }
    std::printf("locks and lengths: %d drags, %d refused at press, %d applied, %d refused at apply, %d lock races refused\n",
                drags, pressRefused, applied, lockRefused, raceRefused);
    CHECK(applied > 400 && pressRefused > 200 && raceRefused > 100);
    return 0;
}

int keyboard() {
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 480, 240, 60), fxNote(c, 1920, 120, 64)};
    const Scene sc = Scene::build(c).value();
    const LayerOrder order = LayerOrder::fromScene(sc);
    const Viewport vp = view();
    const StableId n0 = c.tracks[0].notes[0].id;
    RollGesture g;
    g.setScope(focusScope(c, order));
    CHECK(g.resizeEdge(sc, RollGesture::Edge::End, 1).code == "pianoroll.empty_selection");
    g.setSnap({true, noteDivision(16)}, &c.timeMap);
    g.selectIds(sc, {n0}, SelectMode::Replace);
    GestureResult r = g.resizeEdge(sc, RollGesture::Edge::End, 1);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Resize && r.edit.deltaDuration == 120);
    // Equal to a one-grid-step drag of the end handle (snap on): 30 px = 120 ticks.
    const PixelRect rc = vp.noteRect(*sc.findNote(n0));
    const std::int64_t ex = rc.x + rc.w - 2, y = rc.y + rc.h / 2;
    g.press(sc, order, vp, ex, y);
    GestureResult d = g.release(sc, vp, ex + 30, y);
    CHECK(d.kind == Kind::Edit && d.edit == r.edit);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, 1);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::ResizeStart && r.edit.deltaTick == 120);
    g.press(sc, order, vp, rc.x + 1, y);
    d = g.release(sc, vp, rc.x + 1 + 30, y);
    CHECK(d.kind == Kind::Edit && d.edit == r.edit);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, -1);
    CHECK(r.kind == Kind::Edit && r.edit.deltaTick == -120);
    r = g.resizeEdge(sc, RollGesture::Edge::End, -1);
    CHECK(r.kind == Kind::Edit && r.edit.deltaDuration == -120);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, 2);  // 480 -> 720 = end: zero length
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.edit_nonpositive_length");
    r = g.resizeEdge(sc, RollGesture::Edge::End, -2);
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.edit_nonpositive_length");
    // Snap off: one beat.
    g.setSnap({false, noteDivision(16)}, &c.timeMap);
    r = g.resizeEdge(sc, RollGesture::Edge::End, 1);
    CHECK(r.kind == Kind::Edit && r.edit.deltaDuration == 480);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, -1);
    CHECK(r.kind == Kind::Edit && r.edit.deltaTick == -480);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, -2);  // would start before 0: clamped to 0
    CHECK(r.kind == Kind::Edit && r.edit.deltaTick == -480);
    r = g.resizeEdge(sc, RollGesture::Edge::Start, 1);  // 240 long: refused
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.edit_nonpositive_length");
    // Locked note: not selectable, so nothing to resize.
    Composition lk = c;
    lk.tracks[0].notes[0].locked = true;
    const Scene sl = Scene::build(lk).value();
    RollGesture lg;
    lg.setScope(focusScope(lk, order));
    lg.selectIds(sl, {n0}, SelectMode::Replace);
    CHECK(lg.selection().empty());
    CHECK(lg.resizeEdge(sl, RollGesture::Edge::End, 1).kind == Kind::Refused);
    std::puts("keyboard: OK");
    return 0;
}

int descriptions() {
    DragPreview p;
    CHECK(describePreview(p).empty());
    p.active = true;
    p.notes = {1, 2, 3};
    p.kind = EditKind::Move;
    p.deltaTick = 480;
    p.deltaPitch = -2;
    CHECK(describePreview(p) == "Move 3 notes: +480 ticks, -2 semitones");
    p.axis = Axis::Time;
    p.deltaPitch = 0;
    CHECK(describePreview(p) == "Move 3 notes: +480 ticks, +0 semitones, time only");
    p.axis = Axis::Pitch;
    p.deltaTick = 0;
    p.deltaPitch = 12;
    CHECK(describePreview(p) == "Move 3 notes: +0 ticks, +12 semitones, pitch only");
    p.axis = Axis::None;
    p.kind = EditKind::Resize;
    p.notes = {7};
    p.deltaDuration = 120;
    CHECK(describePreview(p) == "Resize end of 1 note: +120 ticks");
    p.kind = EditKind::ResizeStart;
    p.deltaTick = -240;
    CHECK(describePreview(p) == "Resize start of 1 note: -240 ticks");
    std::puts("descriptions: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_move_check) {
    if (editPath() != 0) return 1;
    if (hitParts() != 0) return 1;
    if (constraint() != 0) return 1;
    if (startHandle() != 0) return 1;
    if (cancellation() != 0) return 1;
    if (locksAndLengths() != 0) return 1;
    if (keyboard() != 0) return 1;
    if (descriptions() != 0) return 1;
    std::printf("pianoroll_move_check: OK\n");
    return 0;
}
