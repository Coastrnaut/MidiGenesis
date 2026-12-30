// Qt-free layered piano roll expression lanes check (MG-424): links only mg_core; runs in every preset.
// Acceptance: existing reserved controller policy and event order honored (production export compatible).
// - lane policy for all 128 controller numbers equals the production export policy (isReservedController, 0..119);
// - drawLine: grid points, endpoint, rounding, sustain threshold, collapse, pitch-bend and value clamping;
// - expression edit validation codes (policy, span, points, values, scope, lock, no-op), song unchanged on refusal;
// - randomized >= 2,000 edits on songs with mixed controller data: result equals an independent oracle (span replaced,
//   other lanes and program changes untouched, notes untouched), controls stay canonical, undo is byte-exact, the
//   written-and-reread full-song file has exactly the song's controller events per track in order with controllers
//   before note-ons at equal ticks, and the production export accepts the song;
// - articulation edits: only articulation changes; the production export's keyswitch and controller articulation
//   counts equal an independent count of articulation changes.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/expression.h"
#include "pianoroll_multitrack_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;
using namespace mg::roll::mtfx;

static_assert(int(EditKind::ArticulationSet) == 8);  // appended after VelocityValues
static_assert(int(LaneKind::Articulation) == 4);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

std::function<Tick(Tick)> stepOf(Tick step) {
    return [step](Tick t) { return (t / step + 1) * step; };
}

int policy() {
    int accepted = 0;
    for (int c = -2; c <= 130; ++c) {
        const bool exportOk = c >= 0 && c <= 119 && !exporter::isReservedController(c);
        const Status s = checkLane(controllerLane(c));
        CHECK(s.ok() == exportOk);
        if (!s.ok()) CHECK(s.error().code == (c < 0 || c > 119 ? "pianoroll.controller_out_of_range" : "pianoroll.controller_reserved"));
        accepted += s.ok();
    }
    CHECK(accepted == 120 - 10);  // 0..119 minus 0, 6, 32, 38, 96..101
    CHECK(checkLane(sustainLane()).ok() && checkLane(pitchBendLane()).ok() && checkLane(pressureLane()).ok());
    CHECK(sustainLane().controller == 64 && sustainLane().maxValue() == 127 && pitchBendLane().minValue() == -8192 &&
          pitchBendLane().maxValue() == 8191);
    CHECK(controllerLane(11).name() == "CC 11" && sustainLane().name() == "Sustain (CC 64)" && pitchBendLane().name() == "Pitch bend");
    std::puts("policy: OK");
    return 0;
}

int drawing() {
    // US1/AC1: 1/16 grid (120 ticks), beat 0 (20) to beat 1 (100): five points.
    auto p = drawLine(controllerLane(11), 0, 20, 480, 100, stepOf(120));
    CHECK(p.size() == 5);
    for (int i = 0; i < 5; ++i) CHECK(p[std::size_t(i)].tick == Tick(i) * 120 && p[std::size_t(i)].value == 20 + 20 * i);
    // Endpoint off the grid is included; backwards drawing is ordered by tick.
    p = drawLine(controllerLane(1), 500, 0, 130, 100, stepOf(120));
    CHECK(p.front().tick == 130 && p.back().tick == 500 && p.back().value == 0 && p.front().value == 100);
    for (std::size_t i = 1; i < p.size(); ++i) CHECK(p[i].tick > p[i - 1].tick);
    // Sustain: only 0/127, threshold 64, equal neighbours collapse.
    p = drawLine(sustainLane(), 0, 0, 960, 127, stepOf(120));
    for (const auto& v : p) CHECK(v.value == 0 || v.value == 127);
    CHECK(p.size() == 2 && p[0].value == 0 && p[1].value == 127);
    // Clamping.
    p = drawLine(pitchBendLane(), 0, 9000, 0, 9000, stepOf(120));
    CHECK(p.size() == 1 && p[0].value == 8191);
    p = drawLine(pressureLane(), 0, -5, 240, -5, stepOf(120));
    CHECK(p.size() == 1 && p[0].value == 0);
    std::puts("drawing: OK");
    return 0;
}

Composition baseSong() {
    Composition c;
    fxTrack(c, "A");
    fxTrack(c, "B");
    c.tracks[0].channel = 0;
    c.tracks[1].channel = 1;
    c.tracks[0].notes = {fxNote(c, 0, 240, 60), fxNote(c, 480, 240, 62)};
    c.tracks[0].controls = {{0, ControlType::ProgramChange, 5, 0}, {0, ControlType::ControlChange, 0, 1},  // bank select from an import
                            {120, ControlType::ControlChange, 11, 50}, {240, ControlType::ControlChange, 7, 90},
                            {240, ControlType::PitchBend, 0, 100}};
    return c;
}

