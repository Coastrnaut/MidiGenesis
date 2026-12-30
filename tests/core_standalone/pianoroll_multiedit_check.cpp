// Qt-free layered piano roll explicit multi-track edit check (MG-414): links only mg_core; runs in every preset.
// Acceptance: transactions verify all target IDs and locks; undo exact. Multi-track scope rules and reasons, scope and
// edit descriptions, the bulk-edit confirmation rule, multi-track gestures and keyboard edits, and >= 1,000 randomized
// bulk edits with injected stale targets (locks, deletions, moves to another track, changed choice) that must apply
// fully or not at all, never touch tracks outside the scope, and undo (core UndoHistory) to a byte-identical song.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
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

std::int64_t rowY(const Viewport& vp, int pitch) { return vp.yOfPitch(pitch) + 3; }

int checkScopeAndTexts() {
    MultiTrack f = multiTrack();
    LayerOrder o = multiTrackOrder(f);  // D hidden, B active
    EditScope s = multiTrackScope(f.song, o, {f.c, f.a});
    CHECK(s.mode == EditMode::MultiTrack && (s.tracks == std::vector<StableId>{f.a, f.c}));
    CHECK(s.token() == "multi:" + std::to_string(f.a) + "," + std::to_string(f.c));
    CHECK(s.excluded.size() == 2 && s.excluded[0].trackId == f.b && s.excluded[0].reason == "not_chosen");
    CHECK(s.excluded[1].trackId == f.d && s.excluded[1].reason == "not_chosen");
    const std::string want = "Multi-track edit: 2 tracks: 1 A, 10 C. Not included: 6 B (not chosen), 15 D (not chosen).";
    if (describeScope(f.song, s) != want) { std::fprintf(stderr, "got: %s\n", describeScope(f.song, s).c_str()); return 1; }
    // Chosen but hidden / not editable / locked / unknown.
    LayerOrder ro = o;
    ro.layers[0].editable = false;
    Composition locked = f.song;
    locked.tracks[2].locked = true;
    s = multiTrackScope(locked, ro, {f.a, f.c, f.d, 9999});
    CHECK(s.empty() && s.token() == "multi:");
    std::map<StableId, std::string> why;
    for (const auto& e : s.excluded) why[e.trackId] = e.reason;
    CHECK(why[f.a] == "not_editable" && why[f.b] == "not_chosen" && why[f.c] == "track_locked" && why[f.d] == "hidden");
    CHECK(why[9999] == "unknown_track");
    CHECK(describeScope(locked, s).rfind("Nothing can be edited.", 0) == 0);
    CHECK(describeScope(locked, s).find("10 C (track locked)") != std::string::npos);
    CHECK(describeScope(f.song, focusScope(f.song, o)) == "Focus edit: track 6 B.");
    LayerOrder none = o;
    none.active = 0;
    CHECK(describeScope(f.song, focusScope(f.song, none)) == "Nothing can be edited. Not included: no active track.");
    // Edit description counts per track.
    NoteEdit e;
    e.kind = EditKind::Move;
    e.deltaTick = 10;
    e.targets = {{f.song.tracks[2].notes[0].id, f.c}, {f.song.tracks[0].notes[0].id, f.a}, {f.song.tracks[0].notes[1].id, f.a}};
    CHECK(describeEdit(f.song, e) == "Move 3 notes in 2 tracks: 2 in track 1 A, 1 in track 10 C");
    std::puts("scope and texts: OK");
    return 0;
}

