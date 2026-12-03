// Qt-free layered piano roll velocity lane check (MG-423): links only mg_core; runs in every preset.
// Acceptance: bounds 1..127 and preserve note identity; audition updates.
// - VelocityValues edit: pairing, 1..127 range, no-op, locks, scope; only velocity changes; exact undo;
// - lane mapping laneY / laneValueAt: monotonic, ends at 127 / 1, exact round trip for lanes >= 127 px;
// - velocity bars against a brute-force oracle (visibility, culling, editable / selected / context);
// - randomized >= 2,000 drags (group keeps differences and stops at a limit; per-note clamps) and >= 2,000 ramps against
//   an independent floating-point oracle; every result within 1..127 with ID, track, start, length, pitch and
//   articulation unchanged after applying the edit; at most one edit per gesture; cancel yields none;
// - audition: note-on at the previewed velocity on press and on each change (note-off first), note-off at the end,
//   never two notes, over random event sequences;
// - keyboard steps and ramp.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/keyboard.h"
#include "midigenesis/pianoroll/velocity.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

static_assert(int(EditKind::VelocityValues) == 7);  // appended after ResizeStart
static_assert(kVelocityHitPx == 3);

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
    vp.zoom = {1, 4};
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
    c.tracks[0].notes = {fxNote(c, 0, 240, 60), fxNote(c, 480, 240, 62)};
    c.tracks[0].notes[0].articulation = Articulation::Accent;
    const StableId A = c.tracks[0].id, n0 = c.tracks[0].notes[0].id, n1 = c.tracks[0].notes[1].id;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));
    NoteEdit e;
    e.kind = EditKind::VelocityValues;
    e.targets = {{n0, A}, {n1, A}};
    e.velocities = {{n0, 127}, {n1, 1}};
    e.scopeToken = scope.token();
    CHECK(e.label() == "Set velocity of 2 notes in 1 track");
    const std::string before = toJson(c).dump();
    UndoHistory h;
    Composition w = c;
    h.push(w, "start");
    CHECK(applyEdit(w, e, scope).ok());
    h.push(w, e.label());
    CHECK(noteById(w, n0)->velocity == 127 && noteById(w, n1)->velocity == 1);
    Note expect0 = *noteById(c, n0);
    expect0.velocity = 127;
    CHECK(*noteById(w, n0) == expect0);  // identity: only velocity changed
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    auto refused = [&](const Composition& song, NoteEdit x, const char* code) {
        Composition t = song;
        const std::string b = toJson(t).dump();
        Status s = applyEdit(t, x, scope);
        return !s.ok() && s.error().code == code && toJson(t).dump() == b;
    };
    NoteEdit x = e;
    x.velocities[1].velocity = 0;
    CHECK(refused(c, x, "pianoroll.velocity_out_of_range"));
    x.velocities[1].velocity = 128;
    CHECK(refused(c, x, "pianoroll.velocity_out_of_range"));
    x = e;
    x.velocities.pop_back();
    CHECK(refused(c, x, "pianoroll.edit_velocity_mismatch"));
    x = e;
    std::swap(x.velocities[0], x.velocities[1]);
    CHECK(refused(c, x, "pianoroll.edit_velocity_mismatch"));
    x = e;
    x.velocities = {{n0, 90}, {n1, 90}};  // fixture velocity is 90: nothing changes
    CHECK(refused(c, x, "pianoroll.edit_noop"));
    Composition nl = c;
    nl.tracks[0].notes[1].locked = true;
    CHECK(refused(nl, e, "pianoroll.note_locked"));
    Composition tl = c;
    tl.tracks[0].locked = true;
    CHECK(refused(tl, e, "pianoroll.track_locked"));
    std::puts("edit path: OK");
    return 0;
}

int mapping() {
    for (int h = 2; h <= 400; ++h) {
        int prev = 128;
        for (int y = 0; y < h; ++y) {
            const int v = laneValueAt(y, h);
            CHECK(v >= 1 && v <= 127 && v <= prev);
            prev = v;
        }
        CHECK(laneValueAt(0, h) == 127 && laneValueAt(h - 1, h) == 1);
        CHECK(laneValueAt(-50, h) == 127 && laneValueAt(h + 50, h) == 1);
        for (int v = 1; v <= 127; ++v) {
            const int y = laneY(v, h);
            CHECK(y >= 0 && y < h);
            if (h >= 127) CHECK(laneValueAt(y, h) == v);
        }
    }
    std::puts("mapping: OK");
    return 0;
}