int validation() {
    Composition c = baseSong();
    const StableId A = c.tracks[0].id, B = c.tracks[1].id;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));  // A
    const std::string tok = scope.token();
    auto refused = [&](const Composition& song, const ExpressionEdit& e, const char* code) {
        Composition t = song;
        const std::string b = toJson(t).dump();
        const Status s = applyExpressionEdit(t, e, scope);
        return !s.ok() && s.error().code == code && toJson(t).dump() == b;
    };
    CHECK(refused(c, drawEdit(A, controllerLane(0), {{0, 3}}, tok), "pianoroll.controller_reserved"));
    CHECK(refused(c, drawEdit(A, controllerLane(121), {{0, 3}}, tok), "pianoroll.controller_out_of_range"));
    CHECK(refused(c, drawEdit(A, controllerLane(11), {{0, 128}}, tok), "pianoroll.expression_value_out_of_range"));
    CHECK(refused(c, drawEdit(A, pitchBendLane(), {{0, -8193}}, tok), "pianoroll.expression_value_out_of_range"));
    CHECK(refused(c, drawEdit(A, sustainLane(), {{0, 64}}, tok), "pianoroll.expression_value_out_of_range"));  // sustain is 0 or 127
    ExpressionEdit bad = drawEdit(A, controllerLane(11), {{240, 1}, {120, 2}}, tok);
    CHECK(refused(c, bad, "pianoroll.expression_points_invalid"));
    bad = drawEdit(A, controllerLane(11), {{120, 1}}, tok);
    bad.to = bad.from;
    CHECK(refused(c, bad, "pianoroll.expression_points_invalid"));
    bad = drawEdit(A, articulationLane(), {{0, 1}}, tok);
    CHECK(refused(c, bad, "pianoroll.expression_points_invalid"));
    CHECK(refused(c, drawEdit(A, controllerLane(11), {{120, 50}}, tok), "pianoroll.edit_noop"));  // identical to existing
    CHECK(refused(c, drawEdit(B, controllerLane(11), {{0, 3}}, tok), "pianoroll.out_of_scope"));
    CHECK(refused(c, drawEdit(999999, controllerLane(11), {{0, 3}}, tok), "pianoroll.track_missing"));
    CHECK(refused(c, drawEdit(A, controllerLane(11), {{0, 3}}, "focus:0"), "pianoroll.scope_changed"));
    Composition locked = c;
    locked.tracks[0].locked = true;
    CHECK(refused(locked, drawEdit(A, controllerLane(11), {{0, 3}}, tok), "pianoroll.track_locked"));
    Composition lockedB = c;  // MG-5334: locked and outside the scope: the lock is the reason
    for (auto& t : lockedB.tracks)
        if (t.id == B) t.locked = true;
    CHECK(refused(lockedB, drawEdit(B, controllerLane(11), {{0, 3}}, tok), "pianoroll.track_locked"));
    // Accepted: draw CC 11 over [0, 241) -> the old 120 point replaced, CC 7 / bend / program / bank untouched.
    Composition w = c;
    const std::string before = toJson(c).dump();
    UndoHistory h;
    h.push(w, "start");
    const ExpressionEdit ok = drawEdit(A, controllerLane(11), {{0, 10}, {240, 30}}, tok);
    CHECK(ok.label() == "Draw CC 11 (2 points) on track " + std::to_string(A));
    CHECK(applyExpressionEdit(w, ok, scope).ok());
    h.push(w, ok.label());
    CHECK(controlsCanonical(w.tracks[0]));
    const std::vector<ControlEvent> want = {{0, ControlType::ProgramChange, 5, 0}, {0, ControlType::ControlChange, 0, 1},
                                            {0, ControlType::ControlChange, 11, 10}, {240, ControlType::ControlChange, 7, 90},
                                            {240, ControlType::ControlChange, 11, 30}, {240, ControlType::PitchBend, 0, 100}};
    CHECK(w.tracks[0].controls == want);
    CHECK(w.tracks[0].notes == c.tracks[0].notes);
    const Composition* undone = h.undo();
    CHECK(undone && toJson(*undone).dump() == before);
    // Erase.
    Composition e = c;
    CHECK(applyExpressionEdit(e, eraseEdit(A, controllerLane(7), 0, 1000, tok), scope).ok());
    CHECK(laneValues(e.tracks[0], controllerLane(7)).empty() && laneValues(e.tracks[0], controllerLane(11)).size() == 1);
    std::puts("validation: OK");
    return 0;
}

