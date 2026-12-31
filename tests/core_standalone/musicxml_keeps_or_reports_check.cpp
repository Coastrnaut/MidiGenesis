// MG-3920 (part a of MG-2119, CAP-0502 AC-1): the MusicXML export keeps every tempo change, key change, doubled note and note
// length inside the song, or lists in the export report each one it cannot write. Qt-free; links only mg_core.
// The song: 7 bars of 4/4; tempo changes on the barline of bar 2, inside bar 3 and on the barline of bar 6; key changes at
// bar 3 (E flat major), two at bar 5 (G major, then D major: the score shows only the last) and at bar 6 (D lydian, written
// as D major, so the score writes no new key); a doubled note and a note that lasts 2 bars. The score is read back
// with readMusicXml. Planted fault `silent-key`: the same report with its key items removed must be refused.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/musicxml_import.h"
#include "midigenesis/export/package.h"

namespace {
using namespace mg;

// Key signature as fifths (sharps > 0, flats < 0); minor modes use their relative major.
int fifths(const KeySignature& k) {
    static const int sf[12] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};
    const bool minor = k.scale == "minor" || k.scale == "aeolian" || k.scale == "harmonic_minor" || k.scale == "melodic_minor";
    return sf[((minor ? k.tonic + 3 : k.tonic) % 12 + 12) % 12];
}

Composition planted() {
    Composition c;
    c.title = "Keeps or reports";
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.timeMap.setMeter(0, 4, 4);
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Lead;
    t.name = "Lead";
    for (int bar = 0; bar < 7; ++bar) {
        if (bar == 1 || bar == 2) continue;  // bars 2 and 3 hold the long note
        for (int q = 0; q < 4; ++q) t.notes.push_back({c.allocateId(), bar * 1920 + q * 480, 480, 67, 90});
    }
    t.notes.push_back({c.allocateId(), 1920, 3840, 72, 90});  // bars 2 and 3: one note over 2 bars
    t.notes.push_back({c.allocateId(), 0, 480, 67, 80});      // doubles the first note (same pitch, same onset)
    c.tracks.push_back(t);
    c.timeMap.setTempo(c.timeMap.barToTick(1), 140);        // barline of bar 2
    c.timeMap.setTempo(c.timeMap.barToTick(2) + 720, 100);  // inside bar 3
    c.timeMap.setTempo(c.timeMap.barToTick(5), 90);         // barline of bar 6
    c.keyChanges.push_back({2, {3, "major"}});   // bar 3: E flat major
    c.keyChanges.push_back({4, {7, "major"}});   // bar 5: G major, replaced in the same bar
    c.keyChanges.push_back({4, {2, "major"}});   // bar 5: D major
    c.keyChanges.push_back({5, {2, "lydian"}});  // bar 6: D lydian, written as D major: no new key
    return c;
}

bool reported(const std::vector<exporter::ExportDrop>& drops, const std::string& disposition, int bar1) {
    const std::string at = "at bar " + std::to_string(bar1) + ":";
    return std::any_of(drops.begin(), drops.end(), [&](const exporter::ExportDrop& d) {
        return d.kind == "key_change" && d.disposition == disposition && d.detail.find(at) != std::string::npos;
    });
}

// Problems of one export: "" when everything is kept or reported.
std::string problems(const Composition& c, const exporter::MusicXmlReport& rep) {
    auto back = exporter::readMusicXml(rep.xml);
    if (!back.ok()) return "score does not read back: " + back.error().message;
    const Composition& s = back.value().song;
    std::string out;
    auto fail = [&out](const std::string& m) { out += (out.empty() ? "" : "; ") + m; };
    for (const auto& tc : c.timeMap.tempos()) {
        const auto& got = s.timeMap.tempos();
        const bool kept = std::any_of(got.begin(), got.end(), [&](const TempoChange& b) {
            return b.tick == tc.tick && std::lround(b.bpm()) == std::lround(tc.bpm());
        });
        if (!kept) fail("tempo " + std::to_string(std::lround(tc.bpm())) + " at tick " + std::to_string(tc.tick) + " missing");
    }
    auto keyAt = [&s](int bar0) {
        KeySignature k = s.key;
        int best = -1;
        for (const auto& kc : s.keyChanges)
            if (kc.bar <= bar0 && kc.bar >= best) { best = kc.bar; k = kc.key; }
        return fifths(k);
    };
    if (keyAt(2) != fifths({3, "major"})) fail("bar 3 key missing");
    if (keyAt(4) != fifths({2, "major"})) fail("bar 5 key missing");
    if (!reported(rep.drops, "dropped", 5)) fail("first bar 5 key change not reported dropped");
    if (!reported(rep.drops, "changed", 6)) fail("bar 6 key change (same signature) not reported");
    if (reported(rep.drops, "dropped", 3) || reported(rep.drops, "changed", 3)) fail("bar 3 key change reported though it is written");
    int copies = 0;
    Tick longLength = 0;
    for (const auto& t : s.tracks)
        for (const auto& n : t.notes) {
            if (n.start == 0 && n.pitch == 67) ++copies;
            if (n.start == 1920 && n.pitch == 72) longLength += n.duration;
        }
    if (copies != 2) fail("doubled note: " + std::to_string(copies) + " copies read back");
    if (longLength != 3840) fail("tied note length " + std::to_string(longLength) + " (want 3840)");
    return out;
}
}  // namespace