int bars() {
    Lcg rng{0x423a};
    for (int round = 0; round < 200; ++round) {
        Composition c;
        for (const char* n : {"A", "B", "C"}) fxTrack(c, n);
        for (auto& t : c.tracks) {
            t.locked = rng.range(0, 5) == 0;
            for (int i = 0; i < 8; ++i) {
                Note n = fxNote(c, Tick(rng.range(-10, 1200)) * 4, 120, int(rng.range(40, 90)));
                n.start = std::max<Tick>(0, n.start);
                n.velocity = int(rng.range(1, 127));
                n.locked = rng.range(0, 6) == 0;
                t.notes.push_back(n);
            }
            t.sortEvents();
        }
        const Scene sc = Scene::build(c).value();
        LayerOrder order = LayerOrder::fromScene(sc);
        order.layers[std::size_t(rng.range(0, 2))].visible = rng.range(0, 1) == 1;
        order.active = c.tracks[std::size_t(rng.range(0, 2))].id;
        Viewport vp = view();
        vp.scrollX = rng.range(0, 300);
        const EditScope scope = focusScope(c, order);
        std::vector<StableId> selected;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (rng.range(0, 3) == 0) selected.push_back(n.id);
        std::sort(selected.begin(), selected.end());
        const std::vector<VelocityBar> got = velocityBars(sc, order, vp, scope, selected);
        std::map<StableId, VelocityBar> oracle;
        for (const auto& t : c.tracks) {
            const LayerView* lv = order.find(t.id);
            if (!lv || !lv->visible) continue;
            for (const auto& n : t.notes) {
                const std::int64_t x = vp.xOfTick(n.start);
                if (x < 0 || x >= vp.width) continue;
                VelocityBar b;
                b.noteId = n.id;
                b.trackId = t.id;
                b.x = x;
                b.velocity = n.velocity;
                b.context = !scope.contains(t.id);
                b.editable = !b.context && !n.locked && !t.locked;
                b.selected = std::binary_search(selected.begin(), selected.end(), n.id);
                oracle[n.id] = b;
            }
        }
        CHECK(got.size() == oracle.size());
        for (const auto& b : got) CHECK(oracle.count(b.noteId) && oracle[b.noteId] == b);
        // Hit: editable bars only, within 3 px.
        for (int k = 0; k < 50; ++k) {
            const std::int64_t x = rng.range(0, 999);
            const VelocityBar* hit = velocityBarAt(got, x);
            if (hit) CHECK(hit->editable && std::llabs(hit->x - x) <= kVelocityHitPx);
            else
                for (const auto& b : got) CHECK(!(b.editable && std::llabs(b.x - x) <= kVelocityHitPx));
        }
    }
    std::puts("bars: OK");
    return 0;
}

struct Fx {
    Composition c;
    StableId A = 0;
};

Fx randomSong(Lcg& rng) {
    Fx f;
    fxTrack(f.c, "A");
    f.A = f.c.tracks[0].id;
    for (int i = 0, k = int(rng.range(1, 12)); i < k; ++i) {
        Note n = fxNote(f.c, Tick(rng.range(0, 200)) * 4, Tick(rng.range(1, 60)) * 4, int(rng.range(30, 100)));
        n.velocity = int(rng.range(1, 127));
        n.articulation = Articulation(rng.range(0, 5));
        f.c.tracks[0].notes.push_back(n);
    }
    f.c.tracks[0].sortEvents();
    return f;
}

int checkApplied(const Composition& c, const NoteEdit& e, const EditScope& scope, const std::map<StableId, int>& want) {
    Composition w = c;
    const std::string before = toJson(c).dump();
    UndoHistory h;
    h.push(w, "start");
    CHECK(applyEdit(w, e, scope).ok());
    h.push(w, "edit");
    for (const auto& t : c.tracks)
        for (const auto& o : t.notes) {
            const Note* m = noteById(w, o.id);
            CHECK(m && m->velocity >= 1 && m->velocity <= 127);
            Note same = o;
            auto it = want.find(o.id);
            if (it != want.end()) same.velocity = it->second;
            CHECK(*m == same);  // identity: only velocity changes, only for the targets
        }
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    return 0;
}

