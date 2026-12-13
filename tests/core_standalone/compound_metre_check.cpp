// MG-1645 generators.compound_metre_grouping: with Context::compoundBeats the drum patterns, bass styles, arpeggios and
// chord accompaniments count three eighths as one beat in 6/8, 9/8 and 12/8. The expected places are written by hand in
// ticks (480 to the quarter: an eighth is 240, a dotted beat 720).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/song.h"

using namespace mg;
using namespace mg::gen;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

Context barOf(int numerator, int denominator, bool compoundBeats) {
    Context ctx;
    ctx.timeMap.setMeter(0, numerator, denominator);
    ctx.compoundBeats = compoundBeats;
    return ctx;
}
const Context& eighths(int numerator) {  // one counted bar of 6/8, 9/8 or 12/8
    static const Context six = barOf(6, 8, true), nine = barOf(9, 8, true), twelve = barOf(12, 8, true);
    return numerator == 6 ? six : numerator == 9 ? nine : twelve;
}

std::vector<Note> drums(const std::string& style, const Context& ctx, double energy, bool fill = false) {
    DrumSpec s;
    s.style = style;
    s.bars = 1;
    s.energy = energy;
    s.fillAtEnd = fill;
    s.ghostNotes = 0;
    RandomStream rng(7);
    return generateDrums(s, ctx, rng).value();
}
std::vector<Note> bass(const std::string& style, const Context& ctx) {
    BassSpec s;
    s.style = style;
    s.bars = 1;
    RandomStream rng(7);
    return generateBass(s, ctx, rng).value();
}
std::vector<Note> comp(const std::string& style, const Context& ctx, std::uint64_t seed = 7) {
    CompSpec s;
    s.style = style;
    s.bars = 1;
    RandomStream rng(seed);
    return generateAccompaniment(s, ctx, rng).value();
}
std::vector<Note> arpeggio(int notesPerBeat, const Context& ctx) {
    ArpSpec s;
    s.bars = 1;
    s.notesPerBeat = notesPerBeat;
    RandomStream rng(7);
    return generateArpeggio(s, ctx, rng).value();
}

using Ticks = std::set<Tick>;
Ticks onsets(const std::vector<Note>& notes, int pitch = -1) {
    Ticks out;
    for (const Note& n : notes)
        if (pitch < 0 || n.pitch == pitch) out.insert(n.start);
    return out;
}
Ticks every(Tick step, Tick end) {
    Ticks out;
    for (Tick t = 0; t < end; t += step) out.insert(t);
    return out;
}
bool same(const std::vector<Note>& a, const std::vector<Note>& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const Note& x, const Note& y) {
        return x.start == y.start && x.duration == y.duration && x.pitch == y.pitch && x.velocity == y.velocity;
    });
}

void drumPatterns() {
    const struct {
        int numerator;
        Ticks backbeat, halfTime;
    } bars[] = {{6, {720}, {720}}, {9, {720}, {1440}}, {12, {720, 2160}, {1440}}};
    for (const auto& b : bars) {
        const Context& ctx = eighths(b.numerator);
        const Tick bar = b.numerator * 240;
        const std::string in = " in " + std::to_string(b.numerator) + "/8";
        const auto house = drums("four_on_floor", ctx, 0.7);
        check(onsets(house, gm::Kick) == every(720, bar), "four_on_floor kicks on every dotted beat" + in);
        check(onsets(house, gm::Clap) == b.backbeat, "four_on_floor claps on every second beat" + in);
        for (const char* style : {"rock", "breakbeat", "broken_beat"})
            check(onsets(drums(style, ctx, 0.7), gm::Snare) == b.backbeat, std::string(style) + " snares on every second beat" + in);
        check(onsets(drums("half_time", ctx, 0.7), gm::Snare) == b.halfTime, "half_time snare once in the bar" + in);
        check(onsets(drums("ambient_pulse", ctx, 0.4), gm::Ride) == every(720, bar), "ambient_pulse ride on every dotted beat" + in);
        check(onsets(drums("rock", ctx, 0.7), gm::ClosedHat) == every(240, bar), "rock hats on the eighths" + in);
        // The closing fill takes the last beats and leaves the first ones to the pattern.
        const auto filled = drums("rock", ctx, 0.7, true);
        const Tick fillStart = b.numerator == 12 ? 1440 : b.numerator == 9 ? 1440 : 720;
        check(onsets(filled, gm::HighTom).count(fillStart) == 1 && *onsets(filled, gm::ClosedHat).rbegin() < fillStart, "the fill starts on a beat" + in);
    }
    // The old counting plays a squeezed 4/4 pattern in 6/8: its claps do not stand on the second beat alone.
    check(onsets(drums("four_on_floor", barOf(6, 8, false), 0.7), gm::Clap) != Ticks{720}, "the check rejects the old pattern");
}

