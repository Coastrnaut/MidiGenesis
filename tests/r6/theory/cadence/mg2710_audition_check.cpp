// MG-2710 tests (written from spec.md, data-model.md and contracts/theory-check-cadence.md only).
//  ac02 (US2, PF-3, PF-6): a planted three-phrase passage: (a) both modes PAC -> agree, ambiguity_source none;
//    (b) the realised final span an open fifth while the chord map says I -> realised_unlabelled, coverage null (the
//    realised mode has no finding there, US2 scenario 3); (c) the same notes without a chord map -> no_chord_map;
//    rows sorted by tick; coverage_floor equals the realised report's; JSON schema and fields.
//  ac02_order: every ambiguity source and the order between them on reports written by hand; one mode without a finding gives
//    agree null, also when neither has one.
//  ac03 (US3, PF-4, PF-5): a phrase ending on V in C major gives HC with closure open in both modes; a passage with a declared
//    key change to G major before its second phrase end gives that chord-map finding PAC with evidence key G major (NA-0922).
//  ac01_starts (US1): off_grid_notes_after_pre1 counts note starts: an end off the grid counts nothing, a start 35 ticks after a
//    beat counts once per track and tick and keeps the reading diagnostic.
//  ac01_subtypes (US1): a chorale with a PAC and an HC, played off the grid, gives the same subtypes under version 2 with pre/1.
//  write-grid SONG OUT: compiles SONG (seed 20261203), puts the start and the end of every pitched note on the nearest grid point (a
//    sixteenth or a sextuplet) and writes a MIDI file: the quantised original.
//  write-performed SONG OUT: puts the starts on the grid, keeps the compiled lengths, then moves every pitched note by +10, -15, +15 ticks in turn (never before tick 0). At PPQ 480
//    the grid points are at least 40 ticks apart, so each stays nearest to its own.
//  write-late SONG OUT: the same, and the first pitched note that starts on a beat starts 35 ticks after it (no grid point within 30).
//    All three are used by tests/r6/theory/cli/theory_mg2710_cli.cmake (ac01); no binary is committed.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "cadence_support.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/cadence_audition.h"
#include "midigenesis/theory/checkers_cadence_v2.h"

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
constexpr Tick kShift[3] = {10, -15, 15};  // at PPQ 480 always nearer to the note's own grid point than to another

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
    expect(ra && ra->agree == true && ra->ambiguitySource == "none", "ac02 (a): agree, ambiguity_source none");
    expect(ra && ra->coveragePenultimate && ra->coverageFinal, "ac02 (a): coverage of both realised spans present");
    const auto* rb = rowAt(a, 3 * kBar);
    expect(rb && !rb->realised && rb->chordMap && *rb->chordMap == "PAC", "ac02 (b): realised no finding, chord map PAC");
    expect(rb && !rb->agree && rb->ambiguitySource == "realised_unlabelled",
           "ac02 (b): realised_unlabelled got " + (rb ? rb->ambiguitySource : std::string("no row")));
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
                              "closure_rule", "not_applicable_reason"})
            expect(row.contains(k), std::string("ac02: row field ") + k);
        expect(row["closure_rule"].asString() == "tonic/1", "ac02: closure_rule");
        const Json& last = j["rows"].asArray()[a.rows.size() - 1];
        expect(last["agree"].isNull() && last["realised"].isNull() && last["closure"]["realised"].isNull() && last["closure"]["chord_map"].asString() == "closed",
               "ac02 (b): agree, subtype and closure of the mode without a finding are null");
        expect(row["coverage"].contains("penultimate") && row["coverage"].contains("final"), "ac02: coverage fields");
        expect(row["closure"].contains("realised") && row["closure"].contains("chord_map"), "ac02: closure fields");
        expect(row["bar"].asInt() == 2 && row["beat"].asDouble() == 1.0, "ac02: row (a) at bar 2 beat 1");
    }
    std::printf("mg2710 ac02: rows=%zu floor=%.6f\n", a.rows.size(), a.coverageFloor);
    return 0;
}

