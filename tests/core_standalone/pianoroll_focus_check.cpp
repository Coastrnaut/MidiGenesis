// Qt-free layered piano roll focus-mode check (MG-413): links only mg_core and runs in every preset incl. core-only.
// Acceptance: click/drag/delete cannot modify inactive tracks. Focus scope rules, gestures on active, context and
// locked notes, one edit per gesture (preview only while moving), clamping, cancel, delete, validation refusals with
// typed codes (song unchanged), and a randomized driver of >= 2,000 gestures over random songs and layer settings that
// applies every produced edit and requires all inactive tracks to stay identical.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/gesture.h"
#include "midigenesis/pianoroll/scene.h"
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

const Note* noteById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

std::int64_t rowY(const Viewport& vp, int pitch) { return vp.yOfPitch(pitch) + 3; }

int checkScope() {
    MultiTrack f = multiTrack();
    LayerOrder o = multiTrackOrder(f);
    EditScope s = focusScope(f.song, o);
    CHECK(s.mode == EditMode::Focus && s.tracks == std::vector<StableId>{f.b} && s.excluded.empty());
    CHECK(s.token() == "focus:" + std::to_string(f.b) && s.contains(f.b) && !s.contains(f.a));
    LayerOrder none = o;
    none.active = 0;
    s = focusScope(f.song, none);
    CHECK(s.empty() && s.excluded.size() == 1 && s.excluded[0].reason == "no_active" && s.token() == "focus:");
    LayerOrder hidden = o;
    hidden.layers[1].visible = false;
    CHECK(focusScope(f.song, hidden).excluded.at(0).reason == "hidden");
    LayerOrder ro = o;
    ro.layers[1].editable = false;
    CHECK(focusScope(f.song, ro).excluded.at(0).reason == "not_editable");
    Composition locked = f.song;
    locked.tracks[1].locked = true;
    CHECK(focusScope(locked, o).excluded.at(0).reason == "track_locked");
    LayerOrder unknown = o;
    unknown.active = 9999;
    CHECK(focusScope(f.song, unknown).excluded.at(0).reason == "unknown_track");
    std::puts("scope: OK");
    return 0;
}

