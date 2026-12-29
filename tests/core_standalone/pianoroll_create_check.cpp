// Qt-free layered piano roll note-creation check (MG-420): links only mg_core; runs in every preset.
// Acceptance: no creation on locked tracks; one durable edit on gesture completion.
// - Create edit validation (scope token, missing/out-of-scope/locked track, ranges) and application (new stable IDs,
//   canonical order, label, exact undo through the core UndoHistory);
// - draw gesture: snapped start and grid-length default, unsnapped start and one-beat default, drag lengthens (never
//   below the default), cancel / leaving the pitch range -> no edit, a press on an editable note keeps select-tool
//   behaviour, default velocity (100, then last selected or drawn), createAtCursor;
// - randomized >= 2,000 draw gestures with random track locks, hidden / non-editable layers, focus and multi-track
//   scopes and a lock applied between press and apply: every completed gesture yields exactly one Create of one note,
//   cancelled gestures none, and no note is ever added to a locked, hidden or context track.
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/gesture.h"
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

Viewport view() {
    Viewport vp;
    vp.width = 1000;
    vp.height = 160;
    vp.rowHeight = 8;
    vp.zoom = {1, 4};  // 4 ticks per pixel
    vp.scrollY = (127 - 76) * 8;
    return vp;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

int editPath() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");
    c.tracks[0].notes = {fxNote(c, 960, 240, 60)};
    const StableId A = c.tracks[0].id, B = c.tracks[1].id;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));  // A
    NoteEdit e;
    e.kind = EditKind::Create;
    e.scopeToken = scope.token();
    e.creations = {{A, 0, 120, 62, 90}};
    CHECK(e.label() == "Create 1 note in 1 track");
    const std::string before = toJson(c).dump();
    UndoHistory h;
    Composition w = c;
    h.push(w, "start");
    CHECK(applyEdit(w, e, scope).ok());
    h.push(w, e.label());
    CHECK(w.tracks[0].notes.size() == 2);
    CHECK(w.tracks[0].notes[0].start == 0 && w.tracks[0].notes[0].pitch == 62 && w.tracks[0].notes[0].velocity == 90);  // canonical order
    CHECK(w.tracks[0].notes[0].id > c.tracks[0].notes[0].id);  // new stable ID
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    auto refused = [&](NoteEdit x, const char* code) {
        Composition t = c;
        Status s = applyEdit(t, x, scope);
        return !s.ok() && s.error().code == code && toJson(t).dump() == before;
    };
    NoteEdit x = e;
    x.creations[0].trackId = B;
    CHECK(refused(x, "pianoroll.out_of_scope"));
    x.creations[0].trackId = 999999;
    CHECK(refused(x, "pianoroll.track_missing"));
    x = e;
    x.creations[0].duration = 0;
    CHECK(refused(x, "pianoroll.create_out_of_range"));
    x = e;
    x.creations[0].pitch = 128;
    CHECK(refused(x, "pianoroll.create_out_of_range"));
    x = e;
    x.creations[0].velocity = 0;
    CHECK(refused(x, "pianoroll.create_out_of_range"));
    x = e;
    x.creations.clear();
    CHECK(refused(x, "pianoroll.edit_empty"));
    x = e;
    x.scopeToken = "focus:0";
    CHECK(refused(x, "pianoroll.scope_changed"));
    // Lock applied after the gesture was made: refused at apply.
    Composition locked = c;
    locked.tracks[0].locked = true;
    const std::string lockedBefore = toJson(locked).dump();
    Status s = applyEdit(locked, e, scope);
    CHECK(!s.ok() && s.error().code == "pianoroll.track_locked" && toJson(locked).dump() == lockedBefore);
    // MG-5334: the scope was made with the lock on, so it is empty: the lock is still the reason.
    EditScope none;
    none.mode = scope.mode;
    NoteEdit direct = e;
    direct.scopeToken = none.token();
    s = applyEdit(locked, direct, none);
    CHECK(!s.ok() && s.error().code == "pianoroll.track_locked" && toJson(locked).dump() == lockedBefore);
    return 0;
}