// One phrase end at bar 2 of a song in C major with a chord map, in reports written by hand.
struct Case {
    const char* name;
    const char *realised, *realisedReason, *realisedDetail;  // subtype or "", else the reason
    int realisedKey;                                         // tonic; the song declares C (0)
    const char *chordMap, *chordMapReason;                   // "no_chord_map": the song has no chords
    const char *source, *reason;                             // expected
    int agree;                                               // 1, 0 or -1 for null
};

int ac02_order() {
    const Case cases[] = {
        // each of the first five also holds what comes later in the order
        {"unlabelled before key", "", "unlabelled_span", "no_template", 7, "PAC", "", "realised_unlabelled", "unlabelled_span", -1},
        {"low coverage before key", "", "unlabelled_span", "low_coverage", 7, "PAC", "", "realised_low_coverage", "unlabelled_span", -1},
        {"unknown before no chord map", "", "unknown_chord", "", 7, "", "no_chord_map", "realised_unknown", "unknown_chord", -1},
        {"key before not applicable", "PAC", "", "", 7, "", "unknown_chord", "key_differs", "unknown_chord", -1},
        {"key before classification", "HC", "", "", 7, "PAC", "", "key_differs", "", 0},
        {"no chord map before not applicable", "PAC", "", "", 0, "", "no_chord_map", "no_chord_map", "no_chord_map", -1},
        {"one mode only", "PAC", "", "", 0, "", "unknown_chord", "not_applicable", "unknown_chord", -1},
        {"neither mode", "", "unknown_phrase_end", "", 0, "", "unknown_chord", "not_applicable", "unknown_phrase_end", -1},
        {"another subtype", "IAC", "", "", 0, "PAC", "", "classification", "", 0},
        {"the same subtype in another key", "PAC", "", "", 7, "PAC", "", "none", "", 1},
    };
    for (const auto& k : cases) {
        Composition c;
        c.timeMap = TimeMap(480);
        c.key = KeySignature{0, "major"};
        c.keyDeclared = true;
        const bool chords = std::string(k.chordMapReason) != "no_chord_map";
        if (chords) c.chords.push_back(ChordEvent{});
        CadenceResult r;
        r.realised.key = KeySignature{k.realisedKey, "major"};
        const auto fill = [](CadenceModeReport& mode, const std::string& subtype, const std::string& reason, const std::string& detail, bool whole) {
            if (subtype.empty()) {
                mode.notApplicable.push_back({whole ? std::nullopt : std::optional<Tick>(kBar), reason, detail});
                return;
            }
            CadenceFinding f;
            f.subtype = subtype;
            f.tick = kBar;
            mode.findings.push_back(f);
        };
        fill(r.realised, k.realised, k.realisedReason, k.realisedDetail, false);
        fill(r.chordMap, k.chordMap, k.chordMapReason, "", !chords);
        const auto a = auditionCadences(r, c);
        const std::string where = std::string("ac02_order: ") + k.name;
        expect(a.rows.size() == 1, where + ": one row");
        if (a.rows.size() != 1) continue;
        const auto& row = a.rows[0];
        expect(row.ambiguitySource == k.source, where + ": source " + row.ambiguitySource);
        expect(row.agree ? int(*row.agree) == k.agree : k.agree == -1, where + ": agree");
        expect(row.notApplicableReason.value_or("") == k.reason, where + ": reason " + row.notApplicableReason.value_or("none"));
        expect(row.realised.has_value() == row.closureRealised.has_value() && row.chordMap.has_value() == row.closureChordMap.has_value(), where + ": closure");
        expect(row.bar == 2 && row.beat == 1.0, where + ": bar 2 beat 1");
        // The key in effect at the phrase end: after a change to G in bar 2 the realised key G is the same key.
        if (std::string(k.name) == "key before not applicable") {
            c.keyChanges.push_back({1, KeySignature{7, "major"}});
            expect(auditionCadences(r, c).rows[0].ambiguitySource == "not_applicable", where + ": the key in effect is G");
            c.keyChanges[0].bar = 2;
            expect(auditionCadences(r, c).rows[0].ambiguitySource == "key_differs", where + ": a later change does not count");
        }
    }
    return 0;
}