int checkGestures() {
    MultiTrack f = multiTrack();
    auto sr = Scene::build(f.song);
    CHECK(sr.ok());
    const Scene& sc = sr.value();
    const LayerOrder o = multiTrackOrder(f);
    const Viewport vp = multiTrackView();
    const EditScope scope = focusScope(f.song, o);
    const StableId n7 = f.song.tracks[1].notes[0].id;  // B: 240..720 at 60 -> x 30..89
    const StableId n8 = f.song.tracks[1].notes[1].id;  // B: 0..960 at 64
    RollGesture g;
    g.setScope(scope);

    // Click on an active note selects it; release without movement produces no edit.
    GestureResult r = g.press(sc, o, vp, 80, rowY(vp, 60));
    CHECK(r.kind == Kind::SelectionChanged && g.selectedIds() == std::vector<StableId>{n7});
    CHECK(g.release(sc, vp, 80, rowY(vp, 60)).kind == Kind::None);

    // Context note (A at x 0..59 on pitch 60, B starts at x 30): refused, selection unchanged.
    r = g.press(sc, o, vp, 20, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.ghost_not_editable");
    CHECK(r.message.find("track " + std::to_string(f.a)) != std::string::npos);
    CHECK(g.selectedIds() == std::vector<StableId>{n7} && !g.pressed());
    CHECK(g.release(sc, vp, 20, rowY(vp, 60)).kind == Kind::None);

    // Drag body with 50 moves: preview only, one Move edit on release.
    CHECK(g.press(sc, o, vp, 80, rowY(vp, 60)).kind != Kind::Refused);
    for (int i = 1; i <= 50; ++i) g.move(sc, vp, 80 + i * 8 / 50, rowY(vp, 60) - i * 16 / 50);
    CHECK(g.dragging() && g.preview().active && g.preview().deltaTick == 64 && g.preview().deltaPitch == 2);
    CHECK(previewRects(sc, vp, g.preview()).size() == 1);
    r = g.release(sc, vp, 88, rowY(vp, 60) - 16);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Move && r.edit.deltaTick == 64 && r.edit.deltaPitch == 2);
    CHECK((r.edit.targets == std::vector<NoteTarget>{{n7, f.b}} && r.edit.scopeToken == scope.token()));
    CHECK(r.edit.label() == "Move 1 note in 1 track");
    CHECK(!g.dragging() && !g.preview().active);
    Composition song = f.song;
    CHECK(applyEdit(song, r.edit, scope).ok());
    CHECK(noteById(song, n7)->start == 304 && noteById(song, n7)->pitch == 62);
    CHECK(song.tracks[0] == f.song.tracks[0] && song.tracks[2] == f.song.tracks[2] && song.tracks[3] == f.song.tracks[3]);

    // Resize from the right end (x 86..89 is the handle).
    CHECK(g.press(sc, o, vp, 88, rowY(vp, 60)).kind != Kind::Refused);
    g.move(sc, vp, 104, rowY(vp, 60));
    r = g.release(sc, vp, 104, rowY(vp, 60));
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Resize && r.edit.deltaDuration == 128);

    // Clamping: drag B's n8 (start 0, pitch 64) far left and up: tick delta clamps to 0 (no-op) ...
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 64)).kind != Kind::Refused);
    g.move(sc, vp, -200, rowY(vp, 64));
    CHECK(g.preview().deltaTick == 0);
    CHECK(g.release(sc, vp, -200, rowY(vp, 64)).kind == Kind::None);
    // ... and pitch clamps at 127; resize cannot go below one tick.
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 64)).kind != Kind::Refused);
    g.move(sc, vp, 10, -2000);
    CHECK(g.preview().deltaPitch == 127 - 64);
    g.cancel();
    CHECK(!g.pressed() && !g.preview().active);
    CHECK(g.release(sc, vp, 10, -2000).kind == Kind::None);  // cancelled: nothing
    CHECK(g.press(sc, o, vp, 88, rowY(vp, 60)).kind != Kind::Refused);
    g.move(sc, vp, -500, rowY(vp, 60));
    CHECK(g.preview().kind == EditKind::Resize && 480 + g.preview().deltaDuration == 1);

    // Additive click toggles; empty click clears; delete.
    g.cancel();
    CHECK(g.press(sc, o, vp, 80, rowY(vp, 60)).kind != Kind::Refused);
    g.release(sc, vp, 80, rowY(vp, 60));
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 64), true).kind == Kind::SelectionChanged);
    g.release(sc, vp, 10, rowY(vp, 64));
    CHECK((g.selectedIds() == std::vector<StableId>{n7, n8}));
    // Dragging one of several selected notes moves the whole selection.
    CHECK(g.press(sc, o, vp, 80, rowY(vp, 60)).kind != Kind::Refused);
    g.move(sc, vp, 96, rowY(vp, 60));
    r = g.release(sc, vp, 96, rowY(vp, 60));
    CHECK(r.kind == Kind::Edit && r.edit.targets.size() == 2 && r.edit.label() == "Move 2 notes in 1 track");
    r = g.deleteSelection();
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Delete && r.edit.targets.size() == 2);
    song = f.song;
    CHECK(applyEdit(song, r.edit, scope).ok() && song.tracks[1].notes.size() == 1);
    CHECK(song.tracks[0] == f.song.tracks[0] && song.tracks[2] == f.song.tracks[2]);
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 64), true).kind == Kind::SelectionChanged);  // toggle n8 off
    g.release(sc, vp, 10, rowY(vp, 64));
    CHECK(g.selectedIds() == std::vector<StableId>{n7});
    CHECK(g.press(sc, o, vp, 250, rowY(vp, 60)).kind == Kind::SelectionChanged && g.selection().empty());  // empty space
    g.release(sc, vp, 250, rowY(vp, 60));
    r = g.deleteSelection();
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.empty_selection");

    // No scope: refused with the reason.
    RollGesture none;
    LayerOrder noActive = o;
    noActive.active = 0;
    none.setScope(focusScope(f.song, noActive));
    r = none.press(sc, noActive, vp, 80, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.no_edit_scope" && r.message.find("no_active") != std::string::npos);

    // MG-5334: the active track is locked: the lock is the reason, with its own code (it gives the step that unlocks it).
    Composition tl = f.song;
    tl.tracks[1].locked = true;
    auto ts = Scene::build(tl);
    CHECK(ts.ok());
    RollGesture gt;
    gt.setScope(focusScope(tl, o));
    r = gt.press(ts.value(), o, vp, 80, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.track_locked" && !gt.pressed());
    CHECK(r.message == "Nothing can be edited here: track " + std::to_string(f.b) + " is locked.");
    // The keys too: nothing can be selected in a locked track, so "Nothing is selected" would send the person the wrong way.
    for (const GestureResult& key : {gt.deleteSelection(), gt.nudge(ts.value(), 0, 1), gt.nudgeGrid(ts.value(), 1), gt.changeVelocity(ts.value(), 8),
                                     gt.resizeEdge(ts.value(), RollGesture::Edge::End, 1)})
        CHECK(key.kind == Kind::Refused && key.code == "pianoroll.track_locked" && key.message == r.message);
    CHECK(none.deleteSelection().code == "pianoroll.empty_selection");  // no lock: as before

    // Locked note in the active track: refused, never dragged.
    Composition lk = f.song;
    lk.tracks[1].notes[0].locked = true;
    auto ls = Scene::build(lk);
    CHECK(ls.ok());
    RollGesture gl;
    gl.setScope(focusScope(lk, o));
    r = gl.press(ls.value(), o, vp, 80, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.note_locked" && !gl.pressed());
    std::puts("gestures: OK");
    return 0;
}

int checkValidation() {
    MultiTrack f = multiTrack();
    const LayerOrder o = multiTrackOrder(f);
    const EditScope scope = focusScope(f.song, o);
    const StableId n7 = f.song.tracks[1].notes[0].id, na = f.song.tracks[0].notes[0].id;
    auto refused = [&](const Composition& song, const NoteEdit& e, const EditScope& s, const char* code) {
        Composition copy = song;
        const std::string before = toJson(copy).dump();
        Status st = applyEdit(copy, e, s);
        if (st.ok() || st.error().code != code || toJson(copy).dump() != before) {
            std::fprintf(stderr, "expected %s, got %s\n", code, st.ok() ? "ok" : st.error().code.c_str());
            return false;
        }
        return true;
    };
    NoteEdit e;
    e.kind = EditKind::Move;
    e.deltaTick = 10;
    e.scopeToken = scope.token();
    CHECK(refused(f.song, e, scope, "pianoroll.edit_empty"));
    e.targets = {{n7, f.b}, {n7, f.b}};
    CHECK(refused(f.song, e, scope, "pianoroll.edit_duplicate_target"));
    e.targets = {{n7, f.b}};
    NoteEdit noop = e;
    noop.deltaTick = 0;
    CHECK(refused(f.song, noop, scope, "pianoroll.edit_noop"));
    NoteEdit stale = e;
    stale.scopeToken = "focus:" + std::to_string(f.a);
    CHECK(refused(f.song, stale, scope, "pianoroll.scope_changed"));
    NoteEdit ctx = e;
    ctx.targets = {{na, f.a}};
    CHECK(refused(f.song, ctx, scope, "pianoroll.out_of_scope"));
    NoteEdit lie = e;
    lie.targets = {{na, f.b}};  // claims A's note is in B
    CHECK(refused(f.song, lie, scope, "pianoroll.note_track_mismatch"));
    NoteEdit gone = e;
    gone.targets = {{999999, f.b}};
    CHECK(refused(f.song, gone, scope, "pianoroll.note_missing"));
    Composition tl = f.song;
    tl.tracks[1].locked = true;
    CHECK(refused(tl, e, scope, "pianoroll.track_locked"));
    // MG-5334: also when the scope was made with the lock on, so that the locked track isn't in it.
    const EditScope lockedScope = focusScope(tl, o);
    NoteEdit direct = e;
    direct.scopeToken = lockedScope.token();
    CHECK(refused(tl, direct, lockedScope, "pianoroll.track_locked"));
    Composition al = f.song;
    al.tracks[0].locked = true;
    CHECK(refused(al, ctx, scope, "pianoroll.track_locked"));  // locked and not the active track
    Composition nl = f.song;
    nl.tracks[1].notes[0].locked = true;
    CHECK(refused(nl, e, scope, "pianoroll.note_locked"));
    NoteEdit far = e;
    far.deltaTick = -100000;
    CHECK(refused(f.song, far, scope, "pianoroll.edit_out_of_range"));
    NoteEdit vel = e;
    vel.kind = EditKind::Velocity;
    vel.deltaVelocity = 100;
    CHECK(refused(f.song, vel, scope, "pianoroll.edit_out_of_range"));
    vel.deltaVelocity = 5;
    Composition ok = f.song;
    CHECK(applyEdit(ok, vel, scope).ok() && noteById(ok, n7)->velocity == 95);
    CHECK(ok.tracks[0] == f.song.tracks[0] && ok.tracks[2] == f.song.tracks[2]);
    std::puts("validation: OK");
    return 0;
}

int checkRandomGestures() {
    Lcg g{413};
    long gestures = 0, edits = 0, refusedCtx = 0;
    for (int round = 0; round < 40; ++round) {
        Composition c;
        const int tracks = int(g.range(2, 5));
        for (int t = 0; t < tracks; ++t) fxTrack(c, "T" + std::to_string(t)).locked = g.range(0, 7) == 0;
        for (int i = 0; i < 150; ++i) {
            Note n = fxNote(c, g.range(0, 2 * 1920), g.range(60, 700), int(g.range(58, 70)));
            n.locked = g.range(0, 11) == 0;
            c.tracks[std::size_t(g.range(0, tracks - 1))].notes.push_back(n);
        }
        for (auto& t : c.tracks) t.sortEvents();
        LayerOrder o;
        for (const auto& t : c.tracks) o.layers.push_back({t.id, g.range(0, 5) != 0, g.range(0, 5) != 0});
        o.active = g.range(0, 6) == 0 ? 0 : c.tracks[std::size_t(g.range(0, tracks - 1))].id;
        Viewport vp;
        vp.width = 240;
        vp.height = 104;
        vp.zoom = {1, 8};
        vp.scrollY = (127 - 71) * vp.rowHeight;
        RollGesture gest;
        for (int k = 0; k < 60; ++k, ++gestures) {
            auto sr = Scene::build(c);
            CHECK(sr.ok());
            const Scene& sc = sr.value();
            const EditScope scope = focusScope(c, o);
            if (gest.scope().token() != scope.token() || gest.scope().excluded != scope.excluded) gest.setScope(scope);
            gest.syncSelection(sc);
            const Composition before = c;
            const std::int64_t x = g.range(0, vp.width - 1), y = g.range(0, vp.height - 1);
            GestureResult r;
            switch (g.range(0, 5)) {
                case 0: r = gest.press(sc, o, vp, x, y); if (r.kind != Kind::Refused) { GestureResult rr = gest.release(sc, vp, x, y); if (rr.kind == Kind::Edit) r = rr; } break;
                case 1: r = gest.press(sc, o, vp, x, y, true); gest.release(sc, vp, x, y); break;
                case 2: case 3: {
                    r = gest.press(sc, o, vp, x, y);
                    if (r.kind == Kind::Ambiguous) {  // MG-415: overlapping active notes - choose one, then press again
                        gest.cyclePick(int(g.range(0, 3)));
                        gest.acceptPick(sc);
                        r = gest.press(sc, o, vp, x, y);
                    }
                    if (r.kind == Kind::Refused) break;
                    std::int64_t mx = x, my = y;
                    for (int m = 0; m < 5; ++m) { mx += g.range(-20, 20); my += g.range(-12, 12); gest.move(sc, vp, mx, my); }
                    r = gest.release(sc, vp, mx, my);
                    break;
                }
                case 4: r = gest.deleteSelection(); break;
                default: r = gest.press(sc, o, vp, x, y); gest.move(sc, vp, x + 30, y); gest.cancel(); r = gest.release(sc, vp, x + 30, y); CHECK(r.kind == Kind::None); break;
            }
            if (r.code == "pianoroll.ghost_not_editable") ++refusedCtx;
            for (const auto& t : gest.selection()) CHECK(scope.contains(t.trackId));  // context never selected
            if (r.kind == Kind::Edit) {
                Status st = applyEdit(c, r.edit, focusScope(c, o));
                if (st.ok()) ++edits;
                else CHECK(st.error().code == "pianoroll.note_locked" || st.error().code == "pianoroll.edit_noop");
            }
            for (std::size_t t = 0; t < c.tracks.size(); ++t)
                if (!scope.contains(c.tracks[t].id)) CHECK(c.tracks[t] == before.tracks[t]);  // inactive untouched
        }
    }
    CHECK(gestures >= 2000 && edits > 100 && refusedCtx > 20);
    std::printf("random gestures: OK (%ld gestures, %ld applied edits, %ld context refusals, inactive tracks unchanged)\n",
                gestures, edits, refusedCtx);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_focus_check) {
    if (checkScope() || checkGestures() || checkValidation() || checkRandomGestures()) return 1;
    std::puts("pianoroll_focus_check: OK");
    return 0;
}
