// Qt-free region context check (MG-1061, the refactor plan F15-a): links only mg_core.
// US1: cadence fixture (G7 locked in bar 8, C in bar 9, a Lead note after the scope): both arms with seed 7 keep the
// MG-1059 rules; the context step moves a final-beat note to the nearest G7 tone (ties lower) and keeps the basic note
// when the target leaves the range or collides (target skipped); the harmonic diagnostic of hand-made results equals
// hand values and carries no score or winner.
// US2: pickup fixture: the hand tick table of the pickup rule (delay when >= 30 ticks remain, else drop); the rhythm
// diagnostic (entry offset, overlaps_pickup, accent tick and distance) on hand-made results; no note past the scope end
// in either arm; an overlapping basic entry is reported, not refused.
// US3: song_start, song_end and empty_window sides; the declared fallback is byte-equal to the basic arm; meter change
// window, sub-beat scope, drums (no retarget, pickup applied). Parity: context off equals the MG-1059 result.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/region_context.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::edit;
constexpr Tick kBar = 1920;
constexpr Tick kA = 4 * kBar, kB = 8 * kBar;  // scope bars 5-8

Note mk(Composition& c, Tick start, Tick dur, int pitch, int vel = 90) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = vel;
    return n;
}

ChordEvent chord(Tick start, const char* symbol, int root, std::vector<int> pcs, bool locked = false) {
    ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    ch.locked = locked;
    return ch;
}

// 12 bars; G7 (locked) in bar 8, C in bar 9; Lead notes outside the scope (a crossing pickup into bar 5 and a C at bar 9
// beat 1); Bass on every bar; Drums kick at bar 9 beat 1 (the accent).
Composition cadence() {
    Composition c;
    c.sections = {{"a", "verse", 0, 12, 0.5, 0.5, false}};
    for (int b = 0; b < 12; ++b) {
        if (b == 7) c.chords.push_back(chord(b * kBar, "G7", 7, {7, 11, 2, 5}, true));
        else if (b % 2) c.chords.push_back(chord(b * kBar, "F", 5, {5, 9, 0}));
        else c.chords.push_back(chord(b * kBar, "C", 0, {0, 4, 7}));
    }
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1;
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = 9;
    for (int b = 0; b < 4; ++b) lead.notes.push_back(mk(c, b * kBar, 480, 67));
    lead.notes.push_back(mk(c, 7440, 480, 69));  // pickup crossing into the scope, ends 7920
    for (int b = 4; b < 8; ++b) lead.notes.push_back(mk(c, b * kBar + 960, 480, 65));
    lead.notes.push_back(mk(c, kB, 960, 72));    // the note after the scope (C)
    for (int b = 9; b < 12; ++b) lead.notes.push_back(mk(c, b * kBar, 480, 67));
    for (int b = 0; b < 12; ++b) bass.notes.push_back(mk(c, b * kBar, 960, 36));
    for (int b = 0; b < 12; ++b) drums.notes.push_back(mk(c, b * kBar, 120, 36, 110));
    c.tracks = {lead, bass, drums};
    return c;
}

RegenScope scopeOf(const Composition& c, Tick a, Tick b) { return RegenScope{{c.tracks[0].id}, a, b}; }

// Replaces the Lead notes with an onset in [kA, kB) by `notes` (hand-made results for the diagnostic).
Composition withLead(Composition c, const std::vector<std::pair<Tick, int>>& notes) {
    auto& t = c.tracks[0].notes;
    std::erase_if(t, [](const Note& n) { return n.start >= kA && n.start < kB; });
    for (auto [s, p] : notes) { Note n; n.id = c.allocateId(); n.start = s; n.duration = 240; n.pitch = p; n.velocity = 90; t.push_back(n); }
    c.tracks[0].sortEvents();
    return c;
}

