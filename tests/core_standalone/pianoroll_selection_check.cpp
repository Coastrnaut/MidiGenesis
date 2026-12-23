// Qt-free layered piano roll selection-tools check (MG-419): links only mg_core; runs in every preset.
// Acceptance: keyboard and mouse equivalence; visible selection count.
// - lasso and Alt-range through RollGesture press/move/release on random multi-track songs (locked notes, a context
//   track) against an independent brute-force oracle and set-based mode combination (>= 3,000 gestures);
// - Shift-click adds, Ctrl-click toggles, plain empty click clears; a short empty drag changes nothing more;
// - keyboard cursor order and Up/Down rule; toggle, extend to first/last, clear;
// - equivalence (>= 1,000 targets each way): mouse-made selections rebuilt with keyboard commands only, and
//   keyboard-made selections rebuilt with mouse clicks only, give identical note-ID sets;
// - selection by IDs with missing / out_of_scope / locked rejections; summary texts; SharedSelection notes;
//   the song is never changed.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/select.h"
#include "midigenesis/timeline/selection.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;
using Kind = GestureResult::Kind;

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

// Three tracks (A, B editable in a multi-track scope; C context), notes in distinct (240-tick, pitch) cells so no
// two notes overlap anywhere; about 1 in 8 notes locked.
struct Fx {
    Composition c;
    StableId A = 0, B = 0, C = 0;
};

Fx randomSong(Lcg& g) {
    Fx f;
    f.A = fxTrack(f.c, "A").id;
    f.B = fxTrack(f.c, "B").id;
    f.C = fxTrack(f.c, "C").id;
    std::set<std::pair<int, int>> used;
    const int n = int(g.range(10, 40));
    for (int i = 0; i < n; ++i) {
        const int cell = int(g.range(0, 31)), pitch = int(g.range(60, 75));
        if (!used.insert({cell, pitch}).second) continue;
        Track& t = f.c.tracks[std::size_t(g.range(0, 2))];
        Note note = fxNote(f.c, Tick(cell) * 240, Tick(g.range(120, 240)), pitch);
        note.locked = g.range(0, 7) == 0;
        t.notes.push_back(note);
    }
    for (auto& t : f.c.tracks) t.sortEvents();
    return f;
}

Viewport view() {
    Viewport vp;
    vp.width = 2000;
    vp.height = 160;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};
    vp.scrollX = 0;
    vp.scrollY = (127 - 76) * 8;
    return vp;
}

std::set<StableId> ids(const std::vector<NoteTarget>& v) {
    std::set<StableId> s;
    for (const auto& t : v) s.insert(t.noteId);
    return s;
}