MG_TEST_MAIN(musicxml_keeps_or_reports_check) {
    const Composition c = planted();
    auto rep = exporter::toMusicXml(c);
    if (!rep.ok()) { std::fprintf(stderr, "export failed: %s\n", rep.error().message.c_str()); return 1; }
    const std::string p = problems(c, rep.value());
    if (!p.empty()) { std::fprintf(stderr, "musicxml_keeps_or_reports_check: %s\n", p.c_str()); return 1; }
    exporter::MusicXmlReport silent = rep.value();  // planted fault silent-key
    silent.drops.erase(std::remove_if(silent.drops.begin(), silent.drops.end(), [](const exporter::ExportDrop& d) { return d.kind == "key_change"; }),
                       silent.drops.end());
    if (problems(c, silent).empty()) { std::fprintf(stderr, "planted fault silent-key not caught\n"); return 1; }
    Composition plain = c;  // one written change: no key item
    plain.keyChanges = {{2, {3, "major"}}};
    auto p2 = exporter::toMusicXml(plain);
    if (!p2.ok() || std::any_of(p2.value().drops.begin(), p2.value().drops.end(), [](const exporter::ExportDrop& d) { return d.kind == "key_change"; })) {
        std::fprintf(stderr, "a written key change was reported\n");
        return 1;
    }
    // Five copies of one note: each is in the score, or its loss is reported as duplicate_note / dropped; never silent.
    Composition copies = plain;
    for (int i = 0; i < 3; ++i) copies.tracks[0].notes.push_back({copies.allocateId(), 0, 480, 67, 70 - i});
    auto p5 = exporter::toMusicXml(copies);
    const auto read = p5.ok() ? exporter::readMusicXml(p5.value().xml) : Result<exporter::ScoreImport>::fail("export", "failed");
    std::ptrdiff_t kept = 0;
    if (read.ok())
        for (const auto& t : read.value().song.tracks)
            kept += std::count_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.start == 0 && n.pitch == 67 && n.duration == 480; });
    const std::ptrdiff_t listed = !p5.ok() ? 0 : std::count_if(p5.value().drops.begin(), p5.value().drops.end(), [](const exporter::ExportDrop& d) { return d.kind == "duplicate_note" && d.disposition == "dropped"; });
    if (kept < 1 || kept + listed != 5) {
        std::fprintf(stderr, "five copies of one note: %d in the score, %d reported\n", static_cast<int>(kept), static_cast<int>(listed));
        return 1;
    }
    // Three changes in one bar: the score shows the third, the first two are reported. A change after the last bar (bar 9 of 7)
    // has its one item, and none that says it was replaced or written as no change.
    Composition more = c;
    more.keyChanges = {{4, {7, "major"}}, {4, {9, "major"}}, {4, {2, "major"}}, {8, {2, "major"}}};
    auto p3 = exporter::toMusicXml(more);
    if (!p3.ok()) { std::fprintf(stderr, "export failed: %s\n", p3.error().message.c_str()); return 1; }
    int inBar5 = 0, afterEnd = 0, keyItems = 0;
    for (const auto& d : p3.value().drops) {
        if (d.kind != "key_change") continue;
        ++keyItems;
        if (d.disposition == "dropped" && d.detail.find("replaced by a later key change in bar 5") != std::string::npos) ++inBar5;
        if (d.disposition == "dropped" && d.detail.find("at bar 9 is after the last measure") != std::string::npos) ++afterEnd;
    }
    if (keyItems != 3 || inBar5 != 2 || afterEnd != 1) {
        std::fprintf(stderr, "three changes in bar 5 and one after the end: %d key items, %d replaced, %d after the end (want 3, 2, 1)\n", keyItems, inBar5, afterEnd);
        return 1;
    }
    std::printf("musicxml_keeps_or_reports_check: OK\n");
    return 0;
}
