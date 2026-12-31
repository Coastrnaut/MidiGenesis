// MG-3496: clauses of MG-1063 its work did not cover. Parts (argument):
//   delay   (AC-1): the lead's downbeats 30 ms late at 120 bpm; after a MIDI export and read-back only the lead's
//           downbeat notes moved (each by the ticks of 30 ms), every other lead note and every drum note is unchanged;
//   budget  (AC-2): a guided bass under a note budget names each kick whose bass note was dropped; no budget gives the
//           notes of version 1 exactly (same draws); a negative budget is refused;
//   merge   (AC-3): a scoped merge keeps the part's stated range (incoming notes folded by octaves), notes outside the
//           span and locked notes in it; a range under 11 semitones is refused;
//   apart   (AC-4): a delay on beat 2 and a swing of the small beats move disjoint notes; beat 1, 3 and 4 notes stay;
//   regions (AC-5): two regions with their own swing are done, an overlapping one and one with nothing to swing are
//           not done with their reasons, and their notes stay;
//   lag     (AC-6): a bass 24 ticks behind every kick reports a constant lag of 24 ticks (25 ms at 120 bpm); a bass
//           whose offsets vary reports none;
//   package (lead 2026-12-13 00:53): the song package writes kickBass and kickBassBudget only when on and reads them
//           back; a request without them reads back off and 0.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: rhythm_guide_clauses_check [part].
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/rhythm_guide.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

Note nt(Tick s, Tick d, int p, int v = 90) { return Note{0, s, d, p, v}; }

TimeMap fourFour() {
    TimeMap tm(480);
    tm.setTempo(0, 120.0);
    return tm;
}

std::vector<Note> leadLine() {  // two bars of quarter and eighth notes
    std::vector<Note> v;
    for (Tick t = 0; t < 3840; t += 240) v.push_back(nt(t, 200, 72 + static_cast<int>(t / 240) % 5, 90));
    return v;
}

std::vector<Note> drumPart() {
    std::vector<Note> v;
    for (Tick t = 0; t < 3840; t += 960) v.push_back(nt(t, 60, 36, 110));
    for (Tick t = 480; t < 3840; t += 960) v.push_back(nt(t, 60, 38, 100));
    for (Tick t = 0; t < 3840; t += 240) v.push_back(nt(t, 60, 42, 70));
    return v;
}