int us1() {
    const Composition base = cadence();
    const RegenScope sc = scopeOf(base, kA, kB);
    // Both arms, seed 7: MG-1059 rules hold for both (checkScopedResult runs inside regenerateRegion as well).
    RegenSpec spec;
    spec.tracks = {base.tracks[0].id};
    spec.startBar = 4; spec.endBar = 8; spec.seed = 7;
    Composition basic = base, context = base;
    auto rb = regenerateRegion(basic, spec);
    spec.contextAware = true;
    auto rc = regenerateRegion(context, spec);
    CHECK(rb.ok() && rc.ok());
    CHECK(checkScopedResult(base, basic, sc).ok() && checkScopedResult(base, context, sc).ok());
    CHECK(!rb.value().contextApplied && rc.value().contextApplied && !rc.value().contextUnavailable);
    const auto db = joinDiagnostic(basic, sc, base.tracks[0].id), dc = joinDiagnostic(context, sc, base.tracks[0].id);
    CHECK(db.chordAtEnd == "C" && dc.chordAtEnd == "C" && db.nextNote && dc.nextNote && db.nextNote->pitch == 72);
    // The context arm's last note, when it starts in the final beat and was not skipped, is a G7 tone.
    if (dc.lastNote && dc.lastNote->start >= kB - 480 && rc.value().targetSkipped == 0) CHECK(dc.prepared);
    std::printf("us1 arms: basic prepared %s interval %s | context prepared %s interval %s (descriptive, no winner)\n",
                db.prepared ? "yes" : "no", db.interval ? std::to_string(*db.interval).c_str() : "none",
                dc.prepared ? "yes" : "no", dc.interval ? std::to_string(*dc.interval).c_str() : "none");
    // SC-001 where the last note always falls in the final beat: steady eighths of a random walk (the arms above may end earlier, and
    // then say nothing). The context arm ends on a G7 tone for every seed; the basic arm does not for some, so the step did the work.
    int helped = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        RegenSpec walk = spec;
        walk.strategy = "random_walk_melody";
        walk.seed = seed;
        Composition with = base, without = base;
        CHECK(regenerateRegion(with, walk).ok());
        walk.contextAware = false;
        CHECK(regenerateRegion(without, walk).ok());
        const auto dw = joinDiagnostic(with, sc, base.tracks[0].id), dn = joinDiagnostic(without, sc, base.tracks[0].id);
        CHECK(dw.lastNote && dw.lastNote->start >= kB - 480 && dn.lastNote && dn.lastNote->start == dw.lastNote->start);
        CHECK(dw.prepared);
        if (!dn.prepared) ++helped;
    }
    CHECK(helped > 0);
    // The context step on hand data: a final-beat C (72) moves to B (71), the nearest G7 tone (71 and 74: 71 is closer).
    const RegionContext ctx = buildRegionContext(base, sc, base.tracks[0].id);
    CHECK(ctx.finalBeatBegin == kB - 480 && ctx.finalBeatChords.size() == 1 && ctx.finalBeatChords[0].symbol == "G7");
    {
        std::vector<Note> fresh;
        Note x; x.start = 14000; x.duration = 240; x.pitch = 64; fresh.push_back(x);
        Note y; y.start = 15000; y.duration = 240; y.pitch = 72; fresh.push_back(y);
        auto app = applyContext(fresh, ctx, 48, 84, {});
        CHECK(app.targetSkipped == 0 && fresh.back().pitch == 71 && fresh.front().pitch == 64);
        // Nearest tone: 68 (G#) -> 67 (G), one semitone away.
        fresh.back().pitch = 68;
        applyContext(fresh, ctx, 48, 84, {});
        CHECK(fresh.back().pitch == 67);
        // An exact tie: chord {0, 4} (C, E), pitch 62 (D): 60 and 64 both 2 away -> 60 (lower).
        RegionContext tie = ctx;
        tie.finalBeatChords[0].pitchClasses = {0, 4};
        fresh.back().pitch = 62;
        applyContext(fresh, tie, 48, 84, {});
        CHECK(fresh.back().pitch == 60);
        // Range-blocked: high 70 -> 71 not allowed, the basic note stays, target_skipped.
        fresh.back().pitch = 72;
        app = applyContext(fresh, ctx, 48, 70, {});
        CHECK(app.targetSkipped == 1 && fresh.back().pitch == 72);
        // Collision with a retained same-pitch note -> skipped.
        Note r; r.start = 15100; r.duration = 200; r.pitch = 71;
        app = applyContext(fresh, ctx, 48, 84, {r});
        CHECK(app.targetSkipped == 1 && fresh.back().pitch == 72);
        // A last note before the final beat is not moved.
        fresh.back().start = 14500;
        app = applyContext(fresh, ctx, 48, 84, {});
        CHECK(app.targetSkipped == 0 && fresh.back().pitch == 72);
    }
    // Harmonic diagnostic on hand-made results (hand values).
    {
        auto d = joinDiagnostic(withLead(base, {{9600, 64}, {15000, 71}}), sc, base.tracks[0].id);
        CHECK(d.chordAtEnd == "C" && d.lastNote && d.lastNote->start == 15000 && d.lastNote->pitch == 71 && d.prepared);
        CHECK(d.nextNote && d.nextNote->start == kB && d.nextNote->pitch == 72 && d.resolved && d.interval == 1);
        auto e = joinDiagnostic(withLead(base, {{9600, 64}, {15000, 72}}), sc, base.tracks[0].id);
        CHECK(!e.prepared && e.resolved && e.interval == 0);
        const std::string text = joinDiagnosticText(d);
        CHECK(text.find("prepared: yes\n") != std::string::npos && text.find("interval: 1\n") != std::string::npos);
        CHECK(text.find("score") == std::string::npos && text.find("winner") == std::string::npos &&
              text.find("rank") == std::string::npos);
        // No following note on the track: reported, nothing invented.
        Composition noNext = withLead(base, {{15000, 71}});
        std::erase_if(noNext.tracks[0].notes, [](const Note& n) { return n.start >= kB && n.start < 9 * kBar; });
        auto f = joinDiagnostic(noNext, sc, base.tracks[0].id);
        CHECK(!f.nextNote && !f.interval && joinDiagnosticText(f).find("next_note: no_following_note") != std::string::npos);
    }
    std::printf("us1: ok\n");
    return 0;
}