int checkConfirmation() {
    MultiTrack f = multiTrack();
    const LayerOrder o = multiTrackOrder(f);
    const EditScope multi = multiTrackScope(f.song, o, {f.a, f.c});
    NoteEdit two;
    two.kind = EditKind::Move;
    two.deltaTick = 10;
    two.targets = {{f.song.tracks[0].notes[0].id, f.a}, {f.song.tracks[2].notes[0].id, f.c}};
    two.scopeToken = multi.token();
    NoteEdit one = two;
    one.targets.pop_back();
    Status st = checkBulkConfirmation(two, multi, "");
    CHECK(!st.ok() && st.error().code == "pianoroll.scope_unconfirmed");
    CHECK(!checkBulkConfirmation(two, multi, "multi:1").ok());  // stale confirmation
    CHECK(checkBulkConfirmation(two, multi, multi.token()).ok());
    CHECK(checkBulkConfirmation(one, multi, "").ok());  // single track: no confirmation needed
    const EditScope focus = focusScope(f.song, o);
    CHECK(checkBulkConfirmation(two, focus, "").ok());  // focus scope never asks (validateEdit refuses out-of-scope)
    std::puts("confirmation: OK");
    return 0;
}

int checkGesturesAndKeyboard() {
    MultiTrack f = multiTrack();
    auto sr = Scene::build(f.song);
    CHECK(sr.ok());
    const Scene& sc = sr.value();
    const LayerOrder o = multiTrackOrder(f);
    const Viewport vp = multiTrackView();
    const EditScope scope = multiTrackScope(f.song, o, {f.a, f.c});
    RollGesture g;
    g.setScope(scope);
    const StableId a2 = f.song.tracks[0].notes[0].id, c11 = f.song.tracks[2].notes[0].id;
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 60)).kind == Kind::SelectionChanged);  // A's note (B's note starts at x 30)
    g.release(sc, vp, 10, rowY(vp, 60));
    CHECK(g.press(sc, o, vp, 65, rowY(vp, 60), true).kind == Kind::SelectionChanged);  // C only (A ends at x 59); B not in scope
    g.release(sc, vp, 65, rowY(vp, 60));
    CHECK((g.selectedIds() == std::vector<StableId>{a2, c11}));
    // B is the active track but not in the multi scope: refused like any out-of-scope note.
    GestureResult r = g.press(sc, o, vp, 85, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.ghost_not_editable" && r.message.find("not in the edit scope") != std::string::npos);
    CHECK(g.press(sc, o, vp, 10, rowY(vp, 60)).kind != Kind::Refused);
    g.move(sc, vp, 26, rowY(vp, 60));
    r = g.release(sc, vp, 26, rowY(vp, 60));
    CHECK(r.kind == Kind::Edit && r.edit.trackCount() == 2 && r.edit.deltaTick == 128);
    // MG-5334: C is chosen and locked: a press on its note names the lock, although B's note (not chosen) lies in front.
    Composition lockedC = f.song;
    lockedC.tracks[2].locked = true;
    auto lcs = Scene::build(lockedC);
    CHECK(lcs.ok());
    RollGesture lg;
    lg.setScope(multiTrackScope(lockedC, o, {f.a, f.c}));
    r = lg.press(lcs.value(), o, vp, 65, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.track_locked" && !lg.pressed());
    CHECK(r.message == "Track " + std::to_string(f.c) + " is locked.");
    r = lg.press(lcs.value(), o, vp, 85, rowY(vp, 60));  // only B's note: as before
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.ghost_not_editable" && r.message.find("not in the edit scope") != std::string::npos);
    lg.setScope(multiTrackScope(lockedC, o, {f.d, f.c}));  // D is hidden, C is locked: nothing can be edited
    r = lg.press(lcs.value(), o, vp, 65, rowY(vp, 60));
    CHECK(r.kind == Kind::Refused && r.code == "pianoroll.track_locked");
    CHECK(r.message == "Nothing can be edited here: track " + std::to_string(f.c) + " is locked.");
    lg.setScope(multiTrackScope(lockedC, o, {f.d}));  // the lock of a track that wasn't chosen is no reason
    CHECK(lg.press(lcs.value(), o, vp, 65, rowY(vp, 60)).code == "pianoroll.no_edit_scope");
    // Keyboard: select all (unlocked notes of scope tracks), nudge, velocity.
    Composition withLock = f.song;
    withLock.tracks[0].notes[3].locked = true;
    auto ls = Scene::build(withLock);
    CHECK(ls.ok());
    RollGesture k;
    k.setScope(multiTrackScope(withLock, o, {f.a, f.c}));
    CHECK(k.selectAll(ls.value()).kind == Kind::SelectionChanged);
    CHECK(k.selection().size() == withLock.tracks[0].notes.size() - 1 + withLock.tracks[2].notes.size());
    for (const auto& t : k.selection()) CHECK(t.trackId == f.a || t.trackId == f.c);
    CHECK(k.selectAll(ls.value()).kind == Kind::None);  // unchanged
    r = k.nudge(ls.value(), 0, 1);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Move && r.edit.deltaPitch == 1 && r.edit.trackCount() == 2);
    r = k.nudge(ls.value(), -480, 0);  // A has a note at tick 0: clamps to no-op
    CHECK(r.kind == Kind::None);
    r = k.nudge(ls.value(), 0, 100);   // highest selected pitch 70 -> clamp to +57
    CHECK(r.kind == Kind::Edit && r.edit.deltaPitch == 127 - 70);
    r = k.changeVelocity(ls.value(), 8);
    CHECK(r.kind == Kind::Edit && r.edit.kind == EditKind::Velocity && r.edit.deltaVelocity == 8);
    r = k.changeVelocity(ls.value(), 100);  // 90 + 37 = 127
    CHECK(r.kind == Kind::Edit && r.edit.deltaVelocity == 37);
    RollGesture empty;
    empty.setScope(k.scope());
    CHECK(empty.nudge(ls.value(), 0, 1).kind == Kind::Refused);
    std::puts("gestures and keyboard: OK");
    return 0;
}