int partDelay() {
    Composition c;
    c.timeMap = fourFour();
    Track lead;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    lead.notes = leadLine();
    Track drums;
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    drums.notes = drumPart();
    c.tracks = {lead, drums};
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
    }
    Composition moved = c;
    BeatFeelReport rep;
    auto felt = applyBeatFeel(moved.tracks[0].notes, moved.timeMap, BeatFeelSpec{{1}, 30.0, 0.5}, &rep);
    CHECK(felt.ok());
    moved.tracks[0].notes = felt.value();
    CHECK(rep.delayed == 2 && rep.swung == 0 && rep.unchanged == 14);
    auto roundTrip = [](const Composition& x) {
        midi::ImportReport ir;
        return midi::smfToComposition(midi::compositionToSmf(x), ir);
    };
    auto before = roundTrip(c), after = roundTrip(moved);
    CHECK(before.ok() && after.ok());
    auto trackOf = [](const Composition& x, TrackRole role) -> const Track* {
        for (const auto& t : x.tracks)
            if (t.role == role || (role == TrackRole::Drums && t.channel == 9) || (role == TrackRole::Lead && t.channel == 0 && !t.notes.empty() && t.notes[0].pitch >= 72))
                return &t;
        return nullptr;
    };
    const Track* lb = trackOf(before.value(), TrackRole::Lead);
    const Track* la = trackOf(after.value(), TrackRole::Lead);
    const Track* db = trackOf(before.value(), TrackRole::Drums);
    const Track* da = trackOf(after.value(), TrackRole::Drums);
    CHECK(lb && la && db && da && lb->notes.size() == la->notes.size() && db->notes.size() == da->notes.size());
    const TimeMap& tm = after.value().timeMap;
    const Tick bar = tm.barToTick(1) - tm.barToTick(0);
    int downbeatsMoved = 0;
    for (std::size_t i = 0; i < lb->notes.size(); ++i) {
        const Tick s0 = lb->notes[i].start, s1 = la->notes[i].start;
        if (s0 % bar == 0) {
            const double ms = (tm.tickToSeconds(s1) - tm.tickToSeconds(s0)) * 1000.0;
            CHECK(s1 > s0 && std::fabs(ms - 30.0) < 1.1);
            ++downbeatsMoved;
        } else {
            CHECK(s1 == s0 && la->notes[i].pitch == lb->notes[i].pitch && la->notes[i].duration == lb->notes[i].duration);
        }
    }
    CHECK(downbeatsMoved == 2);
    for (std::size_t i = 0; i < db->notes.size(); ++i)
        CHECK(db->notes[i].start == da->notes[i].start && db->notes[i].pitch == da->notes[i].pitch && db->notes[i].duration == da->notes[i].duration);
    // refusals
    CHECK(applyBeatFeel(leadLine(), fourFour(), BeatFeelSpec{{1}, 61.0, 0.5}).error().code == "rhythm.delay_ms");
    CHECK(applyBeatFeel(leadLine(), fourFour(), BeatFeelSpec{{0}, 30.0, 0.5}).error().code == "rhythm.bad_beat");
    TimeMap fast(480);
    fast.setTempo(0, 600.0);  // 60 ms at 600 bpm is 288 ticks, past the half beat of 240
    CHECK(applyBeatFeel(leadLine(), fast, BeatFeelSpec{{1}, 60.0, 0.5}).error().code == "rhythm.delay_too_long");
    return 0;
}

ChordEvent chord(Tick start, int root, std::vector<int> pcs) {
    ChordEvent c;
    c.start = start;
    c.duration = 1920;
    c.root = root;
    c.pitchClasses = std::move(pcs);
    return c;
}

StrategyInput bassInput() {
    StrategyInput in;
    in.ctx.key = KeySignature{0, "major"};
    in.ctx.chords = {chord(0, 0, {0, 4, 7}), chord(1920, 7, {7, 11, 2})};
    in.role = TrackRole::Bass;
    in.startBar = 0;
    in.bars = 2;
    in.low = 28;
    in.high = 55;
    return in;
}

int partBudget() {
    TimeMap tm(480);
    const std::vector<Note> kicks{nt(0, 120, 36, 110), nt(960, 120, 36, 105), nt(1680, 120, 36, 70), nt(1920, 120, 36, 110), nt(2880, 120, 36, 105)};
    auto g = makeRhythmGuide(kicks, tm, 0, 3840);
    CHECK(g.ok());
    const auto in = bassInput();
    RandomStream r1(11), r2(11), r3(11);
    auto plain = guidedBass(g.value(), in, GuidedBassControls{0.8, 0.0}, r1);
    GuidedBassReport none;
    auto zero = guidedBass(g.value(), in, GuidedBassControls{0.8, 0.0, 0}, r2, &none);
    CHECK(plain.ok() && zero.ok() && plain.value().size() == zero.value().size() && none.droppedKicks.empty());
    for (std::size_t i = 0; i < plain.value().size(); ++i)
        CHECK(plain.value()[i].start == zero.value()[i].start && plain.value()[i].pitch == zero.value()[i].pitch && plain.value()[i].duration == zero.value()[i].duration);
    GuidedBassReport rep;
    auto tight = guidedBass(g.value(), in, GuidedBassControls{0.8, 0.0, 3}, r3, &rep);
    CHECK(tight.ok() && tight.value().size() == 3 && rep.budget == 3);
    // five kicks share a bass note (space 0), the budget of 3 drops every complementary note and two kicks: the
    // non-accented one first (1680), then the latest accented one (2880)
    CHECK(rep.droppedKicks.size() == 2);
    CHECK(rep.droppedKicks[0].tick == 1680 && !rep.droppedKicks[0].accent);
    CHECK(rep.droppedKicks[1].tick == 2880 && rep.droppedKicks[1].accent);
    CHECK(rep.droppedComplementary == static_cast<int>(plain.value().size()) - 5);
    RandomStream r4(11);
    CHECK(guidedBass(g.value(), in, GuidedBassControls{0.8, 0.0, -1}, r4).error().code == "rhythm_guide.bad_control");
    return 0;
}

