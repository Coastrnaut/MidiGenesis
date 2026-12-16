// MG-1543 backlog.cap_0181.ac02_verse_theme_restated_and_refit: with theme reuse on, verse 2 restates verse 1's lead,
// re-fitted to the chords under each verse 2 note (specs/1543-mg-1543-generation-engines-musician-create-part-2-of-2).
// A pop song with explicit sections verse, chorus, verse (8 bars each), humanization off. Checks:
//   1. the report names verse 2 as restating verse 1;
//   2. the lead's verse 2 rhythm equals verse 1's (starts shifted by the section offset, same durations, same count);
//   3. every strong-beat lead note of verse 2 is a tone of the chord under it, unless none lies within a fourth inside
//      the lead's sounding range (computed here from the chords);
//   4. where a verse 2 strong-beat chord differs from verse 1's, the note is fitted to verse 2's chord, not copied
//      verbatim when verse 1's pitch is no tone of it;
//   5. with theme reuse off no section is reported as restated, and the same request twice gives the same song;
//   6. the step itself over chords that really differ (lead 2026-12-12 19:43): on the catalogue fixture bars 1-4 hold
//      i and VI, bars 5-8 III and VII; a line restated from bar 1 to bar 5 keeps its rhythm and off-beat pitches, every
//      strong-beat note becomes a tone of its new chord, and the D on beat 1 (no tone of F major) is re-fitted;
//   7. a package request keeps the switches (requestToJson / requestFromJson) and omits them when off.
// Written and compiled; run in the owner's final test run (2026-12-12 direction). Usage: verse_theme_reuse_check.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::gen;

namespace {

int pcOf(int p) { return ((p % 12) + 12) % 12; }

const ChordEvent* chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

bool tone(const ChordEvent& ch, int p) {
    return std::any_of(ch.pitchClasses.begin(), ch.pitchClasses.end(), [&](int x) { return pcOf(x) == pcOf(p); });
}

bool strongBeat(const Composition& c, Tick t) {
    const int bar = c.timeMap.tickToBar(t).bar;
    const Tick pos = t - c.timeMap.barToTick(bar), beat = c.timeMap.ticksPerBeat(bar);
    if (beat <= 0 || pos % beat != 0) return false;
    const Tick k = pos / beat;
    const int num = c.timeMap.meterAtBar(bar).numerator;
    return k == 0 || (num == 4 && k == 2) || (num == 6 && k == 3);
}

std::vector<Note> notesIn(const Track& t, Tick a, Tick b) {
    std::vector<Note> v;
    for (const auto& n : t.notes)
        if (n.start >= a && n.start < b) v.push_back(n);
    std::stable_sort(v.begin(), v.end(), [](const Note& x, const Note& y) { return x.start != y.start ? x.start < y.start : x.pitch < y.pitch; });
    return v;
}

ComposeRequest request(bool reuse) {
    ComposeRequest r;
    r.title = "Theme reuse";
    r.preset = "pop";
    r.sections = {{"verse", "verse", 8, 0.5}, {"chorus", "chorus", 8, 0.8}, {"verse2", "verse", 8, 0.5}};
    r.seed = 7;
    r.humanize = false;
    r.reuseTheme = reuse;
    return r;
}

}  // namespace

