// Qt-free MusicXML fidelity check (MG-102; research paper/code mismatch item 10, claim C08 "differences are
// enumerable"): links only mg_core and runs in every preset including the core-only one. The MusicXML export writes
// tempo changes after bar 0 (a <direction> with <metronome> and <sound tempo> in the right measure, with a sounding
// <offset> when the change falls inside a note) and key changes (<attributes><key> in the measure where the key changes,
// in every part, with notes spelled in the new key); whatever it still cannot write is listed in the fidelity report
// (MusicXmlReport::unsupported) instead of being dropped silently: tempo/key changes after the last measure, tempi that
// are not whole BPM (notes of one onset with different lengths and duplicate pitches are kept as further voices since
// MG-1267/MG-1268). Scores without such
// changes export byte-identically to the previous exporter (pinned SHA-256 values below).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

// Text of <measure number="n"> of part `part` ("" when absent).
std::string measure(const std::string& xml, const std::string& part, int n) {
    const auto p = xml.find("<part id=\"" + part + "\">");
    if (p == std::string::npos) return {};
    const auto m = xml.find("<measure number=\"" + std::to_string(n) + "\">", p);
    if (m == std::string::npos) return {};
    const auto e = xml.find("</measure>", m);
    const auto partEnd = xml.find("</part>", p);
    if (e == std::string::npos || m > partEnd) return {};
    return xml.substr(m, e - m);
}

std::size_t count(const std::string& s, const std::string& needle) {
    std::size_t n = 0;
    for (auto p = s.find(needle); p != std::string::npos; p = s.find(needle, p + needle.size())) ++n;
    return n;
}

bool listed(const exporter::MusicXmlReport& r, const std::string& needle) {
    return std::any_of(r.unsupported.begin(), r.unsupported.end(), [&](const std::string& u) { return u.find(needle) != std::string::npos; });
}

// The hand-made score of test_export's musicXmlWellFormedAndStructured (G major, 96 BPM, 3/4, a tied note).
Composition plain() {
    Composition c;
    c.key = {7, "major"};
    c.timeMap.setTempo(0, 96);
    c.timeMap.setMeter(0, 3, 4);
    Track t;
    t.id = c.allocateId();
    t.role = TrackRole::Lead;
    t.name = "Melody";
    t.program = 73;
    t.notes = {{c.allocateId(), 0, 480, 67, 90}, {c.allocateId(), 480, 960, 71, 90}, {c.allocateId(), 1440 - 240, 960, 74, 90, Articulation::Staccato}};
    c.tracks.push_back(t);
    return c;
}

// Four bars of 4/4 quarter notes on E flat / D sharp (MIDI 63) in two parts; 120 BPM at the start.
Composition withChanges() {
    Composition c;
    c.title = "Changes";
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    for (int part = 0; part < 2; ++part) {
        Track t;
        t.id = c.allocateId();
        t.role = part == 0 ? TrackRole::Lead : TrackRole::Bass;
        t.name = part == 0 ? "Lead" : "Bass";
        t.channel = part;
        for (int i = 0; i < 16; ++i) t.notes.push_back({c.allocateId(), i * 480, 480, part == 0 ? 63 : 39, 90});
        c.tracks.push_back(t);
    }
    c.timeMap.setTempo(c.timeMap.barToTick(1), 140);        // on the barline of measure 2
    c.timeMap.setTempo(c.timeMap.barToTick(2) + 720, 100);  // inside the second quarter of measure 3
    c.keyChanges.push_back({2, {3, "major"}});                // E flat major from measure 3
    return c;
}

int checkPreservedGoldens() {
    // SHA-256 of the exporter's output before tempo/key changes were written (scores without such changes must not move).
    auto a = exporter::toMusicXml(plain());
    CHECK(a.ok());
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8,chorus:8,outro:4";
    r.seed = 21;
    auto song = gen::composeSong(r);
    CHECK(song.ok());
    CHECK(song->keyChanges.empty());
    auto b = exporter::toMusicXml(song.value());
    CHECK(b.ok());
    std::printf("golden plain=%s song=%s tempos=%zu\n", sha256Hex(a->xml).c_str(), sha256Hex(b->xml).c_str(), song->timeMap.tempos().size());
    // Version change (MG-1266/MG-1269, 2026-12-12): every score now carries dynamics marks from the velocities and the
    // song's drum track as a percussion part, so both pins moved. Previous version (kept for the record):
    // plain=271eb3444c7c61178afeba77611e61e10627495b814112e0bed605d5fe570d7c
    // song=0ae296c5b6b7a53909935e11da7fc8a3ae7f22826a8d7493fa914494167c9ff7
    CHECK(sha256Hex(a->xml) == "a3f10218dc3656c6fe2881f8d453551bf45256f7869aff00167e4c2eb4fedc37");
    // Version change (MG-2319, 2026-12-21): performed onsets off the 1/32 grid are kept as note attack offsets, so the
    // generated song's pin moved (only attack attributes were added). Previous version:
    // song=50938f51964b9dc67783ac89df17b59d29dc573bdf862fb57a962feb34491ad8
    // Version change (MG-3844 FR-001, 2026-12-24): a new song has no theme note in a section below its track's entry energy.
    // By the earlier rule, asked for by name, the song still gives its previous pin.
    CHECK(sha256Hex(b->xml) == "391e17fbfa31bb0bbf9dd709bf941447a8298fb9fe5830c818c0974e1794ac0c");
    r.themeBelowEntryEnergy = true;
    auto earlier = gen::composeSong(r);
    CHECK(earlier.ok());
    auto e = exporter::toMusicXml(earlier.value());
    CHECK(e.ok());
    CHECK(sha256Hex(e->xml) == "77f53ff827e417b80851bd22251466244e6631643c399a332493f6005f056bfd");
    return 0;
}