int drags() {
    Lcg rng{0x423b};
    int edits = 0, groupStops = 0, perNote = 0, none = 0;
    const int H = 96;
    for (int round = 0; round < 2400; ++round) {
        Fx f = randomSong(rng);
        const Scene sc = Scene::build(f.c).value();
        const EditScope scope = focusScope(f.c, LayerOrder::fromScene(sc));
        std::vector<NoteTarget> targets;
        for (const auto& n : f.c.tracks[0].notes)
            if (rng.range(0, 1) || targets.empty()) targets.push_back({n.id, f.A});
        std::sort(targets.begin(), targets.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
        const StableId press = targets[std::size_t(rng.range(0, std::int64_t(targets.size()) - 1))].noteId;
        const bool each = rng.range(0, 2) == 0;
        VelocityLaneGesture g;
        const std::int64_t y0 = laneY(sc.findNote(press)->velocity, H);
        g.beginDrag(sc, targets, press, y0, H, scope.token());
        g.setPerNote(each);
        for (int m = 0; m < 6; ++m) g.move(sc, view(), 0, rng.range(-30, H + 30));
        const std::int64_t y1 = rng.range(-30, H + 30);
        const auto e = g.release(sc, view(), 0, y1);
        CHECK(g.mode() == VelocityLaneGesture::Mode::Idle);
        // Oracle.
        const int pv = sc.findNote(press)->velocity;
        int d = laneValueAt(y1, H) - laneValueAt(y0, H);
        int lo = 127, hi = 1;
        for (const auto& t : targets) {
            lo = std::min(lo, sc.findNote(t.noteId)->velocity);
            hi = std::max(hi, sc.findNote(t.noteId)->velocity);
        }
        std::map<StableId, int> want;
        if (!each) {
            const int dd = std::clamp(d, 1 - lo, 127 - hi);
            groupStops += dd != d;
            for (const auto& t : targets) want[t.noteId] = sc.findNote(t.noteId)->velocity + dd;
        } else {
            ++perNote;
            for (const auto& t : targets) want[t.noteId] = std::clamp(sc.findNote(t.noteId)->velocity + d, 1, 127);
        }
        (void)pv;
        bool anyChange = false;
        for (const auto& [id, v] : want) anyChange |= sc.findNote(id)->velocity != v;
        if (!anyChange) {
            CHECK(!e.has_value());
            ++none;
            continue;
        }
        CHECK(e.has_value() && e->kind == EditKind::VelocityValues);
        for (std::size_t i = 0; i < e->targets.size(); ++i) {
            CHECK(e->velocities[i].noteId == e->targets[i].noteId);
            CHECK(want.at(e->targets[i].noteId) == e->velocities[i].velocity);
        }
        std::map<StableId, int> changed;
        for (const auto& [id, v] : want)
            if (sc.findNote(id)->velocity != v) changed[id] = v;
        CHECK(e->targets.size() == changed.size());  // only notes that change are targets
        if (checkApplied(f.c, *e, scope, changed) != 0) return 1;
        ++edits;
    }
    // Cancel: no edit.
    Fx f = randomSong(rng);
    const Scene sc = Scene::build(f.c).value();
    VelocityLaneGesture g;
    const StableId id = f.c.tracks[0].notes[0].id;
    g.beginDrag(sc, {{id, f.A}}, id, 50, H, "focus:1");
    g.move(sc, view(), 0, 0);
    g.cancel();
    CHECK(g.mode() == VelocityLaneGesture::Mode::Idle && g.preview().empty());
    CHECK(!g.release(sc, view(), 0, 0).has_value());
    std::printf("drags: %d edits (%d group drags stopped at a limit, %d per-note drags), %d without change\n", edits, groupStops, perNote, none);
    CHECK(edits > 1500 && groupStops > 100 && perNote > 400);
    return 0;
}

int ramps() {
    Lcg rng{0x423c};
    int edits = 0, affected = 0;
    const int H = 128;
    const Viewport vp = view();
    for (int round = 0; round < 2400; ++round) {
        Fx f = randomSong(rng);
        const Scene sc = Scene::build(f.c).value();
        const EditScope scope = focusScope(f.c, LayerOrder::fromScene(sc));
        std::vector<NoteTarget> targets;
        for (const auto& n : f.c.tracks[0].notes)
            if (rng.range(0, 3)) targets.push_back({n.id, f.A});
        if (targets.empty()) continue;
        std::sort(targets.begin(), targets.end(), [](const NoteTarget& a, const NoteTarget& b) { return a.noteId < b.noteId; });
        const std::int64_t x0 = rng.range(0, 250), y0 = rng.range(-10, H + 10), x1 = rng.range(0, 250), y1 = rng.range(-10, H + 10);
        VelocityLaneGesture g;
        g.beginRamp(sc, targets, vp, x0, y0, H, scope.token());
        g.move(sc, vp, rng.range(0, 999), rng.range(0, H));
        const auto e = g.release(sc, vp, x1, y1);
        // Independent oracle (floating point, round half away from zero).
        const Tick t0 = std::max<Tick>(0, vp.firstTickAtX(x0)), t1 = std::max<Tick>(0, vp.firstTickAtX(x1));
        const int v0 = laneValueAt(y0, H), v1 = laneValueAt(y1, H);
        std::map<StableId, int> want;
        for (const auto& t : targets) {
            const Tick s = sc.findNote(t.noteId)->start;
            if (s < std::min(t0, t1) || s > std::max(t0, t1)) continue;
            double v = t1 == t0 ? double(v1) : double(v0) + double(v1 - v0) * double(s - t0) / double(t1 - t0);
            want[t.noteId] = std::clamp(int(std::round(v)), 1, 127);
        }
        std::map<StableId, int> changed;
        for (const auto& [id, v] : want)
            if (sc.findNote(id)->velocity != v) changed[id] = v;
        // The direct helper agrees with the oracle.
        for (const auto& nv : rampVelocities(sc, targets, t0, v0, t1, v1)) {
            if (!(want.count(nv.noteId) && want.at(nv.noteId) == nv.velocity))
                std::fprintf(stderr, "ramp t0=%lld v0=%d t1=%lld v1=%d start=%lld got=%d want=%d\n", (long long)t0, v0, (long long)t1, v1,
                             (long long)sc.findNote(nv.noteId)->start, nv.velocity, want.count(nv.noteId) ? want.at(nv.noteId) : -1);
            CHECK(want.count(nv.noteId) && want.at(nv.noteId) == nv.velocity);
        }
        CHECK(rampVelocities(sc, targets, t0, v0, t1, v1).size() == want.size());
        if (changed.empty()) {
            CHECK(!e.has_value());
            continue;
        }
        CHECK(e.has_value() && e->targets.size() == changed.size());
        for (std::size_t i = 0; i < e->targets.size(); ++i) CHECK(changed.at(e->targets[i].noteId) == e->velocities[i].velocity);
        if (checkApplied(f.c, *e, scope, changed) != 0) return 1;
        affected += int(changed.size());
        ++edits;
    }
    // Fixed example: a crescendo over four evenly spaced notes.
    Composition c;
    fxTrack(c, "A");
    for (int i = 0; i < 4; ++i) c.tracks[0].notes.push_back(fxNote(c, Tick(i) * 480, 240, 60));
    const Scene sc = Scene::build(c).value();
    std::vector<NoteTarget> all;
    for (const auto& n : c.tracks[0].notes) all.push_back({n.id, c.tracks[0].id});
    const auto r = rampVelocities(sc, all, 0, 40, 1440, 100);
    CHECK(r.size() == 4 && r[0].velocity == 40 && r[1].velocity == 60 && r[2].velocity == 80 && r[3].velocity == 100);
    std::printf("ramps: %d edits changing %d notes; all equal to the independent oracle\n", edits, affected);
    CHECK(edits > 1500);
    return 0;
}

int audition() {
    RecordingAudition rec;
    {
        VelocityAudition a;
        a.setOutput(&rec);
        a.play(60, 80);
        a.play(60, 80);  // unchanged: nothing
        a.play(60, 90);  // re-trigger at the new velocity
        a.play(62, 90);  // another note: off then on
        a.stop();
        a.stop();
        CHECK(a.sounding() == -1);
        using K = AuditionEvent::Kind;
        const std::vector<AuditionEvent> want = {{K::On, 60, 80}, {K::Off, 60, 0}, {K::On, 60, 90}, {K::Off, 60, 0}, {K::On, 62, 90}, {K::Off, 62, 0}};
        CHECK(rec.events() == want);
        a.play(70, 100);
    }  // destruction stops the note
    CHECK(rec.events().back().kind == AuditionEvent::Kind::Off && rec.events().back().pitch == 70);
    // Random sequences: alternation, never two notes, silent at the end.
    Lcg rng{0x423d};
    int events = 0;
    for (int round = 0; round < 500; ++round) {
        RecordingAudition r;
        {
            VelocityAudition a;
            a.setOutput(&r);
            for (int k = 0; k < 20; ++k) {
                if (rng.range(0, 4) == 0) a.stop();
                else a.play(int(rng.range(58, 62)), int(rng.range(1, 127)));
            }
            if (rng.range(0, 1)) a.stop();
        }
        int sounding = -1;
        for (const auto& e : r.events()) {
            if (e.kind == AuditionEvent::Kind::On) {
                CHECK(sounding == -1 && e.velocity >= 1 && e.velocity <= 127);
                sounding = e.pitch;
            } else {
                CHECK(sounding == e.pitch);
                sounding = -1;
            }
        }
        CHECK(sounding == -1);
        events += int(r.events().size());
    }
    // Gesture-driven audition: the pressed note sounds at each previewed value.
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 0, 240, 64)};
    const Scene sc = Scene::build(c).value();
    const StableId id = c.tracks[0].notes[0].id;
    VelocityLaneGesture g;
    g.beginDrag(sc, {{id, c.tracks[0].id}}, id, laneY(90, 128), 128, "focus:1");
    CHECK(g.pressValue() == 90);
    CHECK(g.move(sc, view(), 0, laneY(100, 128)) && g.pressValue() == 100);
    CHECK(!g.move(sc, view(), 0, laneY(100, 128)));  // unchanged value: no re-trigger needed
    std::printf("audition: %d recorded events, alternating and silent at the end\n", events);
    return 0;
}

