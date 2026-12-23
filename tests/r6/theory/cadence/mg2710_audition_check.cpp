// MG-2710 tests (written from spec.md, data-model.md and contracts/theory-check-cadence.md only).
//  ac02 (US2, PF-3, PF-6): a planted three-phrase passage: (a) both modes PAC -> agree, ambiguity_source none;
//    (b) the realised final span an open fifth while the chord map says I -> realised_unlabelled, coverage null (the
//    realised mode has no finding there, US2 scenario 3); (c) the same notes without a chord map -> no_chord_map;
//    rows sorted by tick; coverage_floor equals the realised report's; JSON schema and fields.
//  ac03 SONG (US3, PF-4, PF-5): a phrase ending on V in C major gives HC with closure open in both modes; the
//    seam.cadence_at_boundary value of SONG (main-01.mgl) is the same before and after building its audition, and every
//    HC/DC row of SONG is open, every PAC/IAC/PC row closed; a passage with a declared key change to G major before its
//    second phrase end gives that chord-map finding PAC with evidence key G major (NA-0922).
//  write-performed SONG OUT: compiles SONG (seed 20261203) and moves every pitched onset by the fixed pattern
//    +10, -15, +20 ticks (note k of each track takes entry k mod 3; never before tick 0), then writes SMF V3 to OUT.
//    Used by tests/r6/theory/cli/theory_mg2710_cli.cmake (ac01); no binary is committed.
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "cadence_support.h"
#include "midigenesis/analysis/seam_metrics.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/cadence_audition.h"

using namespace mg;
using namespace mg::theory;
using mg::cadtest::ChordIn;
using mg::cadtest::NoteIn;
using mg::cadtest::VoiceIn;

namespace {

int failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        ++failures;
    }
}

constexpr Tick kHalf = 960, kBar = 1920;

// One chord of a four-voice chorale: soprano, alto, tenor, bass pitches for [at, at + len).
struct Block {
    Tick at, len;
    int s, a, t, b;
};

std::vector<VoiceIn> voicesOf(const std::vector<Block>& blocks) {
    std::vector<VoiceIn> v = {{"Soprano", {}}, {"Alto", {}}, {"Tenor", {}}, {"Bass", {}}};
    for (const auto& k : blocks) {
        v[0].notes.push_back({k.at, k.len, k.s});
        v[1].notes.push_back({k.at, k.len, k.a});
        v[2].notes.push_back({k.at, k.len, k.t});
        v[3].notes.push_back({k.at, k.len, k.b});
    }
    return v;
}

CadenceOptions optionsFor(const std::vector<Tick>& ends) {
    CadenceOptions o;
    o.phraseEnds = ends;
    o.voiceOrder = std::vector<std::size_t>{0, 1, 2, 3};
    return o;
}

const CadenceAuditionRow* rowAt(const CadenceAudition& a, Tick t) {
    for (const auto& r : a.rows)
        if (r.tick == t) return &r;
    return nullptr;
}

// Three phrases in C major. (a) I V | I: PAC. (b) IV V | I with the final span an open fifth (C and G only) in the
// notes while the chord map says I. (c) is (a) and (b) again without a chord map.
Composition passageThree(bool withChords) {
    const std::vector<Block> blocks = {
        {0, kHalf, 76, 67, 60, 48},         {kHalf, kHalf, 74, 67, 59, 43},     {kBar, kBar, 72, 67, 64, 48},
        {2 * kBar, kHalf, 77, 72, 69, 53},  {2 * kBar + kHalf, kHalf, 74, 71, 67, 43},
        {3 * kBar, kBar, 72, 67, 60, 48},  // open fifth: C5 G4 C4 C3, no E
    };
    std::vector<ChordIn> chords;
    if (withChords)
        chords = {{0, kHalf, "I", 0, {0, 4, 7}},          {kHalf, kHalf, "V", 7, {7, 11, 2}},  {kBar, kBar, "I", 0, {0, 4, 7}},
                  {2 * kBar, kHalf, "IV", 5, {5, 9, 0}}, {2 * kBar + kHalf, kHalf, "V", 7, {7, 11, 2}}, {3 * kBar, kBar, "I", 0, {0, 4, 7}}};
    return mg::cadtest::buildComposition(voicesOf(blocks), chords, 0, false);
}

