// MG-1140 S3: excerpt start (b5 test 3) and section at the start bar (b5 test 23), on planted compositions; the
// section map comes through the product SMF export and import (markers, MG-830).
//   listening_excerpt_check
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

#include "midigenesis/analysis/listening_excerpt.h"
#include "midigenesis/midi/smf.h"
#include "mg_test_main.h"

namespace {

namespace L = mg::analysis::listen;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

// One note per bar on a single track, `bars` bars from tick 0; optional last-note end override.
mg::Composition song(int bars) {
    mg::Composition c;
    c.timeMap.setTempo(0, 120.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < bars; ++b) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = c.timeMap.barToTick(b);
        n.duration = c.timeMap.ticksPerBar(b);
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Composition withLength(mg::Tick lastOff) {
    mg::Composition c = song(1);
    c.tracks[0].notes[0].duration = lastOff;
    return c;
}

void startCases() {
    {  // 4/4 at 120 bpm, 100 bars: L = 200 s, 30% = 60.0 s exactly, start bar 31.
        auto e = L::excerptStart(song(100));
        expect(std::fabs(e.lengthSeconds - 200.0) < 1e-9, "L = 200 s");
        expect(e.startBar == 31 && e.startBarIndex == 30, "start bar 31 (got " + std::to_string(e.startBar) + ")");
        expect(std::fabs(e.startSeconds - 60.0) < 1e-9, "S = 60.0");
        expect(std::fabs(e.startFraction - 0.3) < 1e-12, "start_fraction 0.3000");
    }
    {  // tempo change and 3/4 -> 7/8 meter changes before 30%: first bar line at or after 0.30 L (brute force).
        auto c = song(1);
        c.timeMap.setMeter(4, 3, 4);
        c.timeMap.setMeter(12, 7, 8);
        c.timeMap.setTempo(c.timeMap.barToTick(8), 90.0);
        c.tracks[0].notes[0].duration = c.timeMap.barToTick(80);
        auto e = L::excerptStart(c);
        const double len = c.timeMap.tickToSeconds(c.timeMap.barToTick(80));
        int k = 0;
        while (c.timeMap.tickToSeconds(c.timeMap.barToTick(k)) < 0.30 * len - 1e-9) ++k;
        expect(e.startBarIndex == k, "tempo/meter map start bar " + std::to_string(e.startBarIndex) + " vs " + std::to_string(k));
        expect(e.startBarIndex > 0 && c.timeMap.tickToSeconds(c.timeMap.barToTick(k - 1)) < 0.30 * len, "previous bar line before 30%");
        expect(std::fabs(e.startSeconds - c.timeMap.tickToSeconds(c.timeMap.barToTick(k))) < 1e-9, "S on the bar line");
    }
    {  // L = 59.9 s: bar 1; L = 60.0 s: the 30% rule (18 s = bar 10).
        auto a = L::excerptStart(withLength(57504));  // 59.9 s at 120 bpm, ppq 480
        expect(a.startBar == 1 && a.startSeconds == 0.0 && a.startFraction == 0.0, "L = 59.9 s starts at bar 1");
        auto b = L::excerptStart(withLength(57600));
        expect(std::fabs(b.lengthSeconds - 60.0) < 1e-12 && b.startBar == 10, "L = 60.0 s uses the 30% rule (bar 10)");
    }
    {  // The last note-off sets L, not a trailing tempo event.
        auto c = song(100);
        c.timeMap.setTempo(c.timeMap.barToTick(150), 60.0);
        auto e = L::excerptStart(c);
        expect(std::fabs(e.lengthSeconds - 200.0) < 1e-9 && e.startBar == 31, "trailing tempo event ignored");
        auto none = L::excerptStart(mg::Composition{});
        expect(none.noNotes && none.startBar == 1, "no notes: bar 1, flagged");
    }
}

mg::Composition roundTrip(const mg::Composition& c, int& warnings) {
    auto smf = mg::midi::compositionToSmf(c);
    auto bytes = mg::midi::writeSmf(smf);
    auto back = mg::midi::readSmf(bytes);
    mg::midi::ImportReport rep;
    auto comp = mg::midi::smfToComposition(back.value(), rep);
    warnings = static_cast<int>(rep.warnings.size());
    return comp.value();
}

void sectionCases() {
    auto c = song(100);
    c.sections = {{"intro", "intro", 0, 8}, {"verse", "verse", 8, 16}, {"chorus2", "chorus", 24, 76}};
    int warnings = 0;
    auto imported = roundTrip(c, warnings);
    expect(imported.sections.size() == 3, "three sections imported from markers");
    auto e = L::excerptStart(imported);
    auto s = L::sectionAtBar(imported, e.startBarIndex);
    expect(s.status == "in_section" && s.label == "chorus2" && s.type == "chorus" && s.index == 3 && s.count == 3,
           "bar 31 in chorus2 (chorus), 3 of 3 (got " + s.status + " " + s.label + " " + s.type + ")");
    char frac[16];
    std::snprintf(frac, sizeof frac, "%.4f", e.startFraction);
    expect(std::string(frac) == "0.3000", "start_fraction 0.3000");

    auto plain = song(100);
    expect(L::sectionAtBar(roundTrip(plain, warnings), 30).status == "no_sections", "no markers: no_sections");
    auto late = song(100);
    late.sections = {{"verse", "verse", 39, 61}};
    auto lateIn = roundTrip(late, warnings);
    expect(L::sectionAtBar(lateIn, 30).status == "before_first", "one marker at bar 40: before_first");

    // Overlapping hand-made map: the largest startBar wins.
    auto ov = song(10);
    ov.sections = {{"a", "verse", 0, 10}, {"b", "chorus", 2, 4}};
    auto so = L::sectionAtBar(ov, 3);
    expect(so.label == "b" && so.index == 2, "largest startBar wins");

    // Label over 64 bytes cut at a UTF-8 boundary and flagged.
    std::string longLabel(63, 'x');
    longLabel += "\xC3\xA9tail";  // a 2-byte character across the 64-byte limit
    auto lg = song(4);
    lg.sections = {{longLabel, "custom", 0, 4}};
    auto sl = L::sectionAtBar(lg, 0);
    expect(sl.labelTruncated && sl.label == std::string(63, 'x'), "label cut at 63 bytes (UTF-8 boundary), flagged");
    bool t = false;
    expect(L::cutUtf8("short", 64, t) == "short" && !t, "short label kept");
}

}  // namespace

MG_TEST_MAIN(listening_excerpt_check) {
    startCases();
    sectionCases();
    if (g_failures) {
        std::cerr << "listening_excerpt_check: " << g_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "listening_excerpt_check: OK\n";
    return 0;
}
