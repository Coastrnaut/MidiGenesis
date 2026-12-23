// MG-4194 core.mg4194.key_signature: export version 3 writes a key without an exact signature with the major or minor
// signature of its root and its third; church modes keep F3-03.
//   rule      every built-in scale on every root (276 keys): the written FF 59 matches the rule taken from the scale's own
//             notes (minor third 3 without major third 4: the root's minor signature; otherwise the root's major one);
//             PF-1: the rule before MG-4194 fails on exactly minor_pentatonic, blues, hungarian_minor, hirajoshi, octatonic_wh;
//   versions  versions 1 and 2 write the signature of the rule before MG-4194 (their bytes do not change);
//   notes     the note events of every export equal those of the same song in C major (PF-2: a moved note is caught);
//   changes   a key change to E hirajoshi at bar 2 is written at that bar with 1 sharp, minor; appendKeySignature (the MG
//             Chart writer's path) gives the same bytes;
//   remark    A minor_pentatonic: "written as a minor key signature (A minor, no sharps or flats)";
//   old file  three sharps beside "mg:key A minor_pentatonic" (a file written before) reads back as A minor_pentatonic;
//             without the text as A major (PF-3); a new file reads back too.
//   score     score.musicxml (toMusicXml, the bundle's score) follows the same rule of the third for every scale that is not
//             a church mode (the MIDI file and score.abc already do); PF-4: the choice before (minor only for four names)
//             fails on exactly the same five scales. Church modes keep the score's earlier signature (out of scope).
// Qt-free (mg_core only), offline. specs/4194-mg-4194-key-signature-of-near-keys.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

struct Sig {
    int sf = 0;
    bool minor = false;
    bool operator==(const Sig&) const = default;
};

// Sharps (+) or flats (-) of the major key on pitch class pc, written independently of the product: C G D A E B F# (sharps)
// and F Bb Eb Ab Db (flats); pitch class 6 is F# major (6 sharps).
int majorSf(int pc) {
    static const int sf[12] = {0, -5, 2, -3, 4, -1, 6, 1, -4, 3, -2, 5};
    return sf[((pc % 12) + 12) % 12];
}
bool has(const std::vector<int>& in, int i) { return std::find(in.begin(), in.end(), i) != in.end(); }
int modeOffset(const std::string& s) {
    if (s == "dorian") return 2;
    if (s == "phrygian") return 4;
    if (s == "lydian") return 5;
    if (s == "mixolydian") return 7;
    if (s == "locrian") return 11;
    return -1;
}
bool minorMode(const std::string& s) { return s == "dorian" || s == "phrygian" || s == "locrian"; }

// The rule of the spec, from the scale's notes.
Sig expected(int tonic, const theory::Scale& s) {
    if (const int off = modeOffset(s.name); off >= 0) return {majorSf(tonic - off), minorMode(s.name)};
    if (has(s.intervals, 3) && !has(s.intervals, 4)) return {majorSf(tonic + 3), true};
    return {majorSf(tonic), false};
}
// PF-1: the version 3 choice before MG-4194 (and the version 1/2 rule): minor only for the four minor-named scales.
Sig before(int tonic, const std::string& name, bool modes) {
    if (const int off = modeOffset(name); modes && off >= 0) return {majorSf(tonic - off), minorMode(name)};
    const bool minor = name == "minor" || name == "aeolian" || name == "harmonic_minor" || name == "melodic_minor";
    return {minor ? majorSf(tonic + 3) : majorSf(tonic), minor};
}