int ac02() {
    const std::vector<Tick> ends = {kBar, 3 * kBar};
    const Composition with = passageThree(true);
    auto r = checkCadences(with, optionsFor(ends));
    expect(r.ok(), "ac02: checkCadences on the planted passage");
    if (!r.ok()) return 1;
    const CadenceAudition a = auditionCadences(r.value(), with);
    expect(a.coverageFloor == r->realised.coverageFloor, "ac02: coverage_floor equals the realised report's");
    for (std::size_t i = 1; i < a.rows.size(); ++i) expect(a.rows[i - 1].tick < a.rows[i].tick, "ac02: rows sorted by tick");
    const auto* ra = rowAt(a, kBar);
    expect(ra && ra->realised && *ra->realised == "PAC" && ra->chordMap && *ra->chordMap == "PAC", "ac02 (a): both modes PAC");
    expect(ra && ra->agree && ra->ambiguitySource == "none", "ac02 (a): agree, ambiguity_source none");
    expect(ra && ra->coveragePenultimate && ra->coverageFinal, "ac02 (a): coverage of both realised spans present");
    const auto* rb = rowAt(a, 3 * kBar);
    expect(rb && !rb->realised && rb->chordMap && *rb->chordMap == "PAC", "ac02 (b): realised no finding, chord map PAC");
    expect(rb && !rb->agree && rb->ambiguitySource == "realised_unlabelled",
           "ac02 (b): realised_unlabelled (PF-3 swaps it for key_differs or not_applicable), got " + (rb ? rb->ambiguitySource : std::string("no row")));
    expect(rb && !rb->coveragePenultimate && !rb->coverageFinal, "ac02 (b): coverage null when the realised mode has no finding");
    expect(rb && rb->notApplicableReason && *rb->notApplicableReason == "unlabelled_span", "ac02 (b): the realised reason copied");

    const Composition without = passageThree(false);
    auto r2 = checkCadences(without, optionsFor(ends));
    expect(r2.ok(), "ac02 (c): checkCadences without a chord map");
    if (r2.ok()) {
        const CadenceAudition c = auditionCadences(r2.value(), without);
        const auto* rc = rowAt(c, kBar);
        expect(rc && rc->realised && *rc->realised == "PAC" && !rc->chordMap, "ac02 (c): realised PAC, chord map none");
        expect(rc && !rc->agree && rc->ambiguitySource == "no_chord_map", "ac02 (c): no_chord_map");
    }

    const Json j = toJson(a);
    expect(j["schema"].asString() == "mg.theory.cadence_audition/1", "ac02: schema");
    expect(j["rows"].isArray() && j["rows"].size() == a.rows.size(), "ac02: one JSON row per row");
    if (j["rows"].isArray() && !j["rows"].asArray().empty()) {
        const Json& row = j["rows"].asArray()[0];
        for (const char* k : {"tick", "bar", "beat", "realised", "chord_map", "agree", "ambiguity_source", "coverage", "closure",
                              "not_applicable_reason"})
            expect(row.contains(k), std::string("ac02: row field ") + k);
        expect(row["coverage"].contains("penultimate") && row["coverage"].contains("final"), "ac02: coverage fields");
        expect(row["closure"].contains("realised") && row["closure"].contains("chord_map"), "ac02: closure fields");
        expect(row["bar"].asInt() == 2 && row["beat"].asDouble() == 1.0, "ac02: row (a) at bar 2 beat 1");
    }
    std::printf("mg2710 ac02: rows=%zu floor=%.6f\n", a.rows.size(), a.coverageFloor);
    return 0;
}