int partMerge() {
    std::vector<Note> part{nt(0, 240, 40), nt(960, 240, 43), nt(1920, 240, 45), nt(2880, 240, 47)};
    part[2].locked = true;  // a locked note inside the span
    const std::vector<Note> incoming{nt(960, 240, 67), nt(1440, 240, 20), nt(1920, 240, 50), nt(2400, 240, 41), nt(4000, 240, 40)};
    ScopedMergeReport rep;
    auto m = mergeScoped(part, incoming, 960, 2880, 28, 55, &rep);
    CHECK(m.ok());
    for (const auto& n : m.value()) CHECK(n.pitch >= 28 && n.pitch <= 55);
    CHECK(rep.removed == 1 && rep.lockedKept == 1 && rep.skippedOnLocked == 1 && rep.inserted == 3 && rep.folded == 2);
    CHECK(std::any_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 0 && n.pitch == 40; }));
    CHECK(std::any_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 2880 && n.pitch == 47; }));
    CHECK(std::any_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 1920 && n.pitch == 45 && n.locked; }));
    CHECK(std::any_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 960 && n.pitch == 55; }));   // 67 - 12
    CHECK(std::any_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 1440 && n.pitch == 32; }));  // 20 + 12
    CHECK(std::none_of(m.value().begin(), m.value().end(), [](const Note& n) { return n.start == 4000; }));
    CHECK(mergeScoped(part, incoming, 960, 2880, 40, 50).error().code == "rhythm_guide.bad_range");
    CHECK(mergeScoped(part, incoming, 960, 960, 28, 55).error().code == "rhythm_guide.bad_span");
    return 0;
}

int partApart() {
    const auto tm = fourFour();
    BeatFeelReport rep;
    auto felt = applyBeatFeel(leadLine(), tm, BeatFeelSpec{{2}, 20.0, 2.0 / 3.0}, &rep);
    CHECK(felt.ok());
    CHECK(rep.delayed == 2 && rep.swung == 8 && rep.unchanged == 6);
    const auto& out = felt.value();
    const auto in = leadLine();
    for (std::size_t i = 0; i < in.size(); ++i) {
        const Tick s = in[i].start, pos = s % 1920;
        if (pos == 480) {
            CHECK(out[i].start > s && out[i].start < s + 240);  // beat 2: delayed only
        } else if (pos % 480 == 240) {
            CHECK(out[i].start == s - 240 + 320);  // the small beats: swung only (round(480 x 2/3) = 320)
        } else {
            CHECK(out[i].start == s);  // beats 1, 3 and 4
        }
    }
    std::vector<Tick> from = rep.delayedFrom;
    CHECK((from == std::vector<Tick>{480, 2400}));
    std::vector<Note> locked = leadLine();
    locked[2].locked = true;  // beat 2 of bar 1
    BeatFeelReport lr;
    auto lf = applyBeatFeel(locked, tm, BeatFeelSpec{{2}, 20.0, 0.5}, &lr);
    CHECK(lf.ok() && lf.value()[2].start == 480 && lr.lockedKept == 1 && lr.delayed == 1);
    return 0;
}