Composition song(int tonic, const std::string& scale) {
    Composition c;
    c.key = KeySignature{tonic, scale};
    c.keyDeclared = true;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Note n;
    n.id = c.allocateId();
    n.pitch = 57;
    n.start = 0;
    n.duration = 480;
    n.velocity = 90;
    t.notes.push_back(n);
    n.id = c.allocateId();
    n.pitch = 60;
    n.start = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

// The key signatures of the conductor track, as (tick, sf, minor).
std::vector<std::pair<Tick, Sig>> signatures(const midi::SmfFile& f) {
    std::vector<std::pair<Tick, Sig>> out;
    for (const auto& e : f.tracks.front().events)
        if (e.isMeta() && e.metaType == 0x59 && e.data.size() == 2)
            out.push_back({e.tick, {static_cast<int>(static_cast<std::int8_t>(e.data[0])), e.data[1] == 1}});
    return out;
}
// Every event of the part tracks (the notes and what goes with them), as bytes.
std::vector<std::uint8_t> partEvents(midi::SmfFile f) {
    f.tracks.erase(f.tracks.begin());
    return midi::writeSmf(f);
}

int rule() {
    int keys = 0;
    std::vector<std::string> changed;  // scales where the rule before differs (PF-1)
    const auto plainNotes = partEvents(midi::compositionToSmf(song(0, "major")));
    for (const auto& scale : theory::builtinScales()) {
        for (int tonic = 0; tonic < 12; ++tonic) {
            const Composition c = song(tonic, scale.name);
            const auto f = midi::compositionToSmf(c, midi::SmfExportVersion::V3);
            const auto sigs = signatures(f);
            CHECK(sigs.size() == 1 && sigs.front().first == 0);
            const Sig want = expected(tonic, scale);
            if (!(sigs.front().second == want))
                std::fprintf(stderr, "%d %s: written %d/%d, expected %d/%d\n", tonic, scale.name.c_str(), sigs.front().second.sf,
                             sigs.front().second.minor, want.sf, want.minor);
            CHECK(sigs.front().second == want);
            if (!(before(tonic, scale.name, true) == want) && std::find(changed.begin(), changed.end(), scale.name) == changed.end())
                changed.push_back(scale.name);
            // Versions 1 and 2: the rule before (no mode rule there), so their bytes stay as they were.
            for (auto v : {midi::SmfExportVersion::V1, midi::SmfExportVersion::V2}) {
                const auto old = signatures(midi::compositionToSmf(c, v));
                CHECK(old.size() == 1 && old.front().second == before(tonic, scale.name, false));
            }
            // No note changes: the part tracks equal those of the same song in C major.
            CHECK(partEvents(f) == plainNotes);
            ++keys;
        }
    }
    CHECK(keys == 276);
    std::sort(changed.begin(), changed.end());
    const std::vector<std::string> five{"blues", "hirajoshi", "hungarian_minor", "minor_pentatonic", "octatonic_wh"};
    CHECK(changed == five);  // PF-1: the present choice fails exactly here
    // PF-2: a moved note is caught by the note comparison.
    Composition moved = song(9, "minor_pentatonic");
    moved.tracks[0].notes[1].start += 10;
    CHECK(partEvents(midi::compositionToSmf(moved)) != plainNotes);
    return 0;
}

// The <key> of a score as (fifths, minor), from the first <key> element.
bool scoreKey(const std::string& xml, Sig& out) {
    const auto at = xml.find("<key><fifths>");
    if (at == std::string::npos) return false;
    const auto end = xml.find("</fifths>", at);
    if (end == std::string::npos) return false;
    out.sf = std::stoi(xml.substr(at + 13, end - at - 13));
    const auto mode = xml.substr(end, 40);
    if (mode.rfind("</fifths><mode>minor</mode>", 0) == 0) out.minor = true;
    else if (mode.rfind("</fifths><mode>major</mode>", 0) == 0) out.minor = false;
    else return false;
    return true;
}

int score() {
    int keys = 0;
    std::vector<std::string> changed;  // scales where the score's choice before differs (PF-4)
    for (const auto& scale : theory::builtinScales()) {
        const bool church = modeOffset(scale.name) >= 0;
        for (int tonic = 0; tonic < 12; ++tonic) {
            const auto xml = exporter::toMusicXml(song(tonic, scale.name));
            CHECK(xml.ok());
            Sig got;
            CHECK(scoreKey(xml.value().xml, got));
            const Sig want = church ? before(tonic, scale.name, false) : expected(tonic, scale);
            if (!(got == want))
                std::fprintf(stderr, "score %d %s: written %d/%d, expected %d/%d\n", tonic, scale.name.c_str(), got.sf, got.minor, want.sf, want.minor);
            CHECK(got == want);
            if (!church && !(before(tonic, scale.name, false) == want) && std::find(changed.begin(), changed.end(), scale.name) == changed.end())
                changed.push_back(scale.name);
            ++keys;
        }
    }
    CHECK(keys == 276);
    std::sort(changed.begin(), changed.end());
    const std::vector<std::string> five{"blues", "hirajoshi", "hungarian_minor", "minor_pentatonic", "octatonic_wh"};
    CHECK(changed == five);  // PF-4: the score's choice before fails exactly here
    // The MIDI file and the score of the same song agree: A minor_pentatonic is A minor in both.
    const auto f = midi::compositionToSmf(song(9, "minor_pentatonic"));
    const auto one = exporter::toMusicXml(song(9, "minor_pentatonic"));
    CHECK(one.ok());
    Sig got;
    CHECK(scoreKey(one.value().xml, got));
    CHECK(signatures(f).front().second == got);
    CHECK(got == (Sig{0, true}));
    return 0;
}

int changesAndChart() {
    Composition c = song(9, "minor_pentatonic");
    c.timeMap.setMeter(0, 4, 4);
    c.keyChanges.push_back({1, KeySignature{4, "hirajoshi"}});
    const auto sigs = signatures(midi::compositionToSmf(c));
    CHECK(sigs.size() == 2);
    CHECK(sigs[0].first == 0 && sigs[0].second == (Sig{0, true}));
    CHECK(sigs[1].first == c.timeMap.barToTick(1) && sigs[1].second == (Sig{1, true}));
    // The MG Chart writer's path.
    midi::RawTrack t;
    midi::appendKeySignature(t, 0, KeySignature{9, "minor_pentatonic"});
    CHECK(!t.events.empty() && t.events.front().metaType == 0x59);
    CHECK(t.events.front().data == (std::vector<std::uint8_t>{0, 1}));
    return 0;
}

bool hasLine(const std::vector<std::string>& lines, const std::string& s) { return std::find(lines.begin(), lines.end(), s) != lines.end(); }

int remark() {
    midi::SmfExportReport rep;
    (void)midi::compositionToSmf(song(9, "minor_pentatonic"), midi::SmfExportVersion::V3, &rep);
    CHECK(rep.keyApprox.size() == 1 && rep.keyApprox.front().writtenMinor && rep.keyApprox.front().sharpsFlats == 0);
    const auto lines = exporter::midiExportReportLines(rep);
    CHECK(hasLine(lines, "midi_key_approximated: key A minor_pentatonic at bar 1 written as a minor key signature (A minor, no sharps or "
                         "flats); the exact key is kept in an mg:key text event"));
    midi::SmfExportReport blues;
    (void)midi::compositionToSmf(song(9, "blues"), midi::SmfExportVersion::V3, &blues);
    CHECK(hasLine(exporter::midiExportReportLines(blues), "midi_key_approximated: key A blues at bar 1 written as a minor key signature (A minor, "
                                                          "no sharps or flats); the exact key is kept in an mg:key text event"));
    return 0;
}

Result<Composition> readBack(const midi::SmfFile& f) {
    auto bytes = midi::writeSmf(f);
    auto parsed = midi::readSmf(bytes);
    if (!parsed) return parsed.error();
    midi::ImportReport rep;
    return midi::smfToComposition(parsed.value(), rep);
}

int oldFile() {
    // A new file reads back.
    {
        auto c = readBack(midi::compositionToSmf(song(9, "minor_pentatonic")));
        CHECK(c && c.value().key == (KeySignature{9, "minor_pentatonic"}));
    }
    // A file written before MG-4194: three sharps, major, beside the text.
    midi::SmfFile f = midi::compositionToSmf(song(9, "minor_pentatonic"));
    bool rewritten = false;
    for (auto& e : f.tracks.front().events)
        if (e.isMeta() && e.metaType == 0x59) {
            e.data = {3, 0};
            rewritten = true;
        }
    CHECK(rewritten);
    {
        auto c = readBack(f);
        CHECK(c && c.value().key == (KeySignature{9, "minor_pentatonic"}));
    }
    // PF-3: without the text the same file is A major, so the text is what brings the key back.
    auto& ev = f.tracks.front().events;
    ev.erase(std::remove_if(ev.begin(), ev.end(), [](const midi::RawEvent& e) { return e.isMeta() && e.metaType == 0x01; }), ev.end());
    {
        auto c = readBack(f);
        CHECK(c && c.value().key == (KeySignature{9, "major"}));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(mg4194_key_signature_check) {
    int fails = 0;
    fails += rule();
    fails += changesAndChart();
    fails += remark();
    fails += oldFile();
    fails += score();
    if (fails) {
        std::fprintf(stderr, "mg4194_key_signature_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("mg4194_key_signature_check: OK\n");
    return 0;
}