int checkTempoAndKeyChanges() {
    const Composition c = withChanges();
    auto x = exporter::toMusicXml(c);
    CHECK(x.ok());
    const std::string& xml = x->xml;
    CHECK(exporter::checkMusicXmlStructure(xml).empty());
    CHECK(x->parts == 2 && x->measures == 4);
    // Tempo: 120 at the start, 140 at the start of measure 2, 100 half a beat into the second note of measure 3.
    const std::string m1 = measure(xml, "P1", 1), m2 = measure(xml, "P1", 2), m3 = measure(xml, "P1", 3), m4 = measure(xml, "P1", 4);
    CHECK(m1.find("<sound tempo=\"120\"/>") != std::string::npos);
    CHECK(m2.find("<per-minute>140</per-minute>") != std::string::npos && m2.find("<sound tempo=\"140\"/>") != std::string::npos);
    CHECK(m2.find("<sound tempo=\"140\"/>") < m2.find("<note>"));  // on the barline: before the first note, no offset
    CHECK(m2.find("<offset") == std::string::npos);
    CHECK(m3.find("<per-minute>100</per-minute>") != std::string::npos && m3.find("<sound tempo=\"100\"/>") != std::string::npos);
    CHECK(m3.find("<offset sound=\"yes\">240</offset>") != std::string::npos);
    CHECK(count(m3, "<note>") >= 4 && m3.find("<sound tempo=\"100\"/>") > m3.find("<note>"));  // after the first note
    CHECK(count(xml, "<sound tempo=") == 3);
    CHECK(measure(xml, "P2", 2).find("<sound") == std::string::npos);  // tempo directions only in the first part
    CHECK(m4.find("<sound") == std::string::npos);
    // Key: C major (fifths 0) in measure 1, E flat major (fifths -3) from measure 3 in both parts, nothing in 2 and 4.
    CHECK(m1.find("<key><fifths>0</fifths><mode>major</mode></key>") != std::string::npos);
    CHECK(m2.find("<key>") == std::string::npos && m4.find("<key>") == std::string::npos);
    for (const char* part : {"P1", "P2"}) {
        const std::string k = measure(xml, part, 3);
        CHECK(k.find("<attributes><key><fifths>-3</fifths><mode>major</mode></key></attributes>") != std::string::npos);
        CHECK(k.find("<divisions>") == std::string::npos && k.find("<time>") == std::string::npos);
        CHECK(k.find("<attributes>") < k.find("<note>"));
        // Spelled in the key: D sharp before the change, E flat after it.
        CHECK(measure(xml, part, 1).find("<step>D</step><alter>1</alter>") != std::string::npos);
        CHECK(k.find("<step>E</step><alter>-1</alter>") != std::string::npos && k.find("<step>D</step>") == std::string::npos);
    }
    // Nothing about tempo or key is reported as dropped any more.
    CHECK(!listed(x.value(), "tempo") && !listed(x.value(), "key"));
    return 0;
}

int checkFidelityReport() {
    // Changes past the last measure, fractional tempi, chords with mixed lengths and duplicate pitches are reported.
    Composition c = withChanges();
    c.timeMap.setTempo(c.timeMap.barToTick(9), 90);
    c.keyChanges.push_back({12, {2, "major"}});
    auto late = exporter::toMusicXml(c);
    CHECK(late.ok());
    CHECK(listed(late.value(), "tempo change after the last measure"));
    CHECK(listed(late.value(), "key change after the last measure"));
    CHECK(count(late->xml, "<sound tempo=") == 3 && count(late->xml, "<per-minute>90<") == 0);

    Composition f = plain();
    f.timeMap.setTempo(0, 96.5);
    auto frac = exporter::toMusicXml(f);
    CHECK(frac.ok() && listed(frac.value(), "rounded to whole BPM"));
    CHECK(!listed(exporter::toMusicXml(plain()).value(), "rounded to whole BPM"));

    Composition chord = plain();
    chord.tracks[0].notes.push_back({chord.allocateId(), 0, 240, 71, 80});  // same onset as the 480-tick G, shorter
    chord.tracks[0].notes.push_back({chord.allocateId(), 0, 480, 67, 70});  // duplicate G at the same onset
    auto mixed = exporter::toMusicXml(chord);
    CHECK(mixed.ok());
    // MG-1267/MG-1268: mixed lengths and duplicate pitches are kept as further voices, so nothing is listed for them.
    CHECK(!listed(mixed.value(), "different lengths") && !listed(mixed.value(), "duplicate pitches"));
    CHECK(mixed->xml.find("<voice>2</voice>") != std::string::npos && mixed->xml.find("<voice>3</voice>") != std::string::npos);
    auto clean = exporter::toMusicXml(plain());
    CHECK(clean.ok() && clean->xml.find("<backup>") == std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN(musicxml_fidelity_core_check) {
    if (checkPreservedGoldens() != 0) return 1;
    if (checkTempoAndKeyChanges() != 0) return 1;
    if (checkFidelityReport() != 0) return 1;
    std::printf("musicxml_fidelity_check: OK\n");
    return 0;
}