int ac01_starts() {
    const auto read = [](std::vector<NoteIn> top) {
        const Composition c = mg::cadtest::buildComposition({{"S", std::move(top)}, {"B", {{0, 960, 43}, {960, 960, 48}}}},
                                                            {{0, 960, "V", 7, {7, 11, 2}}, {960, 960, "I", 0, {0, 4, 7}}}, 0, false);
        CadenceV2Options o;
        o.input = CheckInput::Performed;
        o.preprocessing = "pre/1";
        o.base.phraseEnds = std::vector<Tick>{960};
        return checkCadencesDefinitionsV2(c, o);
    };
    // Ends at ticks 200 and 760: 40 ticks from every grid point, so they stay off it.
    auto r = read({{0, 200, 74}, {480, 280, 71}, {960, 960, 72}});
    expect(r.ok() && r->offGridNotes == 0 && r->result.realised.scope != "diagnostic_unquantised", "ac01_starts: ends off the grid count nothing");
    // Two notes of one track start 35 ticks after beat 2, one 35 ticks after beat 3: two different ticks.
    r = read({{0, 480, 74}, {515, 200, 71}, {515, 200, 67}, {995, 900, 72}});
    expect(r.ok() && r->offGridNotes == 2, "ac01_starts: different start ticks per track");
    expect(r.ok() && r->result.realised.scope == "diagnostic_unquantised", "ac01_starts: a start off the grid keeps the reading diagnostic");
    expect(r.ok() && toJson(r.value())["off_grid_notes_after_pre1"].asInt() == 2, "ac01_starts: the field");
    return 0;
}

// A chorale in C with a perfect cadence at bar 2 and a half cadence at bar 4, played by hand: every note moved by +10, -15 or
// +15 ticks, another one in each voice. Version 1 calls it diagnostic; version 2 with pre/1 reads what the written chorale gives.
int ac01_subtypes() {
    const std::vector<Block> blocks = {{0, kHalf, 76, 67, 60, 48},        {kHalf, kHalf, 74, 67, 59, 43},           {kBar, kBar, 72, 67, 64, 48},
                                       {2 * kBar, kHalf, 72, 67, 64, 48}, {2 * kBar + kHalf, kHalf, 72, 69, 65, 53}, {3 * kBar, kBar, 74, 71, 67, 43}};
    const CadenceOptions options = optionsFor({kBar, 3 * kBar});
    const auto subtypes = [](const CadenceModeReport& r) {
        std::string s;
        for (const auto& f : r.findings) s += f.subtype + "@" + std::to_string(f.tick) + " ";
        return s;
    };
    const Composition written = mg::cadtest::buildComposition(voicesOf(blocks), {}, 0, false);
    Composition played = written;
    for (std::size_t v = 0; v < played.tracks.size(); ++v)
        for (std::size_t k = 0; k < played.tracks[v].notes.size(); ++k) {
            Note& n = played.tracks[v].notes[k];
            n.start = std::max<Tick>(0, n.start + kShift[(k + v) % 3]);
        }
    const auto plain = checkCadences(written, options), v1 = checkCadences(played, options);
    CadenceV2Options o;
    o.base = options;
    o.input = CheckInput::Performed;
    o.preprocessing = "pre/1";
    const auto v2 = checkCadencesDefinitionsV2(played, o);
    expect(plain.ok() && v1.ok() && v2.ok(), "ac01_subtypes: the three readings");
    if (!plain.ok() || !v1.ok() || !v2.ok()) return 1;
    expect(subtypes(plain->realised) == "PAC@1920 HC@5760 ", "ac01_subtypes: the written chorale gives " + subtypes(plain->realised));
    expect(v1->realised.scope == "diagnostic_unquantised", "ac01_subtypes: version 1 scope " + v1->realised.scope);
    expect(v2->result.realised.scope != "diagnostic_unquantised" && v2->offGridNotes == 0, "ac01_subtypes: version 2 scope " + v2->result.realised.scope);
    expect(subtypes(v2->result.realised) == subtypes(plain->realised), "ac01_subtypes: the played chorale gives " + subtypes(v2->result.realised));
    return 0;
}

