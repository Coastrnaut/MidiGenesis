// Qt-free motif continuity and constraint conflict check (MG-1062, the refactor plan F15-b): links only mg_core.
// The motif oracle below is written from the spec (FR-003), not from src/generators/motif_context.cpp: it reads notes
// only, never the report.
// US1: a 4-note hook in bar 1; bars 2-3 regenerated with the context arm and motif: the first 4 in-region notes carry the
// hook's onset offsets, lengths and pitch steps, at least one in-region pitch differs from the base; a planted altered
// result with the same report is not a match; no hook -> motif unavailable (no_hook), nothing invented.
// The other reasons are named too: song_start, empty_window, no_fresh_notes; with fewer fresh notes than the hook has, only they are placed.
// US2: a 3-semitone register refuses the 12-semitone motif (regen.context_conflict, event hash and song unchanged);
// the chord conflict and the octave shift on hand-made fresh notes through the same step; context-only options without
// the context arm (regen.context_required) and a bad register (regen.bad_register).
// MG-1062b: the same chord refusal through regenerateRegion with a test-only fixed-note strategy in a local registry
// (song unchanged on refusal; register [60,67] places the last-beat note on G tone 62).
// US4: the native variant generator with default options equals the no-argument one; the context mode places the motif.
// SC-004: options off equals the context arm of MG-1061 (same event hash).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/motif_context.h"
#include "midigenesis/generators/region_context.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/variant_jobs.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::edit;
constexpr Tick kBar = 1920;

struct HookNote { Tick start, dur; int pitch; };
const std::vector<HookNote> kHook = {{0, 480, 60}, {480, 240, 64}, {720, 240, 67}, {960, 960, 72}};

ChordEvent chord(Tick start, const char* symbol, int root, std::vector<int> pcs) {
    ChordEvent ch;
    ch.start = start;
    ch.duration = kBar;
    ch.symbol = symbol;
    ch.root = root;
    ch.pitchClasses = std::move(pcs);
    return ch;
}

Note mk(Composition& c, Tick start, Tick dur, int pitch, bool locked = false) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = dur;
    n.pitch = pitch;
    n.velocity = 90;
    n.locked = locked;
    return n;
}

// 4 bars, chords C F G C; lead: the hook in bar 1 (optional), unlocked notes in bars 2-3, a locked cadence in bar 4.
Composition fixture(bool withHook = true) {
    Composition c;
    c.chords = {chord(0, "C", 0, {0, 4, 7}), chord(kBar, "F", 5, {5, 9, 0}), chord(2 * kBar, "G", 7, {7, 11, 2}),
                chord(3 * kBar, "C", 0, {0, 4, 7})};
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    t.engine = "contour_arch";
    if (withHook)
        for (const auto& h : kHook) t.notes.push_back(mk(c, h.start, h.dur, h.pitch));
    t.notes.push_back(mk(c, kBar, 960, 62));
    t.notes.push_back(mk(c, kBar + 960, 960, 65));
    t.notes.push_back(mk(c, 2 * kBar, 960, 67));
    t.notes.push_back(mk(c, 3 * kBar, kBar, 60, true));
    c.tracks.push_back(t);
    return c;
}

std::vector<Note> inRegion(const Composition& c, Tick a, Tick b) {
    std::vector<Note> out;
    for (const auto& n : c.tracks.front().notes)
        if (n.start >= a && n.start < b) out.push_back(n);
    std::stable_sort(out.begin(), out.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
    return out;
}

// Independent oracle (FR-003): the first hook-size notes of the region repeat the hook's onset offsets (from the bar
// before the region / the region start), lengths (clipped at the region end) and pitch steps.
bool motifMatches(const std::vector<Note>& region, Tick a, Tick b) {
    if (region.size() < kHook.size()) return false;
    for (std::size_t i = 0; i < kHook.size(); ++i) {
        const Note& n = region[i];
        if (n.start - a != kHook[i].start) return false;
        if (n.duration != std::min(kHook[i].dur, b - n.start)) return false;
        if (n.pitch - region[0].pitch != kHook[i].pitch - kHook[0].pitch) return false;
    }
    return true;
}

RegenSpec contextSpec(const Composition& c, bool motif, std::uint64_t seed = 7) {
    RegenSpec s;
    s.tracks = {c.tracks.front().id};
    s.startBar = 1;
    s.endBar = 3;
    s.seed = seed;
    s.contextAware = true;
    s.motif = motif;
    return s;
}

}  // namespace