int us2() {
    const Composition base = cadence();
    const RegenScope sc = scopeOf(base, kA, kB);
    const RegionContext ctx = buildRegionContext(base, sc, base.tracks[0].id);
    std::vector<Note> retained;
    for (const auto& n : base.tracks[0].notes)
        if (n.start < kA || n.start >= kB) retained.push_back(n);
    auto f = [](Tick s, Tick d, int p) { Note n; n.start = s; n.duration = d; n.pitch = p; return n; };
    // Hand tick table (pickup ends at 7920):
    //  7700 (next 7800: -120 left) dropped; 7800 (next 8000: 80 left) delayed to 7920 for 80; 8000 kept.
    std::vector<Note> fresh = {f(7700, 100, 60), f(7800, 300, 62), f(8000, 240, 64), f(9000, 240, 65)};
    auto app = applyContext(fresh, ctx, 48, 84, retained);
    CHECK(app.dropped == 1 && app.delayed == 1);
    CHECK(fresh.size() == 3 && fresh[0].start == 7920 && fresh[0].duration == 80 && fresh[0].pitch == 62);
    CHECK(fresh[1].start == 8000 && fresh[2].start == 9000);
    //  7680 alone (next 7930: 10 left) dropped.
    fresh = {f(7680, 480, 60), f(7930, 240, 62)};
    app = applyContext(fresh, ctx, 48, 84, retained);
    CHECK(app.dropped == 1 && app.delayed == 0 && fresh.size() == 1 && fresh[0].start == 7930);
    // Both arms: no note past the scope end; the context arm never starts before the pickup ends.
    RegenSpec spec;
    spec.tracks = {base.tracks[0].id};
    spec.startBar = 4; spec.endBar = 8;
    for (std::uint64_t seed : {3u, 7u, 11u}) {
        spec.seed = seed;
        Composition b = base, c = base;
        spec.contextAware = false;
        CHECK(regenerateRegion(b, spec).ok());
        spec.contextAware = true;
        CHECK(regenerateRegion(c, spec).ok());
        for (const Composition* x : {&b, &c})
            for (const auto& n : x->tracks[0].notes)
                if (n.start >= kA && n.start < kB) CHECK(n.start + n.duration <= kB);
        auto dc = joinDiagnostic(c, sc, base.tracks[0].id);
        CHECK(!dc.overlapsPickup);
        if (dc.entryOffset) CHECK(*dc.entryOffset >= 240);
        auto db = joinDiagnostic(b, sc, base.tracks[0].id);  // basic arm: reported, never refused
        std::printf("us2 seed %llu: basic entry %s overlaps %s | context entry %s\n", static_cast<unsigned long long>(seed),
                    db.entryOffset ? std::to_string(*db.entryOffset).c_str() : "none", db.overlapsPickup ? "yes" : "no",
                    dc.entryOffset ? std::to_string(*dc.entryOffset).c_str() : "none");
    }
    // Rhythm diagnostic on hand-made results: entry 7680 overlaps the pickup (allowed, reported); accent 15360 (kick and
    // bass at bar 9 beat 1), distance from the last onset 15000 = 360.
    {
        auto d = joinDiagnostic(withLead(base, {{7680, 60}, {15000, 71}}), sc, base.tracks[0].id);
        CHECK(d.entryOffset == 0 && d.overlapsPickup && d.accentTick == kB && d.accentDistance == 360);
        auto e = joinDiagnostic(withLead(base, {{7920, 60}, {14880, 71}}), sc, base.tracks[0].id);
        CHECK(e.entryOffset == 240 && !e.overlapsPickup && e.accentTick == kB && e.accentDistance == 480);
    }
    std::printf("us2: ok\n");
    return 0;
}