int keyboard() {
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 0, 240, 60), fxNote(c, 960, 240, 62), fxNote(c, 1920, 240, 64)};
    c.tracks[0].notes[0].velocity = 20;
    c.tracks[0].notes[1].velocity = 70;
    c.tracks[0].notes[2].velocity = 120;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));
    std::vector<NoteTarget> all;
    for (const auto& n : c.tracks[0].notes) all.push_back({n.id, c.tracks[0].id});
    NoteEdit e = velocityEdit(sc, all, velocityDelta(sc, all, 10, false), scope.token());
    CHECK(e.targets.size() == 3 && e.velocities[2].velocity == 127 && e.velocities[0].velocity == 27);  // group stops at 127
    e = velocityEdit(sc, all, velocityDelta(sc, all, 10, true), scope.token());
    CHECK(e.velocities[0].velocity == 30 && e.velocities[2].velocity == 127);
    e = velocityEdit(sc, all, velocityDelta(sc, all, -30, false), scope.token());
    CHECK(e.velocities[0].velocity == 1 && e.velocities[1].velocity == 51);
    // Ramp of the selection from its first to its last note's current velocity (20 .. 120).
    const auto r = rampSelection(sc, all);
    CHECK(r.size() == 3 && r[1].velocity == 70);
    e = velocityEdit(sc, all, r, scope.token());
    CHECK(e.targets.empty());  // already a straight line: no change
    std::puts("keyboard: OK");
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_velocity_check) {
    if (editPath() != 0) return 1;
    if (mapping() != 0) return 1;
    if (bars() != 0) return 1;
    if (drags() != 0) return 1;
    if (ramps() != 0) return 1;
    if (audition() != 0) return 1;
    if (keyboard() != 0) return 1;
    std::printf("pianoroll_velocity_check: OK\n");
    return 0;
}
