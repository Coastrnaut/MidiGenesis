// MG-830 (R6-254) core.r6_smf_import_markers (RP-178 F3-01): MIDI import turns FF 06 markers into song sections or
// reports each marker it cannot use; nothing is dropped without a report line. Written before the implementation.
//  - a composed song (form with 4 sections) exported with SMF export version 3 and imported again keeps every section
//    label, start bar and bar count, with no marker warning; the V3 bytes are the same with and without a report;
//  - hand-built files: off-bar marker -> next bar + import.marker_misaligned; empty text, another text on a used bar,
//    a marker at/after the song end -> import.marker_unused each (counted in droppedMeta); the same text on two tracks is
//    merged silently; a file without markers has no sections and no marker warning.
// Qt-free, offline.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "smf_builder.h"

namespace {
using namespace mg;
using namespace mgtest_smf;
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
int countCode(const midi::ImportReport& r, const std::string& code) {
    int n = 0;
    for (const auto& w : r.warnings) n += w.code == code;
    return n;
}
bool importBytes(const std::vector<std::uint8_t>& bytes, Composition& out, midi::ImportReport& rep) {
    auto f = midi::readSmf(bytes);
    if (!f) return false;
    auto c = midi::smfToComposition(f.value(), rep);
    if (!c) return false;
    out = c.value();
    return true;
}
std::string sectionsText(const Composition& c) {
    std::string s;
    for (const auto& x : c.sections) s += x.label + "@" + std::to_string(x.startBar) + "+" + std::to_string(x.bars) + " ";
    return s;
}

void composedRoundTrip() {
    gen::ComposeRequest req;
    req.title = "Marker round trip";
    req.preset = "progressive_trance";
    req.form = "intro:4,verse1:8,chorus1:8,outro:4";
    req.seed = 7;
    auto c = gen::composeSong(req);
    check(c.ok(), "composeSong");
    if (!c.ok()) return;
    const Composition& song = c.value();
    check(song.sections.size() == 4, "composed song has 4 sections");
    midi::SmfExportReport rep;
    const auto withReport = midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3, &rep));
    const auto withoutReport = midi::writeSmf(midi::compositionToSmf(song, midi::SmfExportVersion::V3));
    check(withReport == withoutReport, "SMF export version 3 bytes identical with and without a report");
    Composition back;
    midi::ImportReport ir;
    check(importBytes(withReport, back, ir), "import of the composed song");
    std::printf("composed: %s-> %s\n", sectionsText(song).c_str(), sectionsText(back).c_str());
    check(back.sections.size() == song.sections.size(), "section count kept");
    for (std::size_t i = 0; i < song.sections.size() && i < back.sections.size(); ++i) {
        check(back.sections[i].label == song.sections[i].label, "label " + song.sections[i].label);
        check(back.sections[i].startBar == song.sections[i].startBar, "start bar of " + song.sections[i].label);
        check(back.sections[i].bars == song.sections[i].bars, "bars of " + song.sections[i].label);
    }
    check(countCode(ir, "import.marker_unused") == 0 && countCode(ir, "import.marker_misaligned") == 0, "no marker warning");
    check(back.totalBars() == song.totalBars(), "total bars kept");
}

void handBuilt() {
    const Tick bar = 1920;
    {
        Composition c;
        midi::ImportReport r;
        auto bytes = file({{marker(0, "intro"), marker(2 * bar, "theme")}, {noteOn(0, 60), noteOff(4 * bar, 60)}}, 4 * bar);
        check(importBytes(bytes, c, r), "import aligned markers");
        check(c.sections.size() == 2 && c.sections[0].label == "intro" && c.sections[0].startBar == 0 && c.sections[0].bars == 2 &&
                  c.sections[1].label == "theme" && c.sections[1].startBar == 2 && c.sections[1].bars == 2,
              "aligned markers -> intro@0+2 theme@2+2 (got " + sectionsText(c) + ")");
        check(c.sections.size() == 2 && c.sections[0].type == "intro", "type from label");
        check(r.warnings.empty(), "aligned markers: no warning");
    }
    {
        Composition c;
        midi::ImportReport r;
        auto bytes = file({{marker(0, "a"), marker(bar + 100, "b")}, {noteOn(0, 60), noteOff(4 * bar, 60)}}, 4 * bar);
        check(importBytes(bytes, c, r), "import misaligned marker");
        check(c.sections.size() == 2 && c.sections[1].label == "b" && c.sections[1].startBar == 2 && c.sections[0].bars == 2,
              "misaligned marker starts at the next bar (got " + sectionsText(c) + ")");
        check(countCode(r, "import.marker_misaligned") == 1, "import.marker_misaligned reported once");
        bool tickNamed = false;
        for (const auto& w : r.warnings) tickNamed |= w.code == "import.marker_misaligned" && w.tick == bar + 100 && w.track == 0;
        check(tickNamed, "misaligned warning names track 0 and the marker tick");
    }
    {
        Composition c;
        midi::ImportReport r;
        // another text on bar 0, an empty text, a marker at the song end (bar 4); the kept label's type drops its digit
        auto bytes = file({{marker(0, "verse1"), marker(0, "other"), marker(bar, ""), marker(4 * bar, "late")}, {noteOn(0, 60), noteOff(4 * bar, 60)}},
                          4 * bar);
        check(importBytes(bytes, c, r), "import unusable markers");
        check(c.sections.size() == 1 && c.sections[0].label == "verse1" && c.sections[0].bars == 4 && c.sections[0].type == "verse",
              "only verse1 kept, to the end, type verse (got " + sectionsText(c) + ")");
        check(countCode(r, "import.marker_unused") == 3, "three import.marker_unused (other text on bar, empty, at end)");
        check(r.droppedMeta >= 3, "unused markers counted as dropped meta events");
    }
    {
        Composition c;
        midi::ImportReport r;
        auto bytes = file({{marker(0, "intro")}, {marker(0, "intro"), noteOn(0, 60), noteOff(2 * bar, 60)}}, 2 * bar);
        check(importBytes(bytes, c, r), "import duplicate markers");
        check(c.sections.size() == 1 && c.sections[0].bars == 2, "same text on two tracks merged (got " + sectionsText(c) + ")");
        check(r.warnings.empty(), "duplicate same-text marker: no warning");
    }
    {
        Composition c;
        midi::ImportReport r;
        auto bytes = file({{}, {noteOn(0, 60), noteOff(2 * bar, 60)}}, 2 * bar);
        check(importBytes(bytes, c, r), "import without markers");
        check(c.sections.empty() && r.warnings.empty(), "no markers -> no sections, no warning");
    }
}
}  // namespace

MG_TEST_MAIN(r6_smf_import_markers_check) {
    composedRoundTrip();
    handBuilt();
    if (failures) {
        std::printf("r6_smf_import_markers_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_smf_import_markers_check: OK\n");
    return 0;
}