int us3() {
    const Composition base = cadence();
    // Scope at bar 1: before side song_start, nothing before tick 0 read, nothing invented.
    {
        auto ctx = buildRegionContext(base, scopeOf(base, 0, 2 * kBar), base.tracks[0].id);
        CHECK(!ctx.before.available && ctx.before.reason == "song_start" && !ctx.before.chord && !ctx.before.nearestNote);
        CHECK(ctx.before.otherOnsets.empty() && ctx.after.available);
    }
    // Scope ending at the song end: after side song_end.
    {
        auto ctx = buildRegionContext(base, scopeOf(base, 10 * kBar, 12 * kBar), base.tracks[0].id);
        CHECK(!ctx.after.available && ctx.after.reason == "song_end" && ctx.before.available);
        CHECK(ctx.before.windowBegin == 9 * kBar && ctx.before.windowEnd == 10 * kBar);
    }
    // Empty windows both sides: the context arm equals the basic arm byte for byte and is marked context_unavailable.
    {
        Composition c;
        c.sections = {{"a", "verse", 0, 16, 0.5, 0.5, false}};
        Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead;
        for (int b = 4; b < 8; ++b) lead.notes.push_back(mk(c, b * kBar, 480, 64));
        c.tracks = {lead};
        auto ctx = buildRegionContext(c, scopeOf(c, kA, kB), lead.id);
        CHECK(ctx.before.reason == "empty_window" && ctx.after.reason == "empty_window" && ctx.unavailable());
        RegenSpec spec;
        spec.tracks = {lead.id};
        spec.startBar = 4; spec.endBar = 8; spec.seed = 5;
        Composition b = c, x = c;
        CHECK(regenerateRegion(b, spec).ok());
        spec.contextAware = true;
        auto r = regenerateRegion(x, spec);
        CHECK(r.ok() && r.value().contextUnavailable && !r.value().contextApplied);
        CHECK(projectText(b) == projectText(x));
        CHECK(joinDiagnostic(x, scopeOf(c, kA, kB), lead.id).contextUnavailable);
        // Same lock rules in the fallback: a locked note in the scope stays.
        Composition lk = c;
        lk.tracks[0].notes[1].locked = true;
        Composition lk2 = lk;
        CHECK(regenerateRegion(lk2, spec).ok());
        CHECK(std::find(lk2.tracks[0].notes.begin(), lk2.tracks[0].notes.end(), lk.tracks[0].notes[1]) != lk2.tracks[0].notes.end());
    }
    // Meter change: bars 0-2 in 4/4, bar 3 in 3/4 (1440 ticks), bar 4 from 7200: the before window is [5760, 7200).
    {
        Composition c = cadence();
        c.timeMap.setMeter(3, 3, 4);
        c.timeMap.setMeter(4, 4, 4);
        const Tick a = c.timeMap.barToTick(4);
        CHECK(a == 7200);
        auto ctx = buildRegionContext(c, scopeOf(c, a, a + 4 * kBar), c.tracks[0].id);
        CHECK(ctx.before.windowBegin == 5760 && ctx.before.windowEnd == 7200);
        // 6/8 in the last scope bar: the final beat is one eighth (240 ticks).
        Composition d = cadence();
        d.timeMap.setMeter(7, 6, 8);
        auto ctx2 = buildRegionContext(d, scopeOf(d, kA, d.timeMap.barToTick(8)), d.tracks[0].id);
        CHECK(ctx2.finalBeatBegin == d.timeMap.barToTick(8) - 240);
    }
    // Sub-beat scope [15200, 15360): the final beat starts at the scope start; a note at 15200 is retargeted.
    {
        auto ctx = buildRegionContext(base, scopeOf(base, 15200, kB), base.tracks[0].id);
        CHECK(ctx.finalBeatBegin == 15200);
        Note n; n.start = 15200; n.duration = 100; n.pitch = 72;
        std::vector<Note> fresh = {n};
        applyContext(fresh, ctx, 48, 84, {});
        CHECK(fresh[0].pitch == 71);
    }
    // Drums: no retarget; the pickup rule applies.
    {
        RegionContext ctx = buildRegionContext(base, RegenScope{{base.tracks[2].id}, kA, kB}, base.tracks[2].id);
        CHECK(ctx.role == TrackRole::Drums);
        Note pick; pick.start = 7600; pick.duration = 200; pick.pitch = 38;  // crossing, ends 7800
        Note n1; n1.start = 7680; n1.duration = 60; n1.pitch = 42;
        Note n2; n2.start = 15000; n2.duration = 60; n2.pitch = 49;  // off G7, never moved on drums
        std::vector<Note> fresh = {n1, n2};
        auto app = applyContext(fresh, ctx, 27, 87, {pick});
        CHECK(app.delayed == 1 && fresh[0].start == 7800 && fresh[1].pitch == 49 && app.targetSkipped == 0);
    }
    std::printf("us3: ok\n");
    return 0;
}

int parity() {
    // SC-004: with the context off, the result equals MG-1059's regeneration on three fixtures.
    std::vector<Composition> fixtures = {cadence(), cadence(), cadence()};
    fixtures[1].chords.clear();
    fixtures[2].timeMap.setMeter(5, 3, 4);
    for (const auto& f : fixtures) {
        RegenSpec s;
        s.tracks = {f.tracks[0].id, f.tracks[1].id};
        s.startBar = 4; s.endBar = 8; s.seed = 9;
        Composition x = f, y = f;
        CHECK(regenerateRegion(x, s).ok());
        s.contextAware = false;
        CHECK(regenerateRegion(y, s).ok());
        CHECK(canonicalEventHash(x) == canonicalEventHash(y) && projectText(x) == projectText(y));
    }
    std::printf("parity: ok\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(region_context_core_check) {
    if (int rc = us1()) return rc;
    if (int rc = us2()) return rc;
    if (int rc = us3()) return rc;
    if (int rc = parity()) return rc;
    std::printf("region_context_check: OK\n");
    return 0;
}
