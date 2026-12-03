// Qt-free layered piano roll overlap-selection check (MG-415): links only mg_core; runs in every preset.
// Acceptance: no ambiguous edit; keyboard accessible selection. Exact and partial overlaps within and across tracks:
// a press on two or more editable unselected candidates opens a pick list (front-most first) and cannot edit;
// cycling wraps; accept/pickNote select exactly the chosen note (toggle for additive); a selected candidate bypasses
// the list; context/locked overlaps are not ambiguous; stale picks are refused; the list closes on scope or song
// changes. Randomized >= 2,000 gestures on songs with forced duplicates: no press ever guesses, and every edit's targets
// equal the explicit selection.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <set>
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

struct Fx {
    Composition c;
    StableId A = 0, B = 0, a1 = 0, a2 = 0, a3 = 0, a4 = 0, b1 = 0, b2 = 0;
};

Fx fixture() {
    Fx f;
    Track& a = fxTrack(f.c, "A");
    f.A = a.id;
    a.notes = {fxNote(f.c, 0, 480, 60), fxNote(f.c, 0, 480, 60), fxNote(f.c, 240, 480, 60), fxNote(f.c, 960, 480, 62)};
    f.a1 = a.notes[0].id; f.a2 = a.notes[1].id; f.a3 = a.notes[2].id; f.a4 = a.notes[3].id;
    Track& b = fxTrack(f.c, "B");
    f.B = b.id;
    b.notes = {fxNote(f.c, 0, 480, 60), fxNote(f.c, 960, 480, 62)};
    b.notes[1].locked = true;
    f.b1 = b.notes[0].id; f.b2 = b.notes[1].id;
    return f;
}

std::int64_t rowY(const Viewport& vp, int pitch) { return vp.yOfPitch(pitch) + 3; }

std::vector<StableId> ids(const std::vector<PickEntry>& p) {
    std::vector<StableId> v;
    for (const auto& e : p) v.push_back(e.noteId);
    return v;
}

int checkTexts() {
    CHECK(pitchName(60) == "C4" && pitchName(61) == "C#4" && pitchName(0) == "C-1" && pitchName(127) == "G9");
    CHECK(pitchName(69) == "A4" && pitchName(59) == "B3");
    NoteItem n;
    n.noteId = 3;
    n.trackId = 1;
    n.start = 0;
    n.duration = 480;
    n.pitch = 60;
    n.velocity = 90;
    CHECK(describeCandidate(n) == "Note 3, track 1, C4 (60), ticks 0-480, velocity 90");
    n.locked = true;
    CHECK(describeCandidate(n) == "Note 3, track 1, C4 (60), ticks 0-480, velocity 90, locked");
    std::puts("texts: OK");
    return 0;
}