// Independent oracle of an accepted expression edit.
std::vector<ControlEvent> oracleControls(const std::vector<ControlEvent>& before, const ExpressionEdit& e) {
    auto matches = [&](const ControlEvent& ce) {
        switch (e.lane.kind) {
            case LaneKind::Sustain:
            case LaneKind::Controller: return ce.type == ControlType::ControlChange && ce.a == e.lane.controller;
            case LaneKind::PitchBend: return ce.type == ControlType::PitchBend;
            case LaneKind::ChannelPressure: return ce.type == ControlType::ChannelPressure;
            case LaneKind::Articulation: return false;
        }
        return false;
    };
    std::vector<ControlEvent> out;
    for (const auto& ce : before)
        if (!(matches(ce) && ce.tick >= e.from && ce.tick < e.to)) out.push_back(ce);
    for (const auto& p : e.points) {
        ControlEvent ce;
        ce.tick = p.tick;
        if (e.lane.kind == LaneKind::PitchBend) ce.type = ControlType::PitchBend;
        else if (e.lane.kind == LaneKind::ChannelPressure) ce.type = ControlType::ChannelPressure;
        else {
            ce.type = ControlType::ControlChange;
            ce.a = e.lane.controller;
        }
        ce.b = p.value;
        out.push_back(ce);
    }
    std::stable_sort(out.begin(), out.end(), [](const ControlEvent& a, const ControlEvent& b) {
        return a.tick != b.tick ? a.tick < b.tick : int(a.type) < int(b.type);
    });
    return out;
}

// Exported file check: per track, the channel controller events (B0/E0/D0/C0 after the initial program change) equal
// the song's controls in order, and at every tick controller events precede note-ons.
int exportMatches(const Composition& c) {
    const midi::SmfFile f = midi::compositionToSmf(c);
    auto reread = midi::readSmf(midi::writeSmf(f));
    CHECK(reread.ok());
    const auto& tracks = reread.value().tracks;
    CHECK(tracks.size() == c.tracks.size() + 1);
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& t = c.tracks[ti];
        std::vector<ControlEvent> got;
        bool skippedInitialProgram = false;
        // Version note (chore RP-178 F3-05, SMF export version 3): at tick 0 the bank select controls come first, then
        // the program, then the other controls (each group in score order); a tick-0 program change stored in the
        // controls replaces the track's initial program change.
        std::vector<ControlEvent> want = t.controls;
        auto zeroEnd = std::find_if(want.begin(), want.end(), [](const ControlEvent& ce) { return ce.tick != 0; });
        auto bankEnd = std::stable_partition(want.begin(), zeroEnd, [](const ControlEvent& ce) {
            return ce.type == ControlType::ControlChange && (ce.a == 0 || ce.a == 32);
        });
        auto pcEnd = std::stable_partition(bankEnd, zeroEnd, [](const ControlEvent& ce) { return ce.type == ControlType::ProgramChange; });
        const bool hasInitialProgram = ((t.channel & 0x0F) != kPercussionChannel || t.program != 0) && pcEnd == bankEnd;
        Tick lastNoteOnTick = -1;
        for (const auto& ev : tracks[ti + 1].events) {
            if (ev.isMeta() || ev.isSysEx()) continue;
            const int k = ev.kind();
            if (k == 0x90 && ev.data.size() > 1 && ev.data[1] > 0) lastNoteOnTick = ev.tick;
            if (k == 0xC0 && hasInitialProgram && !skippedInitialProgram && ev.tick == 0) {
                skippedInitialProgram = true;
                continue;
            }
            ControlEvent ce;
            ce.tick = ev.tick;
            if (k == 0xB0) ce = {ev.tick, ControlType::ControlChange, ev.data[0], ev.data[1]};
            else if (k == 0xE0) ce = {ev.tick, ControlType::PitchBend, 0, ((ev.data[1] << 7) | ev.data[0]) - 8192};
            else if (k == 0xD0) ce = {ev.tick, ControlType::ChannelPressure, 0, ev.data[0]};
            else if (k == 0xC0) ce = {ev.tick, ControlType::ProgramChange, ev.data[0], 0};
            else continue;
            CHECK(lastNoteOnTick < ev.tick);  // controllers before note-ons at equal ticks
            got.push_back(ce);
        }
        CHECK(got == want);
    }
    exporter::ProductionOptions opt;
    CHECK(exporter::buildProductionSmf(c, opt).ok());
    return 0;
}