int drawBasics() {
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 960, 240, 64)};
    c.tracks[0].notes[0].velocity = 70;
    const StableId A = c.tracks[0].id;
    const Scene sc = Scene::build(c).value();
    const LayerOrder order = LayerOrder::fromScene(sc);
    const Viewport vp = view();
    RollGesture g;
    g.setScope(focusScope(c, order));
    g.setActiveTrack(A);
    g.setSnap({true, noteDivision(16)}, &c.timeMap);
    g.setTool(RollTool::Draw);
    CHECK(g.defaultVelocity() == 100);
    const std::int64_t y62 = vp.yOfPitch(62) + 3;
    // Click at tick 530 (x = 132): start 480, length 120.
    GestureResult p = g.press(sc, order, vp, 132, y62);
    CHECK(p.kind != Kind::Refused && g.drawing());
    CHECK(g.drawPreview().active && g.drawPreview().start == 480 && g.drawPreview().duration == 120 && g.drawPreview().pitch == 62);
    GestureResult r = g.release(sc, vp, 132, y62);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Create && r.edit.creations.size() == 1);
    CHECK((r.edit.creations[0] == NewNote{A, 480, 120, 62, 100}));
    // Drag right lengthens to the grid; a short drag keeps the default.
    g.press(sc, order, vp, 132, y62);
    g.move(sc, vp, 300, y62);   // tick 1200 -> snapped 1200
    g.move(sc, vp, 250, y62);   // preview only; the release decides
    r = g.release(sc, vp, 320, y62);  // tick 1280 -> 1320? nearest 1/16 of 1280 = 1320 (1280-1200=80 > 1320-1280=40)
    CHECK(r.kind == Kind::Edit && r.edit.creations[0].start == 480 && r.edit.creations[0].start + r.edit.creations[0].duration == 1320);
    g.press(sc, order, vp, 132, y62);
    r = g.release(sc, vp, 100, y62);  // dragged left: never below the default
    CHECK(r.kind == Kind::Edit && r.edit.creations[0].duration == 120);
    // Cancel and leaving the pitch range: no edit.
    g.press(sc, order, vp, 132, y62);
    g.cancel();
    CHECK(g.release(sc, vp, 132, y62).kind == Kind::None);
    g.press(sc, order, vp, 132, y62);
    g.move(sc, vp, 140, -2000);  // far above pitch 127
    CHECK(!g.drawing());
    CHECK(g.release(sc, vp, 140, y62).kind == Kind::None);
    // Snap off: raw start, one beat.
    g.setSnap({false, noteDivision(16)}, &c.timeMap);
    g.press(sc, order, vp, 132, y62);
    r = g.release(sc, vp, 132, y62);
    CHECK(r.kind == Kind::Edit && r.edit.creations[0].start == 528 && r.edit.creations[0].duration == 480);
    // A press on an editable note keeps select behaviour (and makes its velocity the default).
    g.setSnap({true, noteDivision(16)}, &c.timeMap);
    const std::int64_t xn = vp.xOfTick(960) + 2, yn = vp.yOfPitch(64) + 3;
    p = g.press(sc, order, vp, xn, yn);
    CHECK(!g.drawing() && p.kind == Kind::SelectionChanged);
    g.release(sc, vp, xn, yn);
    CHECK(g.defaultVelocity() == 70);
    g.press(sc, order, vp, 132, y62);
    r = g.release(sc, vp, 132, y62);
    CHECK(r.edit.creations[0].velocity == 70);
    // Keyboard: Ctrl+Enter at the cursor (the selected note): next grid position after it, at its pitch.
    g.stepCursor(sc, CursorStep::Next, false);
    r = g.createAtCursor(sc, vp);
    CHECK(r.kind == Kind::Edit && r.edit.creations.size() == 1);
    CHECK(r.edit.creations[0].start == 1080 && r.edit.creations[0].pitch == 64 && r.edit.creations[0].duration == 120);
    // End of the tick domain: shortened, never zero.
    Viewport far = vp;
    far.scrollX = far.absX(kMaxTick) - 10;
    g.press(sc, order, far, 9, y62);
    r = g.release(sc, far, 9, y62);
    CHECK(r.kind == Kind::Edit && r.edit.creations[0].duration >= 1 &&
          r.edit.creations[0].start + r.edit.creations[0].duration <= kMaxTick);
    return 0;
}

int cursorlessAndRefusals() {
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 960, 240, 64)};
    const StableId A = c.tracks[0].id;
    const Scene sc = Scene::build(c).value();
    LayerOrder order = LayerOrder::fromScene(sc);
    Viewport vp = view();
    vp.scrollX = 77;  // left edge at tick 308
    RollGesture g;
    g.setScope(focusScope(c, order));
    g.setActiveTrack(A);
    g.setSnap({true, noteDivision(16)}, &c.timeMap);
    GestureResult r = g.createAtCursor(sc, vp);  // no cursor: first 1/16 position at or after tick 308, middle C
    CHECK(r.kind == Kind::Edit && r.edit.creations.size() == 1);
    CHECK(r.edit.creations[0].start == 360 && r.edit.creations[0].pitch == 60 && r.edit.creations[0].duration == 120);
    // Locked active track: Ctrl+Enter and drawing are refused.
    Composition locked = c;
    locked.tracks[0].locked = true;
    RollGesture lg;
    lg.setScope(focusScope(locked, order));
    lg.setActiveTrack(A);
    lg.setTool(RollTool::Draw);
    r = lg.createAtCursor(sc, vp);
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.track_locked");
    // Hidden / non-editable active track: refused with no_edit_scope naming the reason.
    for (int k = 0; k < 2; ++k) {
        LayerOrder o2 = order;
        if (k == 0) o2.layers[0].visible = false;
        else o2.layers[0].editable = false;
        RollGesture hg;
        hg.setScope(focusScope(c, o2));
        hg.setActiveTrack(A);
        hg.setTool(RollTool::Draw);
        r = hg.press(sc, o2, vp, 200, vp.yOfPitch(70) + 3);
        CHECK(r.kind == Kind::Refused && r.code == "pianoroll.no_edit_scope" && !hg.drawing());
        CHECK(r.message.find(k == 0 ? "hidden" : "not_editable") != std::string::npos);
    }
    return 0;
}