int checkPickList() {
    Fx f = fixture();
    auto sr = Scene::build(f.c);
    CHECK(sr.ok());
    const Scene& sc = sr.value();
    LayerOrder o = LayerOrder::fromScene(sc);  // A active, both visible and editable
    const Viewport vp = multiTrackView();
    RollGesture g;
    g.setScope(focusScope(f.c, o));
    // Exact duplicate in the active track: ambiguous, front-most (later in scene order) first.
    GestureResult r = g.press(sc, o, vp, 10, rowY(vp, 60));
    CHECK(r.kind == Kind::Ambiguous && (ids(r.picks) == std::vector<StableId>{f.a2, f.a1}) && r.edit.targets.empty());
    CHECK(g.picking() && g.pickIndex() == 0 && !g.pressed() && g.selection().empty());
    CHECK(r.picks[0].text == describeCandidate(*sc.findNote(f.a2)));
    g.move(sc, vp, 60, rowY(vp, 60) - 16);
    CHECK(g.release(sc, vp, 60, rowY(vp, 60) - 16).kind == Kind::None);  // no ambiguous edit
    // Keyboard cycling with wrap; first/last.
    g.cyclePick(1); CHECK(g.pickIndex() == 1);
    g.cyclePick(1); CHECK(g.pickIndex() == 0);
    g.cyclePick(-1); CHECK(g.pickIndex() == 1);
    g.pickFirst(); CHECK(g.pickIndex() == 0);
    g.pickLast(); CHECK(g.pickIndex() == 1);
    // Repeated press at the same pixel cycles too.
    r = g.press(sc, o, vp, 10, rowY(vp, 60));
    CHECK(r.kind == Kind::Ambiguous && g.pickIndex() == 0);
    // Accept: exactly the highlighted note; list closes.
    g.cyclePick(1);
    r = g.acceptPick(sc);
    CHECK(r.kind == Kind::SelectionChanged && g.selectedIds() == std::vector<StableId>{f.a1} && !g.picking());
    // A selected candidate bypasses the list; the drag edits only it.
    r = g.press(sc, o, vp, 10, rowY(vp, 60));
    CHECK(r.kind == Kind::None && g.pressed());
    g.move(sc, vp, 26, rowY(vp, 60));
    r = g.release(sc, vp, 26, rowY(vp, 60));
    CHECK(r.kind == Kind::Edit && (r.edit.targets == std::vector<NoteTarget>{{f.a1, f.A}}));
    // Three-way partial overlap.
    g.setScope(focusScope(f.c, o));
    RollGesture g3;
    g3.setScope(focusScope(f.c, o));
    r = g3.press(sc, o, vp, 40, rowY(vp, 60));
    CHECK(r.kind == Kind::Ambiguous && (ids(r.picks) == std::vector<StableId>{f.a3, f.a2, f.a1}));
    // Escape: cancel leaves the selection unchanged.
    g3.cancelPick();
    CHECK(!g3.picking() && g3.selection().empty());
    CHECK(g3.acceptPick(sc).kind == Kind::Refused);  // nothing open
    // Editable note overlapping only a context note (B) and a locked one: not ambiguous.
    r = g3.press(sc, o, vp, 130, rowY(vp, 62));
    CHECK(r.kind == Kind::SelectionChanged && g3.selectedIds() == std::vector<StableId>{f.a4});
    g3.release(sc, vp, 130, rowY(vp, 62));
    // Multi-track scope: duplicates across tracks; active layer first.
    RollGesture gm;
    gm.setScope(multiTrackScope(f.c, o, {f.A, f.B}));
    r = gm.press(sc, o, vp, 10, rowY(vp, 60));
    CHECK(r.kind == Kind::Ambiguous && (ids(r.picks) == std::vector<StableId>{f.a2, f.a1, f.b1}));
    r = gm.pickNote(sc, f.b1);
    CHECK(r.kind == Kind::SelectionChanged && gm.selectedIds() == std::vector<StableId>{f.b1});
    CHECK(gm.pickNote(sc, f.b1).kind == Kind::Refused);  // no list open
    // Additive press on an overlap: always a list; accept toggles.
    r = gm.press(sc, o, vp, 10, rowY(vp, 60), true);
    CHECK(r.kind == Kind::Ambiguous && gm.picking());
    gm.pickFirst();  // a2
    r = gm.acceptPick(sc);
    CHECK(r.kind == Kind::SelectionChanged && (gm.selectedIds() == std::vector<StableId>{f.a2, f.b1}));
    gm.press(sc, o, vp, 10, rowY(vp, 60), true);
    gm.pickLast();  // b1: toggled off
    gm.acceptPick(sc);
    CHECK(gm.selectedIds() == std::vector<StableId>{f.a2});
    // Press elsewhere closes the list.
    gm.press(sc, o, vp, 10, rowY(vp, 60), true);
    CHECK(gm.picking());
    gm.press(sc, o, vp, 130, rowY(vp, 62));
    CHECK(!gm.picking());
    // Stale pick refused; song change and scope change close the list.
    Composition gone = f.c;
    gone.tracks[0].notes.erase(gone.tracks[0].notes.begin() + 1);  // remove a2
    auto gs = Scene::build(gone);
    CHECK(gs.ok());
    RollGesture st;
    st.setScope(focusScope(f.c, o));
    st.press(sc, o, vp, 10, rowY(vp, 60));
    st.pickFirst();  // a2
    r = st.acceptPick(gs.value());
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.pick_stale" && !st.picking() && st.selection().empty());
    st.press(sc, o, vp, 10, rowY(vp, 60));
    st.syncSelection(gs.value());
    CHECK(!st.picking());
    st.press(sc, o, vp, 10, rowY(vp, 60));
    st.setScope(focusScope(f.c, o));
    CHECK(!st.picking());
    // Delete and keyboard edits act on the explicit selection only (no list).
    RollGesture k;
    k.setScope(focusScope(f.c, o));
    CHECK(k.deleteSelection().kind == Kind::Refused);
    std::puts("pick list: OK");
    return 0;
}