int partRegions() {
    const auto tm = fourFour();
    std::vector<Note> notes = leadLine();
    for (Tick t = 3840; t < 7680; t += 480) notes.push_back(nt(t, 400, 60));  // bars 3-4: quarter notes only
    std::vector<SwingRegionResult> res;
    auto sw = swingRegions(notes, tm, {{0, 1920, 0.6}, {1920, 3840, 2.0 / 3.0}, {960, 2880, 0.7}, {3840, 7680, 0.6}, {0, 1920, 0.9}}, &res);
    CHECK(sw.ok() && res.size() == 5);
    CHECK(res[0].done && res[0].moved == 4 && res[0].reason.empty());
    CHECK(res[1].done && res[1].moved == 4);
    CHECK(!res[2].done && res[2].reason == "overlaps region 1");
    CHECK(!res[3].done && res[3].reason == "nothing to swing");
    CHECK(!res[4].done && res[4].reason == "bad ratio");
    const auto& out = sw.value();
    CHECK(out[1].start == 288);    // 240 -> round(480 x 0.6)
    CHECK(out[9].start == 2240);   // 2160 -> 1920 + 320
    for (std::size_t i = 16; i < out.size(); ++i) CHECK(out[i].start == notes[i].start);
    // Locked eighths stay, and the region counts them; a region where all are locked says so.
    std::vector<Note> held = notes;
    for (const std::size_t i : {1, 9, 11, 13, 15}) held[i].locked = true;
    held[0].locked = true;  // on the beat: swing never moves it, so it isn't counted
    auto kept = swingRegions(held, tm, {{0, 1920, 0.6}, {1920, 3840, 0.6}, {3840, 7680, 0.6}}, &res);
    CHECK(kept.ok() && res[0].done && res[0].moved == 3 && res[0].lockedLeft == 1);
    CHECK(!res[1].done && res[1].reason == "every off-beat eighth is locked" && res[1].lockedLeft == 4);
    CHECK(!res[2].done && res[2].reason == "nothing to swing" && res[2].lockedLeft == 0);
    CHECK(kept.value()[1].start == 240 && kept.value()[3].start == 480 + 288);
    std::vector<Note> bad{nt(-1, 10, 60)};
    CHECK(swingRegions(bad, tm, {}, &res).error().code == "rhythm.bad_tick");
    return 0;
}

