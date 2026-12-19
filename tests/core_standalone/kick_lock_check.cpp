// MG-3762 Qt-free check: the kick/bass lock as an edit that never drops notes (gen::lockBassToKick). Planted tracks at
// PPQ 480: onsets within the window move onto kicks (AC-1), the bass note count, pitches and velocities are unchanged
// (AC-2), notes outside the window and the drum track are untouched (AC-3), plus the tie, order, length and refusal rules.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/rhythm_guide.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

Note note(Tick start, Tick dur, int pitch, int vel = 90) {
    Note n;
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}
Track drumsWith(const std::vector<Tick>& kicks, int pitch = 36) {
    Track t;
    t.name = "DRUMS";
    for (Tick k : kicks) t.notes.push_back(note(k, 60, pitch, 100));
    t.notes.push_back(note(480, 60, 42, 70));  // a hat on beat 2: never a kick
    return t;
}
}  // namespace

MG_TEST_MAIN(kick_lock_check) {
    constexpr int ppq = 480;
    // ---- AC-1..AC-3: the planted groove ----
    {
        Track drums = drumsWith({0, 960, 1920});
        const Track drumsBefore = drums;
        Track bass;
        bass.name = "BASS";
        bass.notes = {note(20, 400, 36, 80),    // 20 ticks after beat 1: moves to 0
                      note(700, 200, 38, 81),   // between kicks, 260 away: untouched
                      note(960, 300, 40, 82),   // on the kick of beat 3: stays
                      note(1720, 150, 41, 83)}; // 200 before the kick at 1920: outside a window of 30
        const Track before = bass;
        auto r = gen::lockBassToKick(bass, drums, ppq, {30, {35, 36}});
        check(r.ok(), "groove locks");
        if (r.ok()) {
            const auto& rep = r.value();
            check(rep.window == 30 && rep.bassNotes == 4, "window and count reported");
            check(rep.onKickBefore == 1 && rep.onKickAfter == 2, "on-kick 1/4 -> 2/4");
            check(rep.moved.size() == 1 && rep.moved[0].index == 0 && rep.moved[0].from == 20 && rep.moved[0].to == 0, "one move 20 -> 0");
        }
        check(bass.notes.size() == before.notes.size(), "AC-2 count unchanged");
        for (std::size_t i = 0; i < bass.notes.size(); ++i)
            check(bass.notes[i].pitch == before.notes[i].pitch && bass.notes[i].velocity == before.notes[i].velocity, "AC-2 pitch and velocity kept");
        check(bass.notes[0].start == 0 && bass.notes[0].end() == before.notes[0].end(), "moved note keeps its end");
        check(bass.notes[1] == before.notes[1] && bass.notes[2] == before.notes[2] && bass.notes[3] == before.notes[3], "AC-3 others untouched");
        check(drums == drumsBefore, "AC-3 drum track untouched");
        // determinism and idempotence
        Track again = before;
        auto r2 = gen::lockBassToKick(again, drums, ppq, {30, {35, 36}});
        check(r2.ok() && again == bass, "deterministic");
        auto r3 = gen::lockBassToKick(again, drums, ppq, {30, {35, 36}});
        check(r3.ok() && r3.value().moved.empty() && again == bass, "a second lock moves nothing");
    }
    // ---- two candidates for one kick: the nearer moves; tie goes to the earlier note ----
    {
        Track drums = drumsWith({960});
        Track bass;
        bass.notes = {note(940, 10, 36), note(970, 200, 36)};
        auto r = gen::lockBassToKick(bass, drums, ppq, {30, {36}});
        check(r.ok() && r.value().moved.size() == 1 && r.value().moved[0].index == 1, "nearer (10) beats 20");
        Track tie;
        tie.notes = {note(950, 5, 36), note(970, 200, 36)};
        // 950 -> 960 would sit between 970? prev none, next 970: 960 < 970 so allowed.
        auto t = gen::lockBassToKick(tie, drums, ppq, {30, {36}});
        check(t.ok() && t.value().moved.size() == 1 && t.value().moved[0].index == 0 && tie.notes[0].start == 960, "tie goes to the earlier note");
        check(tie.notes[0].duration == 5, "end before the new start: length kept");
    }
    // ---- one note between two kicks: the nearer kick takes it; tie goes to the earlier kick ----
    {
        Track drums = drumsWith({940, 1000});
        Track bass;
        bass.notes = {note(970, 100, 36)};
        auto r = gen::lockBassToKick(bass, drums, ppq, {40, {36}});
        check(r.ok() && bass.notes[0].start == 940, "equal distance: earlier kick");
        Track b2;
        b2.notes = {note(975, 100, 36)};
        auto r2 = gen::lockBassToKick(b2, drums, ppq, {40, {36}});
        check(r2.ok() && b2.notes[0].start == 1000, "nearer kick wins");
    }
    // ---- order guard: a move that would pass another onset is skipped ----
    {
        Track drums = drumsWith({1000});
        Track bass;
        bass.notes = {note(1020, 100, 36), note(1010, 5, 38)};  // index 0 at 1020 nearer? 1010 is nearer (10) and moves
        auto r = gen::lockBassToKick(bass, drums, ppq, {30, {36}});
        check(r.ok() && r.value().moved.size() == 1 && r.value().moved[0].index == 1 && bass.notes[0].start == 1020, "nearest moves, the other stays");
        Track crossing;
        crossing.notes = {note(985, 10, 36), note(1015, 100, 36)};  // kicks at 1000: 985 and 1015 tie, earlier (985) moves
        auto c = gen::lockBassToKick(crossing, drums, ppq, {30, {36}});
        check(c.ok() && crossing.notes[0].start == 1000 && crossing.notes[1].start == 1015, "tie between notes: earlier moves");
        Track blocked;
        blocked.notes = {note(1020, 100, 36), note(990, 10, 38), note(1010, 10, 40)};  // nearest 990/1010 tie -> 990; fine
        auto b = gen::lockBassToKick(blocked, drums, ppq, {30, {36}});
        check(b.ok() && b.value().moved.size() == 1 && blocked.notes[1].start == 1000, "a move between neighbours is kept");
        Track pass;
        pass.notes = {note(1025, 100, 36), note(1003, 10, 38)};  // kicks 1000 and 1030 handled separately below
        Track drums2 = drumsWith({1000, 1030});
        auto p = gen::lockBassToKick(pass, drums2, ppq, {30, {36}});
        check(p.ok() && pass.notes[1].start == 1000 && pass.notes[0].start == 1030, "both onsets lock in order");
        Track cross;
        cross.notes = {note(1029, 10, 36), note(1031, 10, 38)};  // kick 1000: nearest 1029 (29); kick 1030: nearest 1029 (1)
        auto x = gen::lockBassToKick(cross, drums2, ppq, {30, {36}});
        check(x.ok() && cross.notes[0].start == 1030 - 0 && cross.notes[1].start == 1031, "a note is claimed once (nearer kick)");
        Track over;
        over.notes = {note(1028, 10, 36), note(1029, 10, 38)};  // kick 1030 claims 1029 (1); kick 1000 claims 1028 (28): 1000 < 1029 ok
        auto o = gen::lockBassToKick(over, drums2, ppq, {30, {36}});
        check(o.ok() && over.notes[0].start == 1000 && over.notes[1].start == 1030, "two kicks, two notes");
        Track guard;
        guard.notes = {note(1010, 10, 36), note(1005, 10, 38)};  // kick 1030 claims 1010 (20); 1005 is nearer 1000 (5)
        auto g = gen::lockBassToKick(guard, drums2, ppq, {30, {36}});
        check(g.ok() && guard.notes[1].start == 1000 && guard.notes[0].start == 1030, "kick-wise moves keep the order");
        Track never;
        never.notes = {note(1012, 10, 36), note(1020, 10, 38)};  // two kicks want the same note
        Track drums3 = drumsWith({1000, 1015});
        auto nv = gen::lockBassToKick(never, drums3, ppq, {30, {36}});
        // kick 1000: nearest 1012 (12); kick 1015: nearest 1012 (3) -> 1012 belongs to 1015; 1020 -> no kick claims it
        check(nv.ok() && never.notes[0].start == 1015 && never.notes[1].start == 1020, "a skipped kick takes no second choice");
    }
    // ---- a pitch-38 kick map; the default window is a 32nd note ----
    {
        Track drums = drumsWith({0}, 38);
        Track bass;
        bass.notes = {note(50, 100, 36), note(70, 100, 36)};
        auto none = gen::lockBassToKick(bass, drums, ppq);
        check(!none.ok() && none.error().code == "kick_lock.no_kicks", "pitch 38 is no kick by default");
        auto r = gen::lockBassToKick(bass, drums, ppq, {-1, {38}});
        check(r.ok() && r.value().window == 60 && bass.notes[0].start == 0 && bass.notes[1].start == 70, "default window 60 at PPQ 480");
    }
    // ---- refusals change nothing ----
    {
        Track drums = drumsWith({0});
        Track bass;
        bass.notes = {note(10, 100, 36)};
        const Track before = bass;
        auto w0 = gen::lockBassToKick(bass, drums, ppq, {0, {36}});
        auto wBig = gen::lockBassToKick(bass, drums, ppq, {481, {36}});
        auto p = gen::lockBassToKick(bass, drums, ppq, {30, {}});
        auto p2 = gen::lockBassToKick(bass, drums, ppq, {30, {128}});
        check(!w0.ok() && w0.error().code == "kick_lock.bad_window", "window 0 refused");
        check(!wBig.ok() && wBig.error().code == "kick_lock.bad_window", "window over a beat refused");
        check(!p.ok() && p.error().code == "kick_lock.bad_pitch" && !p2.ok(), "bad pitches refused");
        check(bass == before, "refusals change nothing");
    }
    if (failures) {
        std::printf("kick_lock_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("kick_lock_check: OK\n");
    return 0;
}