// The sink rule used by the GUI editor, in core form: current scope -> confirmation -> validate -> apply.
Status submit(Composition& song, const NoteEdit& e, const LayerOrder& o, const std::vector<StableId>& chosen,
              const std::string& confirmed) {
    const EditScope now = multiTrackScope(song, o, chosen);
    if (Status c = checkBulkConfirmation(e, now, confirmed); !c.ok()) return c;
    return applyEdit(song, e, now);
}

int checkRandomBulkEdits() {
    Lcg g{414};
    long edits = 0, applied = 0, refusedStale = 0;
    for (int round = 0; round < 60; ++round) {
        Composition c;
        const int tracks = int(g.range(3, 6));
        for (int t = 0; t < tracks; ++t) fxTrack(c, "T" + std::to_string(t));
        for (int i = 0; i < 120; ++i) {
            Note n = fxNote(c, g.range(0, 3 * 1920), g.range(60, 700), int(g.range(50, 80)));
            n.velocity = int(g.range(20, 120));
            n.locked = g.range(0, 15) == 0;
            c.tracks[std::size_t(g.range(0, tracks - 1))].notes.push_back(n);
        }
        for (auto& t : c.tracks) t.sortEvents();
        LayerOrder o = LayerOrder::fromScene(Scene::build(c).value());
        std::vector<StableId> chosen;
        for (const auto& t : c.tracks)
            if (g.range(0, 2) != 0) chosen.push_back(t.id);
        UndoHistory history;
        history.push(c, "start");
        for (int k = 0; k < 20; ++k, ++edits) {
            auto sr = Scene::build(c);
            CHECK(sr.ok());
            const EditScope scope = multiTrackScope(c, o, chosen);
            const std::string confirmed = scope.token();  // the musician confirmed this scope
            RollGesture gest;
            gest.setScope(scope);
            gest.selectAll(sr.value());
            GestureResult r;
            switch (g.range(0, 3)) {
                case 0: r = gest.nudge(sr.value(), g.range(-480, 480), int(g.range(-3, 3))); break;
                case 1: r = gest.changeVelocity(sr.value(), int(g.range(-20, 20))); break;
                case 2: {
                    // keep a random subset to make partial bulk edits
                    std::vector<NoteTarget> keep;
                    for (const auto& t : gest.selection()) if (g.range(0, 2) == 0) keep.push_back(t);
                    NoteEdit e;
                    e.kind = EditKind::Delete;
                    e.targets = keep;
                    e.scopeToken = scope.token();
                    r.kind = keep.empty() ? Kind::None : Kind::Edit;
                    r.edit = e;
                    break;
                }
                default: r = gest.nudge(sr.value(), 0, 12); break;
            }
            if (r.kind != Kind::Edit) continue;
            const NoteEdit& e = r.edit;
            for (const auto& t : e.targets) CHECK(scope.contains(t.trackId));
            // Inject staleness.
            const int inject = int(g.range(0, 7));
            std::vector<StableId> chosenNow = chosen;
            const NoteTarget victim = e.targets[std::size_t(g.range(0, std::int64_t(e.targets.size()) - 1))];
            bool mustRefuse = false;
            for (auto& t : c.tracks) {
                for (auto it = t.notes.begin(); it != t.notes.end(); ++it) {
                    if (it->id != victim.noteId) continue;
                    if (inject == 0) { it->locked = true; mustRefuse = true; }
                    else if (inject == 1) { t.locked = true; mustRefuse = true; }
                    else if (inject == 2) { t.notes.erase(it); mustRefuse = true; }
                    else if (inject == 3 && c.tracks.size() > 1) {
                        Note moved = *it;
                        t.notes.erase(it);
                        Track& other = c.tracks[(std::size_t(&t - &c.tracks[0]) + 1) % c.tracks.size()];
                        other.notes.push_back(moved);
                        other.sortEvents();
                        mustRefuse = true;
                    } else if (inject == 4) {
                        std::erase(chosenNow, victim.trackId);
                        mustRefuse = true;
                    }
                    break;
                }
                if (mustRefuse) break;
            }
            const Composition before = c;
            Status st = submit(c, e, o, chosenNow, confirmed);
            if (mustRefuse) {
                CHECK(!st.ok());
                CHECK(toJson(c).dump() == toJson(before).dump());  // nothing changed
                ++refusedStale;
                c = history.current() ? *history.current() : c;     // drop the injected change again
                continue;
            }
            if (!st.ok()) {  // clamping keeps ranges valid; only a locked target (none selected) or no-op could refuse
                CHECK(st.error().code == "pianoroll.edit_noop");
                CHECK(toJson(c).dump() == toJson(before).dump());
                continue;
            }
            ++applied;
            // Fully applied: every target changed exactly, nothing else changed; tracks outside the scope identical.
            std::map<StableId, const Note*> pre, post;
            for (const auto& t : before.tracks) for (const auto& n : t.notes) pre[n.id] = &n;
            for (const auto& t : c.tracks) for (const auto& n : t.notes) post[n.id] = &n;
            std::map<StableId, bool> target;
            for (const auto& t : e.targets) target[t.noteId] = true;
            for (const auto& [id, n] : pre) {
                if (!target.count(id)) { CHECK(post.count(id) && *post[id] == *n); continue; }
                if (e.kind == EditKind::Delete) { CHECK(!post.count(id)); continue; }
                const Note& m = *post[id];
                CHECK(m.start == n->start + e.deltaTick && m.pitch == n->pitch + e.deltaPitch);
                CHECK(m.velocity == n->velocity + e.deltaVelocity && m.duration == n->duration + e.deltaDuration);
            }
            for (std::size_t t = 0; t < c.tracks.size(); ++t)
                if (!scope.contains(c.tracks[t].id)) CHECK(c.tracks[t] == before.tracks[t]);
            // Exact undo.
            history.push(c, e.label());
            const Composition* undone = history.undo();
            CHECK(undone && toJson(*undone).dump() == toJson(before).dump());
            const Composition* redone = history.redo();
            CHECK(redone && toJson(*redone).dump() == toJson(c).dump());
        }
    }
    CHECK(edits >= 1000 && applied > 300 && refusedStale > 200);
    std::printf("random bulk edits: OK (%ld attempts, %ld applied with exact undo, %ld stale refusals with no change)\n",
                edits, applied, refusedStale);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_multiedit_check) {
    if (checkScopeAndTexts() || checkConfirmation() || checkGesturesAndKeyboard() || checkRandomBulkEdits()) return 1;
    std::puts("pianoroll_multiedit_check: OK");
    return 0;
}