int randomized() {
    Lcg rng{0x424};
    int applied = 0, refused = 0, noops = 0;
    const std::vector<ExpressionLane> lanes = {sustainLane(), controllerLane(1), controllerLane(11), controllerLane(7),
                                               pitchBendLane(), pressureLane(), controllerLane(0), controllerLane(98),
                                               controllerLane(121)};
    while (applied < 2000) {
        Composition c = baseSong();
        for (auto& t : c.tracks) {
            for (int i = 0; i < int(rng.range(0, 8)); ++i) {
                const Tick tick = Tick(rng.range(0, 16)) * 60;
                const int kind = int(rng.range(0, 3));
                if (kind == 0) t.controls.push_back({tick, ControlType::ControlChange, int(rng.range(1, 12)), int(rng.range(0, 127))});
                else if (kind == 1) t.controls.push_back({tick, ControlType::PitchBend, 0, int(rng.range(-8192, 8191))});
                else if (kind == 2) t.controls.push_back({tick, ControlType::ChannelPressure, 0, int(rng.range(0, 127))});
                else t.controls.push_back({tick, ControlType::ControlChange, 64, rng.range(0, 1) ? 127 : 0});
            }
            for (int i = 0; i < int(rng.range(0, 6)); ++i) t.notes.push_back(fxNote(c, Tick(rng.range(0, 16)) * 60, 120, int(rng.range(50, 70))));
            t.sortEvents();
        }
        const Scene sc = Scene::build(c).value();
        LayerOrder order = LayerOrder::fromScene(sc);
        order.active = c.tracks[std::size_t(rng.range(0, 1))].id;
        const EditScope scope = focusScope(c, order);
        const StableId target = order.active;
        for (int step = 0; step < 6; ++step) {
            const ExpressionLane lane = lanes[std::size_t(rng.range(0, std::int64_t(lanes.size()) - 1))];
            ExpressionEdit e;
            if (rng.range(0, 4) == 0) {
                const Tick a = Tick(rng.range(0, 16)) * 60, b = a + Tick(rng.range(1, 600));
                e = eraseEdit(target, lane, a, b, scope.token());
            } else {
                const Tick t0 = Tick(rng.range(0, 1000)), t1 = Tick(rng.range(0, 1000));
                e = drawEdit(target, lane, drawLine(lane, t0, int(rng.range(lane.minValue() - 10, lane.maxValue() + 10)), t1,
                                                    int(rng.range(lane.minValue() - 10, lane.maxValue() + 10)), stepOf(Tick(rng.range(1, 4)) * 60)),
                             scope.token());
            }
            const std::string before = toJson(c).dump();
            Track* tr = c.findTrack(target);
            const std::vector<ControlEvent> want = oracleControls(tr->controls, e);
            const std::vector<Note> notesBefore = tr->notes;
            const bool policyOk = checkLane(lane).ok();
            Composition w = c;
            UndoHistory h;
            h.push(w, "start");
            const Status s = applyExpressionEdit(w, e, scope);
            if (!policyOk) {
                CHECK(!s.ok() && (s.error().code == "pianoroll.controller_reserved" || s.error().code == "pianoroll.controller_out_of_range"));
                CHECK(toJson(w).dump() == before);
                ++refused;
                continue;
            }
            if (want == tr->controls) {
                CHECK(!s.ok() && s.error().code == "pianoroll.edit_noop" && toJson(w).dump() == before);
                ++noops;
                continue;
            }
            CHECK(s.ok());
            h.push(w, e.label());
            const Track* wt = w.findTrack(target);
            CHECK(wt->controls == want);
            CHECK(controlsCanonical(*wt));
            CHECK(wt->notes == notesBefore);
            for (const auto& o : c.tracks)
                if (o.id != target) CHECK(*w.findTrack(o.id) == o);  // other tracks untouched
            if (exportMatches(w) != 0) return 1;
            const Composition* undone = h.undo();
            CHECK(undone && toJson(*undone).dump() == before);
            c = w;  // continue the sequence on the edited song
            ++applied;
        }
    }
    std::printf("randomized: %d edits applied (canonical order, oracle, export order, undo), %d refused by the controller policy, %d no-ops\n",
                applied, refused, noops);
    CHECK(refused > 200 && noops >= 0);
    return 0;
}