void pitchedPatterns() {
    for (const int numerator : {6, 9, 12}) {
        const Context& ctx = eighths(numerator);
        const Tick bar = numerator * 240;
        const Ticks beats = every(720, bar), all = every(240, bar);
        const std::string in = " in " + std::to_string(numerator) + "/8";
        check(onsets(bass("walking", ctx)) == beats, "walking bass: one note a beat" + in);
        check(onsets(bass("pedal", ctx)) == all && onsets(bass("arpeggiated", ctx)) == all, "pedal and arpeggiated bass: eighths" + in);
        check(onsets(bass("root_fifth", ctx)) == Ticks{0, numerator == 6 ? Tick{720} : Tick{1440}}, "root_fifth changes on a beat" + in);
        const auto octave = bass("octave", ctx);
        int low = 127;
        for (const Note& n : octave) low = std::min(low, n.pitch);
        check(onsets(octave) == all && onsets(octave, low) == beats, "octave bass: the low note on every beat" + in);
        Ticks beatAndThird = beats;
        for (const Tick t : beats) beatAndThird.insert(t + 480);
        check(onsets(bass("syncopated", ctx)) == beatAndThird, "syncopated bass: first and third eighth of a beat" + in);

        check(onsets(arpeggio(1, ctx)) == beats && onsets(arpeggio(2, ctx)) == all && onsets(arpeggio(4, ctx)) == every(120, bar),
              "arpeggio: 1, 3 or 6 notes in a beat" + in);
        Ticks accents;
        for (const Note& n : arpeggio(2, ctx))
            if (n.velocity == 95) accents.insert(n.start);
        check(accents == beats, "arpeggio accents on the beats" + in);

        check(onsets(comp("block", ctx)) == beats, "block chords on every beat" + in);
        check(onsets(comp("broken", ctx)) == all && onsets(comp("ostinato", ctx)) == beatAndThird, "broken and ostinato figures" + in);
        accents.clear();
        for (const Note& n : comp("alberti", ctx))
            if (n.velocity == 82) accents.insert(n.start);
        check(accents == beats, "alberti: the low note on every beat" + in);
        for (std::uint64_t seed = 1; seed <= 12; ++seed) {
            const Ticks hits = onsets(comp("comping", ctx, seed));
            check(std::includes(all.begin(), all.end(), hits.begin(), hits.end()) && (hits.count(0) || hits.count(720)), "comping marks a beat" + in);
        }
    }
}

// Every other metre keeps its notes when the switch is on.
void otherMetres() {
    const int metres[][2] = {{4, 4}, {3, 4}, {6, 4}, {3, 8}, {5, 8}, {7, 8}, {6, 16}};
    for (const auto& m : metres) {
        const Context off = barOf(m[0], m[1], false), on = barOf(m[0], m[1], true);
        const std::string in = " in " + std::to_string(m[0]) + "/" + std::to_string(m[1]);
        for (const auto& style : drumStyles()) check(same(drums(style, off, 0.7, true), drums(style, on, 0.7, true)), style + " unchanged" + in);
        for (const auto& style : bassStyles()) check(same(bass(style, off), bass(style, on)), style + " unchanged" + in);
        for (const auto& style : compStyles()) check(same(comp(style, off), comp(style, on)), style + " unchanged" + in);
        check(same(arpeggio(4, off), arpeggio(4, on)), "arpeggio unchanged" + in);
    }
}