int ac03(const std::string& songPath) {
    expect(cadenceClosure("PAC") == "closed" && cadenceClosure("IAC") == "closed" && cadenceClosure("PC") == "closed" &&
               cadenceClosure("HC") == "open" && cadenceClosure("DC") == "open" && cadenceClosure("none") == "none",
           "ac03: closure map (PF-4)");
    // HC: I IV | V in C major, the phrase end on V (the F chord keeps the notes-only key in C, not G).
    {
        const std::vector<Block> blocks = {{0, kHalf, 72, 67, 64, 48}, {kHalf, kHalf, 72, 69, 65, 53}, {kBar, kBar, 74, 71, 67, 43}};
        const std::vector<ChordIn> chords = {{0, kHalf, "I", 0, {0, 4, 7}}, {kHalf, kHalf, "IV", 5, {5, 9, 0}}, {kBar, kBar, "V", 7, {7, 11, 2}}};
        const Composition c = mg::cadtest::buildComposition(voicesOf(blocks), chords, 0, false);
        auto r = checkCadences(c, optionsFor({kBar}));
        expect(r.ok(), "ac03: checkCadences on the HC phrase");
        if (r.ok()) {
            const auto a = auditionCadences(r.value(), c);
            const auto* row = rowAt(a, kBar);
            expect(row && row->chordMap && *row->chordMap == "HC" && row->closureChordMap && *row->closureChordMap == "open",
                   "ac03: chord map HC, closure open");
            expect(row && row->realised && *row->realised == "HC" && row->closureRealised && *row->closureRealised == "open",
                   "ac03: realised HC, closure open");
        }
    }
    // The song: seam.cadence_at_boundary the same before and after its audition; closures follow the subtypes.
    {
        auto parsed = mgl::parseAny(mg::cadtest::readText(songPath));
        expect(parsed.ok(), "ac03: the song parses");
        if (parsed.ok()) {
            mgl::CompileOptions o;
            o.seed = mg::cadtest::kCompileSeed;
            auto compiled = mgl::compile(*parsed.document, o);
            expect(compiled.ok(), "ac03: the song compiles");
            if (compiled.ok()) {
                const Composition& song = *compiled.composition;
                const std::string before = analysis::seamReportToJson(analysis::seamReport(song)).dump();
                auto r = checkCadences(song);
                expect(r.ok(), "ac03: checkCadences on the song");
                if (r.ok()) {
                    const auto a = auditionCadences(r.value(), song);
                    for (const auto& row : a.rows) {
                        if (row.realised) expect(row.closureRealised && *row.closureRealised == cadenceClosure(*row.realised), "ac03: realised closure");
                        if (row.chordMap) expect(row.closureChordMap && *row.closureChordMap == cadenceClosure(*row.chordMap), "ac03: chord-map closure");
                        if (!row.realised) expect(!row.closureRealised, "ac03: realised closure null without a finding");
                        if (!row.chordMap) expect(!row.closureChordMap, "ac03: chord-map closure null without a finding");
                    }
                }
                const std::string after = analysis::seamReportToJson(analysis::seamReport(song)).dump();
                expect(before == after, "ac03: the seam report (seam.cadence_at_boundary) unchanged");
                const auto rep = analysis::seamReport(song);
                const auto it = rep.song.find("seam.cadence_at_boundary");
                std::printf("mg2710 ac03: seam.cadence_at_boundary=%s\n",
                            it == rep.song.end() ? "absent" : it->second.unknown ? "unknown" : std::to_string(it->second.value).c_str());
            }
        }
    }
    // Modulating: phrase 1 in C (I V | I), a declared key change to G major at bar 3, phrase 2 in G (I V | I).
    // The chord map has no stated romans, so each one is read in the key in effect at its phrase end.
    {
        const std::vector<Block> blocks = {
            {0, kHalf, 76, 67, 60, 48},         {kHalf, kHalf, 74, 67, 59, 43},           {kBar, kBar, 72, 67, 64, 48},
            {2 * kBar, kHalf, 71, 67, 62, 43},  {2 * kBar + kHalf, kHalf, 69, 66, 62, 50}, {3 * kBar, kBar, 67, 62, 59, 43},
        };
        const std::vector<ChordIn> chords = {{0, kHalf, "", 0, {0, 4, 7}},           {kHalf, kHalf, "", 7, {7, 11, 2}},
                                             {kBar, kBar, "", 0, {0, 4, 7}},          {2 * kBar, kHalf, "", 7, {7, 11, 2}},
                                             {2 * kBar + kHalf, kHalf, "", 2, {2, 6, 9}}, {3 * kBar, kBar, "", 7, {7, 11, 2}}};
        Composition c = mg::cadtest::buildComposition(voicesOf(blocks), chords, 0, false);
        c.keyChanges.push_back({2, KeySignature{7, "major"}});  // bar 3 (0-based 2), tick 3840
        auto r = checkCadences(c, optionsFor({kBar, 3 * kBar}));
        expect(r.ok(), "ac03: checkCadences on the modulating passage");
        if (r.ok()) {
            const CadenceFinding* f = nullptr;
            for (const auto& x : r->chordMap.findings)
                if (x.tick == 3 * kBar) f = &x;
            expect(f && f->subtype == "PAC", "ac03: the second phrase end is PAC in the chord map (PF-5 reads it in C)");
            expect(f && f->evidence["key"]["mode"].asString() == "major" && f->evidence["key"]["tonic_pc"].asInt() == 7,
                   "ac03: evidence key G major");
            const CadenceFinding* first = nullptr;
            for (const auto& x : r->chordMap.findings)
                if (x.tick == kBar) first = &x;
            expect(first && first->subtype == "PAC" && first->evidence["key"]["tonic_pc"].asInt() == 0, "ac03: the first phrase end PAC in C");
        }
    }
    return 0;
}

int writePerformed(const std::string& songPath, const std::string& out) {
    auto parsed = mgl::parseAny(mg::cadtest::readText(songPath));
    if (!parsed.ok()) return 3;
    mgl::CompileOptions o;
    o.seed = mg::cadtest::kCompileSeed;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return 3;
    Composition c = *compiled.composition;
    static const Tick pattern[3] = {10, -15, 20};
    for (auto& t : c.tracks) {
        if (t.channel == 9 || t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        std::size_t k = 0;
        for (auto& n : t.notes) {
            const Tick moved = n.start + pattern[k++ % 3];
            n.start = moved < 0 ? 0 : moved;
        }
    }
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    std::ofstream f(out, std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return f ? 0 : 3;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2710_audition_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "write-performed" && argc > 3) return writePerformed(argv[2], argv[3]);
    if (mode == "ac02") ac02();
    else if (mode == "ac03" && argc > 2) ac03(argv[2]);
    else {
        std::printf("usage: mg2710_audition_check ac02 | ac03 SONG | write-performed SONG OUT\n");
        return 2;
    }
    if (failures) {
        std::printf("mg2710_audition_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg2710_audition_check: OK\n");
    return 0;
}