bool intersects(const PixelRect& a, const PixelRect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

const NoteItem* noteAt(const Scene& sc, const Viewport& vp, std::int64_t x, std::int64_t y) {
    for (const auto& t : sc.tracks())
        for (const auto& n : t.items)
            if (vp.noteRect(n).contains(x, y)) return &n;
    return nullptr;
}

std::set<StableId> oracleRect(const Scene& sc, const EditScope& scope, const Viewport& vp, const PixelRect& r) {
    std::set<StableId> s;
    for (const auto& t : sc.tracks())
        for (const auto& n : t.items)
            if (scope.contains(n.trackId) && !n.locked && intersects(vp.noteRect(n), r)) s.insert(n.noteId);
    return s;
}

std::set<StableId> oracleRange(const Scene& sc, const EditScope& scope, Tick b, Tick e) {
    std::set<StableId> s;
    for (const auto& t : sc.tracks())
        for (const auto& n : t.items)
            if (scope.contains(n.trackId) && !n.locked && n.start >= b && n.start < e) s.insert(n.noteId);
    return s;
}

std::set<StableId> combine(std::set<StableId> cur, const std::set<StableId>& p, SelectMode m) {
    if (m == SelectMode::Replace) return p;
    for (StableId id : p) {
        if (m == SelectMode::Add) cur.insert(id);
        else if (!cur.erase(id)) cur.insert(id);
    }
    return cur;
}

struct Rig {
    Fx f;
    Scene sc;
    LayerOrder order;
    EditScope scope;
    Viewport vp = view();
    explicit Rig(Lcg& g) : f(randomSong(g)), sc(Scene::build(f.c).value()), order(LayerOrder::fromScene(sc)) {
        scope = multiTrackScope(f.c, order, {f.A, f.B});
    }
    std::vector<const NoteItem*> editable() const {
        std::vector<const NoteItem*> v;
        for (const auto& t : sc.tracks())
            for (const auto& n : t.items)
                if (scope.contains(n.trackId) && !n.locked) v.push_back(&n);
        return v;
    }
    std::int64_t cx(const NoteItem& n) const { return vp.xOfTick(n.start) + 2; }
    std::int64_t cy(const NoteItem& n) const { return vp.yOfPitch(n.pitch) + 3; }
};

int lassoAndRange() {
    Lcg g{0x419};
    int gestures = 0, ranges = 0, nonEmpty = 0;
    while (gestures < 3200) {
        Rig r(g);
        RollGesture gest;
        gest.setScope(r.scope);
        for (int k = 0; k < 30; ++k) {
            // Random starting selection by IDs.
            std::vector<StableId> start;
            for (const NoteItem* n : r.editable())
                if (g.range(0, 2) == 0) start.push_back(n->noteId);
            gest.selectIds(r.sc, start, SelectMode::Replace);
            const std::int64_t x0 = g.range(0, 1999), y0 = g.range(0, 159);
            if (noteAt(r.sc, r.vp, x0, y0)) continue;  // lasso starts only on empty space
            const std::int64_t x1 = g.range(0, 1999), y1 = g.range(0, 159);
            const int mod = int(g.range(0, 2));  // 0 plain, 1 Shift, 2 Ctrl
            const bool alt = g.range(0, 3) == 0;
            const std::set<StableId> before = ids(gest.selection());
            gest.setSelectModifiers(mod == 1, alt);
            gest.press(r.sc, r.order, r.vp, x0, y0, mod == 2);
            CHECK(gest.marqueeActive() && gest.marqueeIsRange() == alt);
            const std::set<StableId> base = mod == 0 ? std::set<StableId>{} : before;
            CHECK(ids(gest.selection()) == base);  // plain press cleared; Shift/Ctrl kept it
            gest.move(r.sc, r.vp, (x0 + x1) / 2, (y0 + y1) / 2);
            gest.move(r.sc, r.vp, x1, y1);
            const GestureResult res = gest.release(r.sc, r.vp, x1, y1);
            CHECK(res.kind != Kind::Edit);
            const bool dragged = std::abs(x1 - x0) > RollGesture::kDragThresholdPx || std::abs(y1 - y0) > RollGesture::kDragThresholdPx;
            std::set<StableId> want = base;
            if (dragged) {
                const PixelRect rc{std::min(x0, x1), std::min(y0, y1), std::abs(x1 - x0) + 1, std::abs(y1 - y0) + 1};
                const std::set<StableId> picked =
                    alt ? oracleRange(r.sc, r.scope, r.vp.firstTickAtX(rc.x), r.vp.firstTickAtX(rc.x + rc.w))
                        : oracleRect(r.sc, r.scope, r.vp, rc);
                if (!picked.empty()) ++nonEmpty;
                want = combine(base, picked, mod == 0 ? SelectMode::Replace : mod == 1 ? SelectMode::Add : SelectMode::Toggle);
            }
            CHECK(ids(gest.selection()) == want);
            for (const auto& t : gest.selection()) CHECK(r.scope.contains(t.trackId));
            ++gestures;
            ranges += alt ? 1 : 0;
        }
    }
    CHECK(nonEmpty > 1000 && ranges > 500);
    std::printf("lasso/range gestures: %d (%d ranges, %d non-empty picks)\n", gestures, ranges, nonEmpty);
    return 0;
}

int clicks() {
    Lcg g{0xc11c};
    for (int i = 0; i < 300; ++i) {
        Rig r(g);
        const auto ed = r.editable();
        if (ed.size() < 3) continue;
        RollGesture gest;
        gest.setScope(r.scope);
        const NoteItem& a = *ed[0];
        const NoteItem& b = *ed[1];
        gest.press(r.sc, r.order, r.vp, r.cx(a), r.cy(a));
        gest.release(r.sc, r.vp, r.cx(a), r.cy(a));
        CHECK(ids(gest.selection()) == std::set<StableId>{a.noteId});
        gest.setSelectModifiers(true, false);  // Shift-click adds, no drag
        CHECK(gest.press(r.sc, r.order, r.vp, r.cx(b), r.cy(b)).kind == Kind::SelectionChanged);
        CHECK(!gest.pressed());
        gest.press(r.sc, r.order, r.vp, r.cx(b), r.cy(b));  // Shift again: still added (no toggle)
        CHECK((ids(gest.selection()) == std::set<StableId>{a.noteId, b.noteId}));
        gest.setSelectModifiers(false, false);
        gest.press(r.sc, r.order, r.vp, r.cx(a), r.cy(a), true);  // Ctrl toggles off
        gest.release(r.sc, r.vp, r.cx(a), r.cy(a));
        CHECK(ids(gest.selection()) == std::set<StableId>{b.noteId});
        // Plain click on empty space clears.
        std::int64_t ex = 0, ey = 0;
        do { ex = g.range(0, 1999); ey = g.range(0, 159); } while (noteAt(r.sc, r.vp, ex, ey));
        CHECK(gest.press(r.sc, r.order, r.vp, ex, ey).kind == Kind::SelectionChanged);
        CHECK(gest.release(r.sc, r.vp, ex, ey).kind == Kind::None);
        CHECK(gest.selection().empty());
        CHECK(gest.clearSelection().kind == Kind::None);
    }
    return 0;
}

int cursor() {
    Lcg g{0xc0c0};
    for (int i = 0; i < 200; ++i) {
        Rig r(g);
        // Order is (start, pitch, ID) over the scope's notes. MG-1564: with the locked ones, which are read and not selected.
        const std::vector<NoteTarget> order = cursorOrder(r.sc, r.scope);
        const auto selectedAt = [&](const NoteTarget& t) { return r.sc.findNote(t.noteId)->locked ? std::set<StableId>{} : std::set<StableId>{t.noteId}; };
        for (std::size_t k = 1; k < order.size(); ++k) {
            const NoteItem* p = r.sc.findNote(order[k - 1].noteId);
            const NoteItem* q = r.sc.findNote(order[k].noteId);
            CHECK(std::tie(p->start, p->pitch, p->noteId) < std::tie(q->start, q->pitch, q->noteId));
        }
        CHECK(scopeOrder(r.sc, r.scope).size() == r.editable().size());
        RollGesture gest;
        gest.setScope(r.scope);
        if (order.empty()) {
            CHECK(gest.stepCursor(r.sc, CursorStep::Next, false).kind == Kind::None);
            continue;
        }
        gest.stepCursor(r.sc, CursorStep::Next, false);
        CHECK(gest.cursor() == order.front().noteId);
        for (std::size_t k = 1; k < order.size(); ++k) {
            gest.stepCursor(r.sc, CursorStep::Next, false);
            CHECK(gest.cursor() == order[k].noteId);
            CHECK(ids(gest.selection()) == selectedAt(order[k]));  // replace
        }
        gest.stepCursor(r.sc, CursorStep::Next, false);  // at the end: stays
        CHECK(gest.cursor() == order.back().noteId);
        for (std::size_t k = order.size() - 1; k > 0; --k) {
            gest.stepCursor(r.sc, CursorStep::Prev, true);  // extend
            CHECK(gest.cursor() == order[k - 1].noteId);
        }
        CHECK(gest.selection().size() == r.editable().size());
        // Up/Down: result has a higher/lower pitch than the cursor note (or none exists).
        for (const auto& t : order) {
            const NoteItem* c = r.sc.findNote(t.noteId);
            const StableId up = stepCursor(r.sc, r.scope, t.noteId, CursorStep::Up);
            const StableId dn = stepCursor(r.sc, r.scope, t.noteId, CursorStep::Down);
            bool anyHigher = false, anyLower = false;
            for (const auto& o : order) {
                anyHigher |= r.sc.findNote(o.noteId)->pitch > c->pitch;
                anyLower |= r.sc.findNote(o.noteId)->pitch < c->pitch;
            }
            if (anyHigher) CHECK(r.sc.findNote(up)->pitch > c->pitch);
            else CHECK(up == t.noteId);
            if (anyLower) CHECK(r.sc.findNote(dn)->pitch < c->pitch);
            else CHECK(dn == t.noteId);
        }
    }
    // Chord rule: among notes sounding at the cursor's start, the next higher pitch wins over a nearer-start note.
    Composition c;
    Track& a = fxTrack(c, "A");
    a.notes = {fxNote(c, 0, 960, 60), fxNote(c, 0, 960, 67), fxNote(c, 480, 240, 64), fxNote(c, 30, 100, 62)};
    for (auto& t : c.tracks) t.sortEvents();
    const Scene sc = Scene::build(c).value();
    const EditScope sp = focusScope(c, LayerOrder::fromScene(sc));
    const StableId n60 = a.notes[0].id;
    CHECK(stepCursor(sc, sp, n60, CursorStep::Up) == a.notes[1].id);  // 67 sounds at tick 0
    CHECK(stepCursor(sc, sp, a.notes[1].id, CursorStep::Down) == n60);
    // A cursor whose note disappears (undo/delete) is dropped; the next Ctrl+Right starts from the first note.
    RollGesture cg;
    cg.setScope(sp);
    cg.stepCursor(sc, CursorStep::Next, false);
    const StableId firstId = cg.cursor();
    Composition c2 = c;
    std::erase_if(c2.tracks[0].notes, [&](const Note& n) { return n.id == firstId; });
    const Scene sc2 = Scene::build(c2).value();
    cg.syncSelection(sc2);
    CHECK(cg.cursor() == 0 && cg.selection().empty());
    cg.stepCursor(sc2, CursorStep::Next, false);
    CHECK(cg.cursor() == scopeOrder(sc2, focusScope(c2, LayerOrder::fromScene(sc2))).front().noteId);
    return 0;
}

// Keyboard-only rebuild of a target set (in a fresh gesture): Ctrl+Right, Ctrl+Shift+End (all), then walk back with
// Ctrl+Shift+Left (over locked notes too, MG-1564) toggling off (Ctrl+Space) the notes not in the target; Escape for an
// empty target.
std::set<StableId> keyboardBuild(const Rig& r, const std::set<StableId>& target) {
    RollGesture k;
    k.setScope(r.scope);
    const std::vector<NoteTarget> order = scopeOrder(r.sc, r.scope);
    if (target.empty() || order.empty()) {
        k.clearSelection();
        return ids(k.selection());
    }
    k.stepCursor(r.sc, CursorStep::Next, false);
    k.extendCursorTo(r.sc, false);  // all; cursor on the last
    for (std::size_t i = order.size(); i-- > 0;) {
        if (!target.count(order[i].noteId)) k.toggleCursor(r.sc);
        if (i > 0)
            do k.stepCursor(r.sc, CursorStep::Prev, true);
            while (k.cursor() != order[i - 1].noteId);
    }
    return ids(k.selection());
}

// Mouse-only rebuild: click empty space (clears), then Ctrl+click each target note.
std::set<StableId> mouseBuild(const Rig& r, const std::set<StableId>& target, Lcg& g) {
    RollGesture m;
    m.setScope(r.scope);
    std::int64_t ex = 0, ey = 0;
    do { ex = g.range(0, 1999); ey = g.range(0, 159); } while (noteAt(r.sc, r.vp, ex, ey));
    m.press(r.sc, r.order, r.vp, ex, ey);
    m.release(r.sc, r.vp, ex, ey);
    for (StableId id : target) {
        const NoteItem* n = r.sc.findNote(id);
        m.press(r.sc, r.order, r.vp, r.cx(*n), r.cy(*n), true);
        m.release(r.sc, r.vp, r.cx(*n), r.cy(*n));
    }
    return ids(m.selection());
}

int equivalence() {
    Lcg g{0xe9e9};
    int mouseToKey = 0, keyToMouse = 0;
    while (mouseToKey < 1100) {
        Rig r(g);
        const std::string json = toJson(r.f.c).dump();
        // Random mouse session: lassos, ranges, Shift/Ctrl clicks.
        RollGesture m;
        m.setScope(r.scope);
        const auto ed = r.editable();
        for (int s = 0; s < 5; ++s) {
            const int kind = int(g.range(0, 3));
            if (kind <= 1) {
                std::int64_t x0 = 0, y0 = 0;
                do { x0 = g.range(0, 1999); y0 = g.range(0, 159); } while (noteAt(r.sc, r.vp, x0, y0));
                m.setSelectModifiers(g.range(0, 1) == 1, kind == 1);
                m.press(r.sc, r.order, r.vp, x0, y0, g.range(0, 3) == 0);
                const std::int64_t x1 = g.range(0, 1999), y1 = g.range(0, 159);
                m.move(r.sc, r.vp, x1, y1);
                m.release(r.sc, r.vp, x1, y1);
            } else if (!ed.empty()) {
                const NoteItem& n = *ed[std::size_t(g.range(0, std::int64_t(ed.size()) - 1))];
                m.setSelectModifiers(kind == 2, false);
                m.press(r.sc, r.order, r.vp, r.cx(n), r.cy(n), kind == 3);
                m.release(r.sc, r.vp, r.cx(n), r.cy(n));
            }
        }
        m.setSelectModifiers(false, false);
        const std::set<StableId> mouseSet = ids(m.selection());
        if (keyboardBuild(r, mouseSet) != mouseSet) {
            std::fprintf(stderr, "keyboard cannot rebuild a mouse selection of %zu notes\n", mouseSet.size());
            return 1;
        }
        ++mouseToKey;
        // Random keyboard session, rebuilt with the mouse.
        RollGesture k;
        k.setScope(r.scope);
        for (int s = 0; s < 8; ++s) {
            switch (g.range(0, 6)) {
                case 0: k.stepCursor(r.sc, CursorStep::Next, g.range(0, 1) == 1); break;
                case 1: k.stepCursor(r.sc, CursorStep::Prev, g.range(0, 1) == 1); break;
                case 2: k.stepCursor(r.sc, CursorStep::Up, g.range(0, 1) == 1); break;
                case 3: k.stepCursor(r.sc, CursorStep::Down, g.range(0, 1) == 1); break;
                case 4: k.toggleCursor(r.sc); break;
                case 5: k.extendCursorTo(r.sc, g.range(0, 1) == 1); break;
                default: k.clearSelection(); break;
            }
        }
        const std::set<StableId> keySet = ids(k.selection());
        if (mouseBuild(r, keySet, g) != keySet) {
            std::fprintf(stderr, "mouse cannot rebuild a keyboard selection of %zu notes\n", keySet.size());
            return 1;
        }
        ++keyToMouse;
        CHECK(toJson(r.f.c).dump() == json);  // selection never changes the song
    }
    std::printf("equivalence: %d mouse->keyboard, %d keyboard->mouse\n", mouseToKey, keyToMouse);
    return 0;
}

int idsAndSummary() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");  // (fxTrack may reallocate the track vector: take references afterwards)
    Track& a = c.tracks[0];
    Track& b = c.tracks[1];
    a.notes = {fxNote(c, 0, 240, 60), fxNote(c, 240, 240, 62)};
    a.notes[1].locked = true;
    b.notes = {fxNote(c, 0, 240, 64)};
    const StableId a1 = a.notes[0].id, a2 = a.notes[1].id, b1 = b.notes[0].id;
    const Scene sc = Scene::build(c).value();
    const EditScope sp = focusScope(c, LayerOrder::fromScene(sc));  // A only
    const IdSelection r = resolveIds(sc, sp, {b1, a1, 999999, a2, a1});
    CHECK(ids(r.selected) == std::set<StableId>{a1});
    CHECK(r.rejected.size() == 3);
    CHECK((r.rejected[0] == IdRejection{b1, "out_of_scope"}));
    CHECK((r.rejected[1] == IdRejection{999999, "missing"}));
    CHECK((r.rejected[2] == IdRejection{a2, "locked"}));
    RollGesture gst;
    gst.setScope(sp);
    IdSelection rep;
    CHECK(gst.selectIds(sc, {a1, b1}, SelectMode::Replace, &rep).kind == Kind::SelectionChanged);
    CHECK(rep.rejected.size() == 1 && ids(gst.selection()) == std::set<StableId>{a1});
    CHECK(selectionSummary({}).text == "No notes selected");
    CHECK(selectionSummary({{a1, a.id}}).text == "1 note selected in 1 track: " + std::to_string(a1));
    std::vector<NoteTarget> many;
    for (StableId i = 1; i <= 9; ++i) many.push_back({i, i % 2 ? StableId(100) : StableId(200)});
    const SelectionSummary s9 = selectionSummary(many);
    CHECK(s9.notes == 9 && s9.tracks == 2 && s9.text == "9 notes selected in 2 tracks");
    many.pop_back();
    CHECK(selectionSummary(many).text == "8 notes selected in 2 tracks: 1, 2, 3, 4, 5, 6, 7, 8");
    // Shared selection notes.
    tl::SharedSelection shared;
    int calls = 0;
    shared.subscribe([&](const tl::SharedSelection&) { ++calls; });
    CHECK(shared.setNotes({5, 3, 5, 9}));
    CHECK((shared.notes() == std::vector<StableId>{3, 5, 9}) && calls == 1);
    CHECK(!shared.setNotes({9, 3, 5}) && calls == 1);  // equal set: silent no-op
    CHECK(shared.clearNotes() && shared.notes().empty() && calls == 2);
    CHECK(!shared.clearNotes() && calls == 2);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_selection_check) {
    if (idsAndSummary() != 0) return 1;
    if (clicks() != 0) return 1;
    if (cursor() != 0) return 1;
    if (lassoAndRange() != 0) return 1;
    if (equivalence() != 0) return 1;
    std::printf("pianoroll_selection_check: OK\n");
    return 0;
}