MG_TEST_MAIN(motif_continuity_check) {
    const Tick a = kBar, b = 3 * kBar;
    // ---- US1 ----
    {
        int matched = 0;
        for (std::uint64_t seed : {7u, 11u, 23u}) {
            Composition base = fixture(), c = fixture();
            auto rep = regenerateRegion(c, contextSpec(c, true, seed));
            CHECK(rep.ok());
            const auto region = inRegion(c, a, b);
            std::printf("seed %llu: motif_placed=%d octave_shift=%d left_out=%d first_pitch=%d\n",
                        static_cast<unsigned long long>(seed), rep.value().motifPlaced, rep.value().motifOctaveShift,
                        rep.value().leftOutRegister, region.empty() ? -1 : region.front().pitch);
            CHECK(rep.value().motifPlaced == 4);
            CHECK(rep.value().motifUnavailable.empty());
            CHECK(motifMatches(region, a, b));
            bool changed = false;
            const auto before = inRegion(base, a, b);
            for (std::size_t i = 0; i < region.size(); ++i)
                if (i >= before.size() || region[i].pitch != before[i].pitch) changed = true;
            CHECK(changed);
            // Hook, cadence and chords outside the region unchanged.
            CHECK(inRegion(c, 0, a).size() == kHook.size());
            CHECK(inRegion(c, b, 4 * kBar).size() == 1 && inRegion(c, b, 4 * kBar).front().locked);
            CHECK(c.chords.size() == base.chords.size());
            ++matched;
            // Negative: the same report with altered notes is not a match (the claim alone never counts).
            Composition planted = c;
            for (auto& n : planted.tracks.front().notes)
                if (n.start == a + kHook[1].start) n.start += 120;
            CHECK(rep.value().motifPlaced == 4);
            CHECK(!motifMatches(inRegion(planted, a, b), a, b));
        }
        std::printf("us1: %d of 3 seeds keep the hook relation\n", matched);
        // No hook in the bar before (chords there, no lead notes): unavailable, nothing invented.
        Composition c = fixture(false), base = fixture(false);
        auto rep = regenerateRegion(c, contextSpec(c, true));
        CHECK(rep.ok());
        CHECK(rep.value().motifPlaced == 0);
        CHECK(rep.value().motifUnavailable == "no_hook");
        RegenSpec plain = contextSpec(base, false);
        auto rep2 = regenerateRegion(base, plain);
        CHECK(rep2.ok() && rep2.value().eventHash == rep.value().eventHash);  // without a hook motif changes nothing
        std::printf("us1: no hook -> %s\n", rep.value().motifUnavailable.c_str());

        // The region starts with the song: there is no bar before it.
        Composition s1 = fixture(), s2 = fixture();
        RegenSpec first = contextSpec(s1, true);
        first.startBar = 0;
        first.endBar = 2;
        auto atStart = regenerateRegion(s1, first);
        first.motif = false;
        auto atStartPlain = regenerateRegion(s2, first);
        CHECK(atStart.ok() && atStartPlain.ok());
        CHECK(atStart.value().motifPlaced == 0 && atStart.value().motifUnavailable == "song_start");
        CHECK(atStart.value().eventHash == atStartPlain.value().eventHash);
        // Neither notes nor a chord in the bar before.
        Composition e1 = fixture(false), e2 = fixture(false);
        e1.chords.erase(e1.chords.begin());
        e2.chords.erase(e2.chords.begin());
        auto empty = regenerateRegion(e1, contextSpec(e1, true));
        auto emptyPlain = regenerateRegion(e2, contextSpec(e2, false));
        CHECK(empty.ok() && emptyPlain.ok());
        CHECK(empty.value().motifPlaced == 0 && empty.value().motifUnavailable == "empty_window");
        CHECK(empty.value().eventHash == emptyPlain.value().eventHash);
        // The step itself without a fresh note, and with fewer fresh notes than the hook has.
        Composition h = fixture();
        const RegionContext around = buildRegionContext(h, RegenScope{{h.tracks.front().id}, a, b}, h.tracks.front().id);
        MotifRequest ask;
        ask.motif = true;
        std::vector<Note> none;
        auto nothing = applyMotifAndRegister(none, motifHook(h, around), around, ask, h.timeMap);
        CHECK(nothing.ok() && none.empty() && nothing.value().placed == 0 && nothing.value().unavailable == "no_fresh_notes");
        std::vector<Note> two = {mk(h, a, 240, 60), mk(h, a + 960, 240, 62)};
        auto short2 = applyMotifAndRegister(two, motifHook(h, around), around, ask, h.timeMap);
        CHECK(short2.ok() && short2.value().placed == 2 && short2.value().unavailable.empty() && two.size() == 2);
        for (std::size_t i = 0; i < two.size(); ++i) CHECK(two[i].start - a == kHook[i].start && two[i].pitch - two[0].pitch == kHook[i].pitch - kHook[0].pitch);
        std::printf("us1: %s, %s, %s\n", atStart.value().motifUnavailable.c_str(), empty.value().motifUnavailable.c_str(), nothing.value().unavailable.c_str());
    }
    // ---- US2 ----
    {
        Composition c = fixture();
        const std::string hashBefore = canonicalEventHash(c);
        const std::string textBefore = projectText(c);
        RegenSpec s = contextSpec(c, true);
        s.registerLow = 60;
        s.registerHigh = 62;
        auto rep = regenerateRegion(c, s);
        CHECK(!rep.ok() && rep.error().code == "regen.context_conflict");
        CHECK(rep.error().message.find("[60,62]") != std::string::npos);
        CHECK(canonicalEventHash(c) == hashBefore && projectText(c) == textBefore);
        std::printf("us2: narrow register -> %s: %s\n", rep.error().code.c_str(), rep.error().message.c_str());

        // The same step on hand-made fresh notes: chord conflict and octave shift.
        const RegenScope scope{{c.tracks.front().id}, a, b};
        const RegionContext ctx = buildRegionContext(c, scope, c.tracks.front().id);
        const auto hook = motifHook(c, ctx);
        CHECK(hook.size() == 4);
        {
            // Last note at bar 3 beat 4 (final beat) on pitch 64 under G; register [63,66] holds no G tone near it.
            std::vector<Note> fresh = {mk(c, a, 480, 64), mk(c, b - 480, 480, 64)};
            MotifRequest req;
            req.registerLow = 63;
            req.registerHigh = 66;
            auto r = applyMotifAndRegister(fresh, hook, ctx, req, c.timeMap);
            CHECK(!r.ok() && r.error().code == "regen.context_conflict");
            CHECK(r.error().message.find("chord G") != std::string::npos && r.error().message.find("[63,66]") != std::string::npos);
            std::printf("us2: chord conflict -> %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
            // Same notes, register [60,67]: the nearest G tone inside (62 below, ties lower) is taken, no refusal.
            std::vector<Note> fresh2 = {mk(c, a, 480, 64), mk(c, b - 480, 480, 64)};
            req.registerHigh = 67;
            req.registerLow = 60;
            auto r2 = applyMotifAndRegister(fresh2, hook, ctx, req, c.timeMap);
            CHECK(r2.ok());
            CHECK(fresh2.back().pitch == 62);
            CHECK(r2.value().retargeted == 1);  // MG-1062 FR-005: the final-beat move is counted
        }
        {
            // Motif from anchor 48 spans 48-60; register [60,72] fits only one octave up.
            std::vector<Note> fresh = {mk(c, a, 240, 48), mk(c, a + 480, 240, 50), mk(c, a + 960, 240, 52), mk(c, a + 1440, 240, 53)};
            MotifRequest req;
            req.motif = true;
            req.registerLow = 60;
            req.registerHigh = 72;
            auto r = applyMotifAndRegister(fresh, hook, ctx, req, c.timeMap);
            CHECK(r.ok());
            CHECK(r.value().placed == 4 && r.value().octaveShift == 12);
            CHECK(r.value().retargeted == 0);
            CHECK(fresh.front().pitch == 60 && fresh[3].pitch == 72);
            std::printf("us2: octave shift %d, placed %d\n", r.value().octaveShift, r.value().placed);
        }
        {
            // SC-002 through regenerateRegion: register [63,66] holds no G tone; 4 strategies x 40 seeds; every refusal
            // leaves the event hash unchanged (FR-006), whichever rule refused.
            int chordRefusals = 0;
            for (const char* strategy : {"contour_arch", "ostinato", "pulses", "arp_up"})
            for (std::uint64_t seed = 1; seed <= 40; ++seed) {
                Composition d = fixture();
                const std::string h0 = canonicalEventHash(d);
                RegenSpec r = contextSpec(d, false, seed);
                r.strategy = strategy;
                r.registerLow = 63;
                r.registerHigh = 66;
                auto out = regenerateRegion(d, r);
                CHECK(out.ok() || canonicalEventHash(d) == h0);  // every refusal leaves the song unchanged
                if (out.ok() || out.error().code != "regen.context_conflict") continue;
                if (out.error().message.find("chord G") != std::string::npos) {
                    if (chordRefusals == 0) std::printf("us2: seed %llu chord conflict via regenerateRegion (%s): %s\n", static_cast<unsigned long long>(seed), strategy, out.error().message.c_str());
                    ++chordRefusals;
                }
            }
            std::printf("us2: %d of 160 strategy/seed runs refused on the final-beat chord, hash unchanged\n", chordRefusals);
            // Descriptive only: the built-in strategies rarely end a fresh note in the final beat with a pitch class
            // the 4-semitone register keeps, so the count may be 0; the step-level chord case above is the refusal proof.
        }
        {
            // MG-1062b: the final-beat chord refusal through regenerateRegion itself. A test-only strategy in a registry
            // local to this program (the built-in catalog is untouched) returns hand-chosen notes, the same for every
            // seed: pitch 64 at the region start and pitch 64 on the region's last beat (one beat each).
            gen::GeneratorRegistry testReg;
            gen::StrategyInfo info;
            info.id = "test_final_beat_64";
            info.name = "Test final beat 64";
            info.category = "test";
            info.roles = {TrackRole::Lead};
            info.description = "MG-1062b fixture: fixed notes ending on the region's last beat";
            info.provenance = "MG-1062b test fixture, hand-chosen notes";
            CHECK(testReg.add(info, [](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                const Tick s = in.ctx.timeMap.barToTick(in.startBar), e = in.ctx.timeMap.barToTick(in.startBar + in.bars);
                Note n1, n2;
                n1.start = s; n1.duration = 480; n1.pitch = 64; n1.velocity = 90;
                n2.start = e - 480; n2.duration = 480; n2.pitch = 64; n2.velocity = 90;
                return std::vector<Note>{n1, n2};
            }).ok());
            Composition d = fixture();
            const std::string h0 = canonicalEventHash(d), t0 = projectText(d);
            RegenSpec r = contextSpec(d, false);
            r.strategy = "test_final_beat_64";
            r.registerLow = 63;
            r.registerHigh = 66;
            auto out = regenerateRegion(d, r, testReg);
            CHECK(!out.ok() && out.error().code == "regen.context_conflict");
            CHECK(out.error().message.find("chord G") != std::string::npos && out.error().message.find("[63,66]") != std::string::npos);
            CHECK(canonicalEventHash(d) == h0 && projectText(d) == t0);
            std::printf("us2: full-path chord conflict -> %s: %s; song unchanged\n", out.error().code.c_str(), out.error().message.c_str());
            // Control: the same request with register [60,67] succeeds; the last-beat note takes G tone 62.
            r.registerLow = 60;
            r.registerHigh = 67;
            auto ok = regenerateRegion(d, r, testReg);
            CHECK(ok.ok());
            int lastPitch = -1;
            for (const auto& n : d.tracks.front().notes)
                if (n.start == b - 480) lastPitch = n.pitch;
            CHECK(lastPitch == 62);
            // Here MG-1061's context step (region_context.cpp, final-beat retarget) already moved the note to a chord
            // tone inside the narrowed range, so the MG-1062 step finds nothing to move and counts 0 (FR-005 counts only
            // its own move; the direct case above counts 1).
            CHECK(ok.value().finalBeatRetargeted == 0);
            std::printf("us2: full-path control [60,67] -> last-beat pitch %d\n", lastPitch);
            // An unknown strategy through the same registry is refused and changes nothing.
            Composition u = fixture();
            const std::string hu = canonicalEventHash(u);
            RegenSpec q = contextSpec(u, false);
            q.strategy = "no_such_strategy";
            q.registerLow = 63;
            q.registerHigh = 66;
            auto unk = regenerateRegion(u, q, testReg);
            CHECK(!unk.ok() && unk.error().code == "regen.unknown_strategy" && canonicalEventHash(u) == hu);
        }
        {
            // A motif note that would collide with a locked note is left out and counted; the locked note stays as it was.
            gen::GeneratorRegistry testReg;
            gen::StrategyInfo info;
            info.id = "test_four_notes";
            info.name = "Test four notes";
            info.category = "test";
            info.roles = {TrackRole::Lead};
            info.description = "MG-1062 fixture: four fixed notes in the region's first bar";
            info.provenance = "MG-1062 test fixture, hand-chosen notes";
            CHECK(testReg.add(info, [](const gen::StrategyInput& in, RandomStream&) -> Result<std::vector<Note>> {
                std::vector<Note> out(4);
                for (std::size_t i = 0; i < out.size(); ++i) {
                    out[i].start = in.ctx.timeMap.barToTick(in.startBar) + static_cast<Tick>(i) * 480;
                    out[i].duration = 240;
                    out[i].pitch = 60;
                    out[i].velocity = 90;
                }
                return out;
            }).ok());
            Composition open = fixture();
            RegenSpec r = contextSpec(open, true);
            r.strategy = "test_four_notes";
            auto free = regenerateRegion(open, r, testReg);
            CHECK(free.ok() && free.value().motifPlaced == 4 && free.value().leftOutForCollision == 0);
            const auto all = inRegion(open, a, b);
            CHECK(all.size() == 4 && motifMatches(all, a, b));
            Composition held = fixture();
            const Note lock = mk(held, a + kHook[1].start, kHook[1].dur, all[1].pitch, true);
            held.tracks.front().notes.push_back(lock);
            held.tracks.front().sortEvents();
            auto beside = regenerateRegion(held, r, testReg);
            CHECK(beside.ok() && beside.value().motifPlaced == 4 && beside.value().leftOutForCollision == 1);
            const auto left = inRegion(held, a, b);
            CHECK(left.size() == 4 && left[1].id == lock.id && left[1].locked && left[1].pitch == lock.pitch && left[1].duration == lock.duration);
            for (std::size_t i : {0u, 2u, 3u}) CHECK(!left[i].locked && left[i].start == all[i].start && left[i].pitch == all[i].pitch);
            CHECK(motifReportText(free.value()) == "Motif of the bar before: 4 notes placed.");
            CHECK(motifReportText(beside.value()) == "Motif of the bar before: 4 notes placed; 1 new note left out beside kept or locked notes.");
            std::printf("us2: %s\n", motifReportText(beside.value()).c_str());
            // FR-007: every field of the report is in the sentence when it is not 0, and each reason in words.
            RegenReport some;
            some.motifPlaced = 1;
            some.motifOctaveShift = -12;
            some.registerFolded = 2;
            some.leftOutRegister = 3;
            some.finalBeatRetargeted = 1;
            CHECK(motifReportText(some) == "Motif of the bar before: 1 note placed, moved down 12 semitones; 2 new notes moved by octaves into the "
                                           "register; 3 new notes left out, because the motif or the register left no room; 1 last note moved to a chord tone.");
            for (const auto& [code, words] : {std::pair{"no_hook", "fewer than two notes"}, std::pair{"no_fresh_notes", "no new note to place it on"},
                                              std::pair{"song_start", "no bar before the chosen bars"}, std::pair{"empty_window", "the bar before is empty"}}) {
                RegenReport none;
                none.motifUnavailable = code;
                const std::string text = motifReportText(none);
                CHECK(text.starts_with("Motif of the bar before: not placed, because ") && text.find(words) != std::string::npos);
            }
        }
        {
            // Drums: rhythm only; each placed note keeps its own pitch.
            std::vector<Note> fresh = {mk(c, a, 240, 36), mk(c, a + 480, 240, 38), mk(c, a + 960, 240, 42), mk(c, a + 1440, 240, 46)};
            RegionContext drumCtx = ctx;
            drumCtx.role = TrackRole::Drums;
            MotifRequest req;
            req.motif = true;
            auto r = applyMotifAndRegister(fresh, hook, drumCtx, req, c.timeMap);
            CHECK(r.ok() && r.value().placed == 4 && r.value().octaveShift == 0);
            CHECK(fresh[0].pitch == 36 && fresh[1].pitch == 38 && fresh[2].pitch == 42 && fresh[3].pitch == 46);
            for (std::size_t i = 0; i < 4; ++i) CHECK(fresh[i].start - a == kHook[i].start);
        }
        {
            Composition d = fixture();
            RegenSpec m = contextSpec(d, true);
            m.contextAware = false;
            auto r = regenerateRegion(d, m);
            CHECK(!r.ok() && r.error().code == "regen.context_required");
            RegenSpec g = contextSpec(d, false);
            g.contextAware = false;
            g.registerLow = 40;
            g.registerHigh = 80;
            auto r2 = regenerateRegion(d, g);
            CHECK(!r2.ok() && r2.error().code == "regen.context_required");
            RegenSpec bad = contextSpec(d, false);
            bad.registerLow = 70;
            bad.registerHigh = 60;
            auto r3 = regenerateRegion(d, bad);
            CHECK(!r3.ok() && r3.error().code == "regen.bad_register");
            bad.registerLow = 0;
            bad.registerHigh = 128;
            auto r4 = regenerateRegion(d, bad);
            CHECK(!r4.ok() && r4.error().code == "regen.bad_register");
            CHECK(projectText(d) == projectText(fixture()));
        }
    }
    // ---- SC-004: options off equals the MG-1061 context arm and the basic arm is unchanged ----
    {
        Composition x = fixture(), y = fixture();
        RegenSpec s = contextSpec(x, false);
        auto rx = regenerateRegion(x, s);
        auto ry = regenerateRegion(y, s);
        CHECK(rx.ok() && ry.ok() && rx.value().eventHash == ry.value().eventHash);
        CHECK(rx.value().motifPlaced == 0 && rx.value().registerFolded == 0 && rx.value().leftOutRegister == 0 &&
              rx.value().finalBeatRetargeted == 0);
    }
    // ---- US4: native variant generator ----
    {
        orch::VariantWork w;
        w.base.envelope.score = fixture();
        w.tracks = {"Lead"};
        w.scope.wholeSong = false;
        w.scope.fromBar = 2;
        w.scope.toBar = 3;
        w.seed = 7;
        auto p0 = orch::nativeVariantGenerator()(w);
        auto p1 = orch::nativeVariantGenerator(orch::NativeVariantOptions{})(w);
        CHECK(p0.ok() && p1.ok() && p0.value().roleResult.dump() == p1.value().roleResult.dump());
        orch::NativeVariantOptions o;
        o.contextAware = true;
        o.motif = true;
        auto p2 = orch::nativeVariantGenerator(o)(w);
        CHECK(p2.ok());
        CHECK(p2.value().roleResult.dump().find("context arm") != std::string::npos);
        CHECK(p2.value().roleResult.dump() != p0.value().roleResult.dump());
        // The variant's change, applied to the base song, repeats the hook in the region.
        const auto patch = orch::notePatchFromJson(p2.value().roleResult["patch"]);
        CHECK(patch.ok());
        Composition varied = w.base.envelope.score;
        auto& notes = varied.tracks.front().notes;
        std::erase_if(notes, [&](const Note& n) { return std::count(patch.value().remove.begin(), patch.value().remove.end(), n.id) > 0; });
        for (const auto& m : patch.value().modify)
            for (auto& n : notes)
                if (n.id == m.id) {
                    n.pitch = m.pitch.value_or(n.pitch);
                    n.start = m.start.value_or(n.start);
                    n.duration = m.duration.value_or(n.duration);
                }
        for (const auto& n : patch.value().add) notes.push_back(mk(varied, n.start, n.duration, n.pitch));
        CHECK(motifMatches(inRegion(varied, a, b), a, b));
        orch::NativeVariantOptions bad;
        bad.motif = true;  // without the context arm
        auto p3 = orch::nativeVariantGenerator(bad)(w);
        CHECK(!p3.ok() && p3.error().code == "regen.context_required");
        std::printf("us4: default equals the basic arm; context mode differs\n");
    }
    std::printf("motif_continuity_check: OK\n");
    return 0;
}