int partLag() {
    const auto tm = fourFour();
    const auto drums = drumPart();
    std::vector<Note> late;
    for (Tick t = 0; t < 3840; t += 960) late.push_back(nt(t + 24, 400, 40));
    auto lag = measureBassLag(late, drums, tm);
    CHECK(lag.ok());
    CHECK(lag.value().constant && lag.value().matched == 4 && lag.value().lagTicks == 24);
    CHECK(std::fabs(lag.value().lagMs - 25.0) < 0.01);  // 24 ticks at 960 ticks per second
    std::vector<Note> loose{nt(0 + 5, 400, 40), nt(960 + 60, 400, 40), nt(1920 + 24, 400, 40), nt(2880 + 90, 400, 40)};
    auto l2 = measureBassLag(loose, drums, tm);
    CHECK(l2.ok() && !l2.value().constant && l2.value().matched == 4 && l2.value().minOffset == 5 && l2.value().maxOffset == 90);
    std::vector<Note> onTime;
    for (Tick t = 0; t < 3840; t += 960) onTime.push_back(nt(t, 400, 40));
    auto l3 = measureBassLag(onTime, drums, tm);
    CHECK(l3.ok() && !l3.value().constant && l3.value().lagTicks == 0 && l3.value().kicksWithBassBefore == 0);
    // An eighth-note bass: only a quarter of its notes stand at a kick, but every kick has one.
    const auto eighths = [](Tick late) {
        std::vector<Note> v;
        for (Tick t = 0; t < 3840; t += 240) v.push_back(nt(t + late, 200, 40));
        return v;
    };
    const auto near = [](double x, double want) { return std::fabs(x - want) < 0.06; };
    auto l4 = measureBassLag(eighths(24), drums, tm);
    CHECK(l4.ok() && l4.value().constant && l4.value().sameTicks && l4.value().lagTicks == 24 && near(l4.value().lagMs, 25.0));
    CHECK(l4.value().matched == 4 && l4.value().bassNotes == 16 && l4.value().kicks == 4 && l4.value().kicksMatched == 4 && !l4.value().tempoChanges);
    // The same ticks at 120 and then 60 BPM: constant in ticks, 25 to 50 ms.
    TimeMap slower = tm;
    slower.setTempo(1920, 60.0);
    auto l5 = measureBassLag(eighths(24), drums, slower);
    CHECK(l5.ok() && l5.value().constant && l5.value().sameTicks && l5.value().lagTicks == 24 && l5.value().tempoChanges);
    CHECK(near(l5.value().minMs, 25.0) && near(l5.value().maxMs, 50.0));
    // 30 ms late at both tempos: constant in ms, 14 to 29 ticks.
    std::vector<Note> byTime;
    for (Tick t = 0; t < 3840; t += 960) byTime.push_back(nt(slower.secondsToTick(slower.tickToSeconds(t) + 0.030), 400, 40));
    auto l6 = measureBassLag(byTime, drums, slower);
    CHECK(l6.ok() && l6.value().constant && !l6.value().sameTicks && std::lround(l6.value().lagMs) == 30);
    CHECK(l6.value().minOffset == 14 && l6.value().maxOffset == 29);
    // 29 and 14 ticks at one tempo are no constant lag.
    CHECK(!measureBassLag(byTime, drums, tm).value().constant);
    // A bass before the kick: counted, so that nobody reads it as "no lag".
    auto l7 = measureBassLag({nt(936, 400, 40), nt(1896, 400, 40), nt(2856, 400, 40)}, drums, tm);
    CHECK(l7.ok() && !l7.value().constant && l7.value().matched == 0 && l7.value().kicksWithBassBefore == 3);
    // Straight sixteenths stand a quarter beat before each kick and on it: the kick has its bass note.
    std::vector<Note> sixteenths;
    for (Tick t = 0; t < 3840; t += 120) sixteenths.push_back(nt(t, 100, 40));
    auto l8 = measureBassLag(sixteenths, drums, tm);
    CHECK(l8.ok() && !l8.value().constant && l8.value().kicksWithBassBefore == 0);
    auto l9 = measureBassLag(late, {nt(480, 60, 38, 100)}, tm);
    CHECK(l9.ok() && !l9.value().constant && l9.value().kicks == 0 && l9.value().matched == 0);
    // Two kick sounds on one tick are one kick.
    std::vector<Note> doubled = drums;
    for (Tick t = 0; t < 3840; t += 960) doubled.push_back(nt(t, 60, 35, 110));
    CHECK(measureBassLag(eighths(24), doubled, tm).value().kicks == 4);
    return 0;
}

}  // namespace

static int partPackage() {
    gen::ComposeRequest on;
    on.coordinatedKickBass = true;
    on.kickBassBudget = 3;
    const Json j = exporter::requestToJson(on);
    CHECK(j["kickBass"].asBool(false) && j["kickBass"].isBool());
    CHECK(j["kickBassBudget"].asInt(0) == 3);
    const gen::ComposeRequest back = exporter::requestFromJson(j);
    CHECK(back.coordinatedKickBass && back.kickBassBudget == 3);
    const Json plain = exporter::requestToJson(gen::ComposeRequest{});
    CHECK(!plain.contains("kickBass") && !plain.contains("kickBassBudget"));
    const gen::ComposeRequest plainBack = exporter::requestFromJson(plain);
    CHECK(!plainBack.coordinatedKickBass && plainBack.kickBassBudget == 0);
    return 0;
}

MG_TEST_MAIN_ARGS(rhythm_guide_clauses_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "delay") && partDelay() != 0) return 1;
    if ((which.empty() || which == "budget") && partBudget() != 0) return 1;
    if ((which.empty() || which == "merge") && partMerge() != 0) return 1;
    if ((which.empty() || which == "apart") && partApart() != 0) return 1;
    if ((which.empty() || which == "regions") && partRegions() != 0) return 1;
    if ((which.empty() || which == "lag") && partLag() != 0) return 1;
    if ((which.empty() || which == "package") && partPackage() != 0) return 1;
    std::printf("rhythm_guide_clauses_check: OK\n");
    return 0;
}