int ac03() {
    expect(cadenceClosure("PAC") == "closed" && cadenceClosure("IAC") == "closed" && cadenceClosure("PC") == "closed" &&
               cadenceClosure("HC") == "open" && cadenceClosure("DC") == "open" && cadenceClosure("none") == "none",
           "ac03: closure map (PF-4)");
    // HC: I V | I, then I IV | V in C major, the second phrase end on V. The first phrase keeps the notes-only key in C: the second one
    // alone, half of it a G chord, is read in G (seen in the first run).
    {
        const Tick second = 2 * kBar, end = 3 * kBar;
        const std::vector<Block> blocks = {{0, kHalf, 76, 67, 60, 48},      {kHalf, kHalf, 74, 67, 59, 43},          {kBar, kBar, 72, 67, 64, 48},
                                           {second, kHalf, 72, 67, 64, 48}, {second + kHalf, kHalf, 72, 69, 65, 53}, {end, kBar, 74, 71, 67, 43}};
        const std::vector<ChordIn> chords = {{0, kHalf, "I", 0, {0, 4, 7}},      {kHalf, kHalf, "V", 7, {7, 11, 2}},          {kBar, kBar, "I", 0, {0, 4, 7}},
                                             {second, kHalf, "I", 0, {0, 4, 7}}, {second + kHalf, kHalf, "IV", 5, {5, 9, 0}}, {end, kBar, "V", 7, {7, 11, 2}}};
        const Composition c = mg::cadtest::buildComposition(voicesOf(blocks), chords, 0, false);
        auto r = checkCadences(c, optionsFor({kBar, end}));
        expect(r.ok(), "ac03: checkCadences on the HC phrase");
        if (r.ok()) {
            const auto a = auditionCadences(r.value(), c);
            const auto* row = rowAt(a, end);
            expect(row && row->chordMap && *row->chordMap == "HC" && row->closureChordMap && *row->closureChordMap == "open",
                   "ac03: chord map HC, closure open");
            expect(row && row->realised && *row->realised == "HC" && row->closureRealised && *row->closureRealised == "open",
                   "ac03: realised HC, closure open, got " + (row && row->realised ? *row->realised : std::string("none")) + " " +
                       (row && row->notApplicableReason ? *row->notApplicableReason : std::string()) + " key " + toJson(r->realised)["key"].dump());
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

// The nearest sixteenth or sextuplet at PPQ 480: the compiler itself plays main-06 off the grid.
Tick nearestGrid(Tick t) {
    const auto to = [t](Tick step) { return (t + step / 2) / step * step; };
    return std::abs(to(120) - t) <= std::abs(to(80) - t) ? to(120) : to(80);
}

int writePerformed(const std::string& songPath, const std::string& out, const std::string& mode) {
    bool late = mode == "write-late";
    auto parsed = mgl::parseAny(mg::cadtest::readText(songPath));
    if (!parsed.ok()) return 3;
    mgl::CompileOptions o;
    o.seed = mg::cadtest::kCompileSeed;
    auto compiled = mgl::compile(*parsed.document, o);
    if (!compiled.ok()) return 3;
    Composition c = *compiled.composition;
    for (auto& t : c.tracks) {
        if (t.channel == 9 || t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        std::size_t k = 0;
        for (auto& n : t.notes) {
            const Tick end = nearestGrid(n.end());
            n.start = nearestGrid(n.start);
            if (mode == "write-grid") {
                n.duration = std::max<Tick>(80, end - n.start);
                continue;
            }
            const bool first = late && n.start % 480 == 0;
            if (first) late = false;
            n.start = std::max<Tick>(0, n.start + (first ? 35 : kShift[k % 3]));
            ++k;
        }
    }
    if (late) return 3;  // no note starts on a beat
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    std::ofstream f(out, std::ios::binary);
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return f ? 0 : 3;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2710_audition_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if ((mode == "write-performed" || mode == "write-late" || mode == "write-grid") && argc > 3) return writePerformed(argv[2], argv[3], mode);
    if (mode == "ac01_starts") ac01_starts();
    else if (mode == "ac01_subtypes") ac01_subtypes();
    else if (mode == "ac02") ac02();
    else if (mode == "ac02_order") ac02_order();
    else if (mode == "ac03") ac03();
    else {
        std::printf("usage: mg2710_audition_check ac01_starts | ac01_subtypes | ac02 | ac02_order | ac03 | write-performed SONG OUT | write-grid SONG OUT | write-late SONG OUT\n");
        return 2;
    }
    if (failures) {
        std::printf("mg2710_audition_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("mg2710_audition_check: OK %s\n", mode.c_str());
    return 0;
}