MG_TEST_MAIN(verse_theme_reuse_check) {
    ComposeReport rep;
    auto song = composeSong(request(true), &rep);
    if (!song) std::fprintf(stderr, "%s: %s\n", song.error().code.c_str(), song.error().message.c_str());
    CHECK(song.ok());
    const Composition& c = song.value();
    // 1. reported.
    CHECK(std::any_of(rep.notes.begin(), rep.notes.end(), [](const std::string& n) { return n.rfind("section verse2: restates verse", 0) == 0; }));

    const Track* lead = nullptr;
    for (const auto& t : c.tracks)
        if (t.role == TrackRole::Lead) { lead = &t; break; }
    CHECK(lead != nullptr);
    const Section* v1 = nullptr;
    const Section* v2 = nullptr;
    for (const auto& s : c.sections) {
        if (s.label == "verse") v1 = &s;
        if (s.label == "verse2") v2 = &s;
    }
    CHECK(v1 && v2);
    const Tick a0 = c.timeMap.barToTick(v1->startBar), a1 = c.timeMap.barToTick(v1->startBar + v1->bars);
    const Tick b0 = c.timeMap.barToTick(v2->startBar), b1 = c.timeMap.barToTick(v2->startBar + v2->bars);
    const auto first = notesIn(*lead, a0, a1), second = notesIn(*lead, b0, b1);
    CHECK(!first.empty());
    // 2. same rhythm.
    CHECK(first.size() == second.size());
    int low = 127, high = 0;
    for (const auto& n : lead->notes) { low = std::min(low, n.pitch); high = std::max(high, n.pitch); }
    for (std::size_t i = 0; i < first.size(); ++i) {
        CHECK(second[i].start - b0 == first[i].start - a0);
        CHECK(second[i].duration == first[i].duration);
        if (!strongBeat(c, second[i].start)) continue;
        const ChordEvent* now = chordAt(c, second[i].start);
        if (!now || now->pitchClasses.empty()) continue;
        // 3. fitted unless unreachable.
        bool reachable = false;
        for (int d = -5; d <= 5; ++d)
            if (d != 0 && second[i].pitch + d >= low && second[i].pitch + d <= high && tone(*now, second[i].pitch + d)) reachable = true;
        if (!tone(*now, second[i].pitch) && reachable) std::fprintf(stderr, "verse 2 strong beat at %lld off the chord\n", static_cast<long long>(second[i].start));
        CHECK(tone(*now, second[i].pitch) || !reachable);
        // 4. not copied verbatim over a different chord.
        if (!tone(*now, first[i].pitch) && reachable) CHECK(second[i].pitch != first[i].pitch);
    }

    // 5. off: nothing restated; deterministic.
    ComposeReport off;
    auto plain = composeSong(request(false), &off);
    auto plain2 = composeSong(request(false));
    CHECK(plain.ok() && plain2.ok());
    CHECK(std::none_of(off.notes.begin(), off.notes.end(), [](const std::string& n) { return n.find("restates") != std::string::npos; }));
    CHECK(plain.value().tracks.size() == plain2.value().tracks.size());
    for (std::size_t t = 0; t < plain.value().tracks.size(); ++t) {
        const auto& x = plain.value().tracks[t].notes;
        const auto& y = plain2.value().tracks[t].notes;
        CHECK(x.size() == y.size());
        for (std::size_t i = 0; i < x.size(); ++i) CHECK(x[i].start == y[i].start && x[i].pitch == y[i].pitch && x[i].duration == y[i].duration);
    }

    // 6. restatement over different chords.
    {
        // The catalog fixture (D minor, i-VI-III-VII) changes chord every bar, so bars 1-4 and 5-8 would hold the same chords.
        // This case holds each chord for two bars: i in bars 1-2, VI in 3-4, III (F major) in 5-6, VII in 7-8.
        Context fx = catalogFixtureContext();
        const std::vector<ChordEvent> perBar = fx.chords;
        for (std::size_t b = 0; b < fx.chords.size(); ++b) {
            fx.chords[b] = perBar[b / 2];
            fx.chords[b].start = perBar[b].start;
            fx.chords[b].duration = perBar[b].duration;
        }
        const Tick beat = fx.beatTicks(0);
        std::vector<Note> line;
        // bars 1-4 (0-based 0-3): beat 1 and 3 chord tones of i (D F A) and VI (Bb D F); beats 2 and 4 passing tones.
        const int strong[4][2] = {{62, 65}, {62, 69}, {70, 62}, {65, 70}};
        const int weak[4][2] = {{64, 67}, {64, 67}, {72, 64}, {67, 72}};
        for (int b = 0; b < 4; ++b)
            for (int k = 0; k < 4; ++k) {
                const int pitch = k % 2 == 0 ? strong[b][k / 2] : weak[b][k / 2];
                line.push_back({0, fx.barTick(b) + k * beat, beat, pitch, 90});
            }
        int refit = 0;
        const auto moved = restateSection(line, fx, fx.barTick(0), fx.barTick(4), fx.barTick(4) - fx.barTick(0), 55, 79, &refit);
        CHECK(moved.size() == line.size());
        const ChordEvent* bar5 = fx.chordAt(fx.barTick(4));
        CHECK(bar5 && fx.chordAt(fx.barTick(0)) && bar5->root != fx.chordAt(fx.barTick(0))->root);  // the chords really differ
        for (std::size_t i = 0; i < line.size(); ++i) {
            CHECK(moved[i].start == line[i].start + (fx.barTick(4) - fx.barTick(0)));
            CHECK(moved[i].duration == line[i].duration && moved[i].velocity == line[i].velocity);
            const Tick pos = (moved[i].start - fx.barTick(0)) % (4 * beat);
            const bool isStrong = pos == 0 || pos == 2 * beat;
            if (!isStrong) {
                CHECK(moved[i].pitch == line[i].pitch);
                continue;
            }
            const ChordEvent* ch = fx.chordAt(moved[i].start);
            CHECK(ch != nullptr && tone(*ch, moved[i].pitch));
        }
        CHECK(moved.front().pitch != 62);  // D on beat 1 of bar 5 (F major) re-fitted
        CHECK(refit >= 1);
    }

    // 7. package request keeps the switches.
    {
        ComposeRequest on = request(true);
        on.independentBass = true;
        on.guardPadBass = true;
        const auto back = mg::exporter::requestFromJson(mg::exporter::requestToJson(on));
        CHECK(back.reuseTheme && back.independentBass && back.guardPadBass);
        const Json withoutSwitches = mg::exporter::requestToJson(request(false));
        CHECK(!withoutSwitches.contains("reuseTheme") && !withoutSwitches.contains("independentBass") && !withoutSwitches.contains("guardPadBass"));
        CHECK(!mg::exporter::requestFromJson(withoutSwitches).reuseTheme);
    }

    std::printf("verse_theme_reuse_check: OK\n");
    return 0;
}