int checkRandom() {
    Lcg g{415};
    long gestures = 0, ambiguous = 0, edits = 0;
    for (int round = 0; round < 40; ++round) {
        Composition c;
        const int tracks = int(g.range(1, 3));
        for (int t = 0; t < tracks; ++t) fxTrack(c, "T" + std::to_string(t));
        for (int i = 0; i < 60; ++i) {
            Note n = fxNote(c, Tick(g.range(0, 15)) * 120, Tick(g.range(1, 6)) * 120, int(g.range(60, 64)));
            n.locked = g.range(0, 12) == 0;
            Track& t = c.tracks[std::size_t(g.range(0, tracks - 1))];
            t.notes.push_back(n);
            if (g.range(0, 2) == 0) {  // forced duplicate (same pitch and start), maybe in another track
                Note d = n;
                d.id = c.allocateId();
                c.tracks[std::size_t(g.range(0, tracks - 1))].notes.push_back(d);
            }
        }
        for (auto& t : c.tracks) t.sortEvents();
        auto sr = Scene::build(c);
        CHECK(sr.ok());
        const Scene& sc = sr.value();
        LayerOrder o = LayerOrder::fromScene(sc);
        std::vector<StableId> all;
        for (const auto& t : c.tracks) all.push_back(t.id);
        const bool multi = round % 2 == 1;
        const EditScope scope = multi ? multiTrackScope(c, o, all) : focusScope(c, o);
        const HitPolicy policy = multi ? HitPolicy::AllEditable : HitPolicy::ActiveTrackOnly;
        Viewport vp = multiTrackView();
        vp.zoom = {1, 4};
        RollGesture gest;
        gest.setScope(scope);
        for (int k = 0; k < 60; ++k, ++gestures) {
            const std::int64_t x = g.range(0, 200), y = rowY(vp, int(g.range(60, 64)));
            const bool additive = g.range(0, 4) == 0;
            // Oracle: editable in-scope candidates and whether one is already selected.
            std::vector<StableId> cand;
            for (const auto& h : hitTest(sc, o, vp, x, y, policy).candidates)
                if (h.editable && scope.contains(h.trackId)) cand.push_back(h.noteId);
            const std::vector<StableId> before = gest.selectedIds();
            const bool anySelected = std::any_of(cand.begin(), cand.end(), [&](StableId id) {
                return std::binary_search(before.begin(), before.end(), id);
            });
            const bool wasPicking = gest.picking();
            GestureResult r = gest.press(sc, o, vp, x, y, additive);
            const bool expectAmbiguous = cand.size() >= 2 && (additive || !anySelected);
            if (!wasPicking) CHECK((r.kind == Kind::Ambiguous) == expectAmbiguous);
            if (r.kind == Kind::Ambiguous) {
                ++ambiguous;
                std::vector<StableId> listed = ids(r.picks);
                std::sort(listed.begin(), listed.end());
                std::vector<StableId> want = cand;
                std::sort(want.begin(), want.end());
                CHECK(listed == want);
                gest.move(sc, vp, x + 40, y - 8);
                CHECK(gest.release(sc, vp, x + 40, y - 8).kind == Kind::None);  // no ambiguous edit
                CHECK(gest.selectedIds() == before);                             // nothing guessed
                const int action = int(g.range(0, 2));
                if (action == 0) {
                    gest.cyclePick(int(g.range(-3, 3)));
                    const StableId chosen = gest.pickList()[gest.pickIndex()].noteId;
                    gest.acceptPick(sc);
                    const auto sel = gest.selectedIds();
                    const bool has = std::binary_search(sel.begin(), sel.end(), chosen);
                    const bool had = std::binary_search(before.begin(), before.end(), chosen);
                    CHECK(additive ? has != had : sel == std::vector<StableId>{chosen});
                } else if (action == 1) {
                    gest.cancelPick();
                    CHECK(gest.selectedIds() == before);
                }
                continue;
            }
            if (!wasPicking && !additive && r.kind != Kind::Refused && !cand.empty()) {
                // Unambiguous: the note in use is the single candidate or an already selected one.
                const auto sel = gest.selectedIds();
                const bool ok = cand.size() == 1 ? std::binary_search(sel.begin(), sel.end(), cand[0]) : anySelected;
                CHECK(ok);
            }
            gest.move(sc, vp, x + g.range(-30, 30), y + g.range(-10, 10));
            const auto selNow = gest.selection();
            r = gest.release(sc, vp, x + 20, y);
            if (r.kind == Kind::Edit) {
                ++edits;
                CHECK(r.edit.targets == selNow);  // edits only the explicit selection
            }
        }
    }
    CHECK(gestures >= 2000 && ambiguous > 200 && edits > 100);
    std::printf("random: OK (%ld gestures, %ld ambiguous presses with no edit, %ld edits on explicit selections)\n",
                gestures, ambiguous, edits);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_overlap_check) {
    if (checkTexts() || checkPickList() || checkRandom()) return 1;
    std::puts("pianoroll_overlap_check: OK");
    return 0;
}