// A whole song: the claps of house in 6/8 stand on the second beat (timing is humanised, so within a sixteenth), and the
// stored request holds the switch only when it is on.
bool clapsOnSecondBeat(const Composition& song) {
    int claps = 0, right = 0;
    for (const Track& t : song.tracks)
        for (const Note& n : t.notes)
            if (t.role == TrackRole::Drums && n.pitch == gm::Clap) {
                const Tick at = song.timeMap.tickToBar(n.start).tickInBar;
                ++claps;
                right += at > 720 - 120 && at < 720 + 120;
            }
    return claps > 0 && claps == right;
}
void wholeSong() {
    ComposeRequest r;
    r.preset = "house";
    r.seed = 5;
    r.meterNumerator = 6;
    r.meterDenominator = 8;
    const auto old = composeSong(r);
    check(old.ok() && !clapsOnSecondBeat(old.value()), "a song with the old counting is rejected");
    check(!exporter::requestToJson(r).contains("compoundBeats"), "the switch is not written when it is off");
    r.compoundBeats = true;
    const auto song = composeSong(r);
    check(song.ok() && clapsOnSecondBeat(song.value()), "every clap of the song is on the second beat");
    const Json stored = exporter::requestToJson(r);
    const auto again = composeSong(exporter::requestFromJson(stored));
    check(stored["compoundBeats"].asBool() && again.ok() && song.ok() && again.value().tracks.size() == song.value().tracks.size(), "the stored request");
    if (again.ok() && song.ok())
        for (std::size_t i = 0; i < song.value().tracks.size(); ++i)
            check(same(song.value().tracks[i].notes, again.value().tracks[i].notes), "the stored request makes the same track " + std::to_string(i));
}

// The song keeps its counting: bars made again later, and a variation, count like the rest. With the mark taken away the
// same call plays the old pattern, so the check can fail.
void laterNotes() {
    ComposeRequest r;
    r.preset = "house";
    r.seed = 5;
    r.meterNumerator = 6;
    r.meterDenominator = 8;
    const auto old = composeSong(r);
    check(old.ok() && old.value().metadata.count(kBeatsMetadata) == 0 && !contextFromComposition(old.value()).compoundBeats, "a song with the old counting has no mark");
    r.compoundBeats = true;
    const auto song = composeSong(r);
    if (!song.ok()) return check(false, "the song of the later notes");
    check(contextFromComposition(song.value()).compoundBeats, "the song says that it counts dotted beats");
    edit::RegenSpec spec;
    for (const Track& t : song.value().tracks)
        if (t.role == TrackRole::Drums) spec.tracks.push_back(t.id);
    spec.startBar = 0;
    spec.endBar = song.value().totalBars();
    spec.seed = 11;
    Composition counted = song.value(), unmarked = song.value();
    unmarked.metadata.erase(kBeatsMetadata);
    const auto a = edit::regenerateRegion(counted, spec), b = edit::regenerateRegion(unmarked, spec);
    check(a.ok() && a.value().notesAdded > 0 && clapsOnSecondBeat(counted), "new drum bars count dotted beats");
    check(b.ok() && !clapsOnSecondBeat(unmarked), "the check rejects new bars with the old counting");
    const auto varied = exporter::makeVariation(song.value(), {"other_drums", TrackRole::Drums, "drums_four_on_floor"}, 3);
    check(varied.ok() && clapsOnSecondBeat(varied.value()), "a variation counts dotted beats");
}
}  // namespace

MG_TEST_MAIN(compound_metre_check) {
    drumPatterns();
    pitchedPatterns();
    otherMetres();
    wholeSong();
    laterNotes();
    if (failures) {
        std::printf("compound_metre_check: %d failures\n", failures);
        return 1;
    }
    std::printf("compound_metre_check: OK\n");
    return 0;
}