int lockedAndRandom() {
    Lcg rng{0x420};
    int completed = 0, cancelled = 0, refused = 0, raceRefused = 0, applied = 0;
    while (completed + cancelled + refused < 3200) {
        Composition c;
        for (const char* n : {"A", "B", "C"}) fxTrack(c, n);
        for (auto& t : c.tracks) {
            t.locked = rng.range(0, 3) == 0;
            t.notes = {fxNote(c, Tick(rng.range(0, 20)) * 480, 240, int(rng.range(60, 72)))};
        }
        const StableId active = c.tracks[std::size_t(rng.range(0, 2))].id;
        const Scene sc = Scene::build(c).value();
        LayerOrder order = LayerOrder::fromScene(sc);
        order.active = active;
        for (auto& l : order.layers) {
            if (l.trackId == active && rng.range(0, 5) == 0) l.visible = false;
            if (l.trackId == active && rng.range(0, 6) == 0) l.editable = false;
        }
        const bool multi = rng.range(0, 2) == 0;
        const EditScope scope = multi ? multiTrackScope(c, order, {c.tracks[0].id, c.tracks[1].id, c.tracks[2].id}) : focusScope(c, order);
        RollGesture g;
        g.setScope(scope);
        g.setActiveTrack(active);
        g.setSnap({rng.range(0, 1) == 1, noteDivision(int(1) << rng.range(2, 5))}, &c.timeMap);
        g.setTool(RollTool::Draw);
        const Viewport vp = view();
        for (int k = 0; k < 8; ++k) {
            const std::int64_t x = rng.range(0, 999), y = rng.range(0, 159);
            const GestureResult p = g.press(sc, order, vp, x, y);
            if (!g.drawing()) {
                if (p.kind == Kind::Refused) {
                    ++refused;
                    CHECK(!scope.contains(active) || p.code == "pianoroll.create_out_of_range");
                    if (!scope.contains(active)) {
                        // The reason names the active track's exclusion (locked -> pianoroll.track_locked).
                        for (const auto& ex : scope.excluded)
                            if (ex.trackId == active && ex.reason == "track_locked") CHECK(p.code == "pianoroll.track_locked");
                    }
                }
                g.release(sc, vp, x, y);
                continue;
            }
            CHECK(scope.contains(active));  // drawing only starts in an editable active track
            const bool cancel = rng.range(0, 4) == 0;
            for (int m = 0; m < 20; ++m) g.move(sc, vp, x + rng.range(-50, 200), y);
            if (cancel) g.cancel();
            const GestureResult r = g.release(sc, vp, x + rng.range(0, 100), y);
            if (cancel) {
                CHECK(r.kind == Kind::None);
                ++cancelled;
                continue;
            }
            CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Create && r.edit.creations.size() == 1);
            CHECK(r.edit.creations[0].trackId == active);
            ++completed;
            // Apply; sometimes the track gets locked in between (race): refused, song unchanged.
            Composition w = c;
            const bool race = rng.range(0, 5) == 0;
            if (race)
                for (auto& t : w.tracks)
                    if (t.id == active) t.locked = true;
            const std::size_t before = noteCount(w);
            const Status s = applyEdit(w, r.edit, scope);
            if (race) {
                CHECK(!s.ok() && s.error().code == "pianoroll.track_locked" && noteCount(w) == before);
                ++raceRefused;
            } else {
                CHECK(s.ok() && noteCount(w) == before + 1);
                ++applied;
            }
            // Invariant: notes are added only to the active, unlocked, visible, editable track.
            for (std::size_t ti = 0; ti < w.tracks.size(); ++ti) {
                const Track& t = w.tracks[ti];
                if (t.notes.size() != c.tracks[ti].notes.size()) {
                    CHECK(t.id == active && !t.locked && scope.contains(t.id));
                }
            }
        }
    }
    std::printf("draw gestures: %d completed, %d cancelled, %d refused; applies: %d ok, %d refused by a lock race\n",
                completed, cancelled, refused, applied, raceRefused);
    CHECK(completed >= 1000 && cancelled >= 100 && refused >= 100 && raceRefused >= 50);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_create_check) {
    if (editPath() != 0) return 1;
    if (drawBasics() != 0) return 1;
    if (cursorlessAndRefusals() != 0) return 1;
    if (lockedAndRandom() != 0) return 1;
    std::printf("pianoroll_create_check: OK\n");
    return 0;
}