int changeCount(const Track& t) {
    std::vector<const Note*> ns;
    for (const auto& n : t.notes) ns.push_back(&n);
    std::stable_sort(ns.begin(), ns.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
    int count = 0;
    bool have = false;
    Articulation state = Articulation::Normal;
    for (std::size_t i = 0; i < ns.size();) {
        const Tick start = ns[i]->start;
        const Articulation art = ns[i]->articulation;
        while (i < ns.size() && ns[i]->start == start) ++i;
        if (have && art == state) continue;
        have = true;
        state = art;
        ++count;
    }
    return count;
}

int articulation() {
    Lcg rng{0x4240};
    int edits = 0;
    for (int round = 0; round < 300; ++round) {
        Composition c;
        fxTrack(c, "A");
        c.tracks[0].channel = 0;
        for (int i = 0; i < 12; ++i) c.tracks[0].notes.push_back(fxNote(c, Tick(i) * 240 + 480, 200, int(rng.range(50, 70))));
        const StableId A = c.tracks[0].id;
        const Scene sc = Scene::build(c).value();
        const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));
        for (int k = 0; k < 4; ++k) {
            NoteEdit e;
            e.kind = EditKind::ArticulationSet;
            e.scopeToken = scope.token();
            e.articulation = Articulation(rng.range(0, 5));
            for (const auto& n : c.tracks[0].notes)
                if (rng.range(0, 2) == 0) e.targets.push_back({n.id, A});
            if (e.targets.empty()) continue;
            Composition w = c;
            const Status s = applyEdit(w, e, scope);
            bool anyChange = false;
            for (const auto& t : e.targets)
                for (const auto& n : c.tracks[0].notes)
                    if (n.id == t.noteId && n.articulation != e.articulation) anyChange = true;
            if (!anyChange) {
                CHECK(!s.ok() && s.error().code == "pianoroll.edit_noop");
                continue;
            }
            CHECK(s.ok());
            for (std::size_t i = 0; i < c.tracks[0].notes.size(); ++i) {
                Note expect = c.tracks[0].notes[i];
                for (const auto& t : e.targets)
                    if (t.noteId == expect.id) expect.articulation = e.articulation;
                CHECK(w.tracks[0].notes[i] == expect);  // only articulation changes
            }
            c = w;
            ++edits;
        }
        CHECK(c.tracks[0].controls.empty());
        const int changes = changeCount(c.tracks[0]);
        for (const char* profile : {"keyswitch-basic", "cc-basic"}) {
            exporter::ProductionOptions opt;
            opt.articulation = exporter::builtinArticulationMap(profile, c.timeMap.ppq()).value();
            auto p = exporter::buildProductionSmf(c, opt);
            CHECK(p.ok());
            const auto& st = p.value().stems[0];
            if (std::string(profile) == "keyswitch-basic") CHECK(st.keyswitchCount == changes);
            else CHECK(st.articulationEvents == changes);
        }
    }
    // Locked note refused.
    Composition c;
    fxTrack(c, "A");
    c.tracks[0].notes = {fxNote(c, 0, 240, 60)};
    c.tracks[0].notes[0].locked = true;
    const Scene sc = Scene::build(c).value();
    const EditScope scope = focusScope(c, LayerOrder::fromScene(sc));
    NoteEdit e;
    e.kind = EditKind::ArticulationSet;
    e.scopeToken = scope.token();
    e.articulation = Articulation::Staccato;
    e.targets = {{c.tracks[0].notes[0].id, c.tracks[0].id}};
    CHECK(e.label() == "Set articulation of 1 note in 1 track");
    Composition w = c;
    const Status s = applyEdit(w, e, scope);
    CHECK(!s.ok() && s.error().code == "pianoroll.note_locked" && w.tracks[0] == c.tracks[0]);
    std::printf("articulation: %d edits; keyswitch and controller articulation counts equal the independent change count\n", edits);
    CHECK(edits > 500);
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_expression_check) {
    if (policy() != 0) return 1;
    if (drawing() != 0) return 1;
    if (validation() != 0) return 1;
    if (randomized() != 0) return 1;
    if (articulation() != 0) return 1;
    std::printf("pianoroll_expression_check: OK\n");
    return 0;
}
