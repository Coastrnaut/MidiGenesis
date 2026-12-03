// Qt-free motif lane check (MG-440): links only mg_core and runs in every preset incl. core-only.
// Oracle = the MG-033 generator transform that produced each occurrence (placeMotif after transpose / invert /
// retrograde / augment / diminish / sequence). Every tagged note lands in exactly one occurrence, untagged notes in
// none; known relations equal the applied transform; altered, out-of-scale, simultaneous, rhythm-changed and unstored
// cases are labelled unknown with the right reason; the song is never changed and the lane is deterministic.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>

#include "midigenesis/arrange/motif_lane.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/generators.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick kBar = 1920;

gen::Motif baseMotif() {
    gen::Motif m;
    m.id = "m-test";
    m.degrees = {0, 2, 1, 4};
    m.durations = {480, 480, 240, 960};
    m.velocities = {90, 90, 90, 90};
    return m;
}

gen::Context ctxFor(int tonic, const char* scale = "major") {
    gen::Context c;
    c.key = KeySignature{tonic, scale};
    return c;
}

void place(Composition& c, std::size_t track, const gen::Motif& m, Tick start, int tonicPitch, const gen::Context& ctx) {
    for (Note n : gen::placeMotif(m, start, ctx, tonicPitch)) {
        n.id = c.allocateId();
        c.tracks[track].notes.push_back(n);
    }
    c.tracks[track].sortEvents();
}

Composition baseSong() {
    Composition c;
    c.key = {0, "major"};
    for (const char* name : {"lead", "bass"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        c.tracks.push_back(t);
    }
    c.motifs.push_back(gen::toMotifDef(baseMotif(), "song-engine theme seed=7"));
    return c;
}

const MotifEntry* entry(const MotifLane& l, const std::string& id) {
    for (const auto& e : l.motifs)
        if (e.id == id) return &e;
    return nullptr;
}

std::string dump(const Composition& c) { return toJson(c).dump(); }

// Relation of the single occurrence of a song holding one placement.
MotifRelation relationOf(const gen::Motif& placed) {
    Composition c = baseSong();
    place(c, 0, placed, 0, 60, ctxFor(0));
    const MotifLane l = buildMotifLane(c);
    return entry(l, "m-test")->occurrences.at(0).relation;
}

int checkOccurrences() {
    Composition c = baseSong();
    const gen::Motif m = baseMotif();
    place(c, 0, m, 0, 60, ctxFor(0));
    place(c, 0, gen::transpose(m, 2), 2 * kBar, 60, ctxFor(0));
    place(c, 1, gen::invert(m), kBar, 48, ctxFor(0));
    // Untagged notes around them.
    c.tracks[0].notes.push_back({c.allocateId(), 6 * kBar, 480, 64, 80});
    c.tracks[1].notes.push_back({c.allocateId(), 0, 480, 36, 80});
    c.tracks[0].sortEvents();
    c.tracks[1].sortEvents();

    const std::string before = dump(c);
    const MotifLane l = buildMotifLane(c);
    CHECK(dump(c) == before);
    CHECK(buildMotifLane(c).text() == l.text());  // deterministic
    CHECK(l.motifs.size() == 1 && l.occurrenceCount() == 3);
    const MotifEntry& e = l.motifs[0];
    CHECK(e.stored && e.length == 4 && e.totalDuration == 2160 && e.provenance == "song-engine theme seed=7");
    CHECK(e.occurrences[0].trackName == "lead" && e.occurrences[0].begin == 0 && e.occurrences[0].end == 2160);
    CHECK(e.occurrences[0].relation.known && e.occurrences[0].relation.pitch == PitchRelation::Original);
    CHECK(e.occurrences[1].trackName == "bass" && e.occurrences[1].begin == kBar && e.occurrences[1].beginPos.bar == 1);
    CHECK(e.occurrences[1].relation.pitch == PitchRelation::Inverted);
    CHECK(e.occurrences[2].begin == 2 * kBar && e.occurrences[2].relation.pitch == PitchRelation::Transposed && e.occurrences[2].relation.steps == 2);
    CHECK(e.occurrences[2].relation.label() == "transposed up 2 scale steps");
    CHECK(e.occurrences[2].description.find("track 'lead': bar 3 beat 1") == 0);

    // Coverage: every tagged note in exactly one occurrence; untagged notes in none.
    std::map<StableId, int> seen;
    for (const auto& occ : e.occurrences)
        for (StableId id : occ.notes) ++seen[id];
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) CHECK(seen[n.id] == (n.motifId.empty() ? 0 : 1));

    // A sequence (two contiguous repetitions one step apart) splits into two motif-length occurrences.
    Composition s = baseSong();
    place(s, 0, gen::sequence(m, 1, 2), 0, 60, ctxFor(0));
    const MotifLane sl = buildMotifLane(s);
    CHECK(sl.occurrenceCount() == 2);
    CHECK(sl.motifs[0].occurrences[0].relation.pitch == PitchRelation::Original);
    CHECK(sl.motifs[0].occurrences[1].relation.pitch == PitchRelation::Transposed && sl.motifs[0].occurrences[1].relation.steps == 1);

    // Key in force: the same motif placed in G major after a key change is "original" there.
    Composition k = baseSong();
    k.keyChanges.push_back({4, {7, "major"}});
    place(k, 0, m, 4 * kBar, 67, ctxFor(7));
    CHECK(buildMotifLane(k).motifs[0].occurrences[0].relation.pitch == PitchRelation::Original);

    // Empty song texts.
    CHECK(buildMotifLane(Composition{}).text().find("No stored motifs") != std::string::npos);
    CHECK(buildMotifLane(baseSong()).text().find("No motif occurrences") != std::string::npos);
    return 0;
}

int checkRelations() {
    const gen::Motif m = baseMotif();
    MotifRelation r = relationOf(m);
    CHECK(r.known && r.pitch == PitchRelation::Original && r.rhythm == RhythmRelation::Same && r.label() == "original");
    r = relationOf(gen::transpose(m, -3));
    CHECK(r.known && r.pitch == PitchRelation::Transposed && r.steps == -3 && r.label() == "transposed down 3 scale steps");
    r = relationOf(gen::invert(m));
    CHECK(r.known && r.pitch == PitchRelation::Inverted && r.label() == "inverted");
    r = relationOf(gen::retrograde(m));
    CHECK(r.known && r.pitch == PitchRelation::Retrograde && r.rhythm == RhythmRelation::Same);
    r = relationOf(gen::retrograde(gen::invert(m)));
    CHECK(r.known && r.pitch == PitchRelation::RetrogradeInversion);
    r = relationOf(gen::augment(m, 2));
    CHECK(r.known && r.pitch == PitchRelation::Original && r.rhythm == RhythmRelation::Augmented && r.factor == 2 && r.label() == "original, augmented x2");
    r = relationOf(gen::diminish(m, 2).value());
    CHECK(r.known && r.rhythm == RhythmRelation::Diminished && r.factor == 2);
    r = relationOf(gen::augment(gen::invert(m), 3));
    CHECK(r.known && r.pitch == PitchRelation::Inverted && r.rhythm == RhythmRelation::Augmented && r.factor == 3 && r.label() == "inverted, augmented x3");

    // Fragment: the first 3 notes (a gap follows).
    gen::Motif frag = m;
    frag.degrees.resize(3);
    frag.durations.resize(3);
    frag.velocities.resize(3);
    r = relationOf(frag);
    CHECK(r.known && r.fragment && r.fragmentNotes == 3 && r.motifNotes == 4 && r.label() == "fragment (first 3 of 4 notes), original");

    // Unknown: altered pitch (one scale step), changed rhythm, out of scale, simultaneous notes.
    gen::Motif altered = m;
    altered.degrees[2] = 3;
    r = relationOf(altered);
    CHECK(!r.known && r.reason == UnknownReason::PitchesDoNotMatch && r.label().rfind("unknown", 0) == 0);
    gen::Motif rhythm = m;
    rhythm.durations[2] = 480;
    r = relationOf(rhythm);
    CHECK(!r.known && r.reason == UnknownReason::RhythmDoesNotMatch);
    {
        Composition c = baseSong();
        place(c, 0, m, 0, 60, ctxFor(0));
        c.tracks[0].notes[1].pitch += 1;  // E -> F is in scale; use C# instead on note 0
        c.tracks[0].notes[0].pitch = 61;
        CHECK(buildMotifLane(c).motifs[0].occurrences[0].relation.reason == UnknownReason::OutsideScale);
    }
    {
        Composition c = baseSong();
        place(c, 0, m, 0, 60, ctxFor(0));
        Note chordNote = c.tracks[0].notes[0];
        chordNote.id = c.allocateId();
        chordNote.pitch = 64;
        c.tracks[0].notes.push_back(chordNote);
        c.tracks[0].sortEvents();
        const MotifLane l = buildMotifLane(c);
        CHECK(l.occurrenceCount() == 1 && l.motifs[0].occurrences[0].notes.size() == 5);
        CHECK(l.motifs[0].occurrences[0].relation.reason == UnknownReason::SimultaneousNotes);
    }
    // Unknown motif id: listed under the id, not stored, reason MotifNotStored.
    {
        Composition c = baseSong();
        gen::Motif ghost = m;
        ghost.id = "ghost";
        place(c, 1, ghost, 0, 48, ctxFor(0));
        const MotifLane l = buildMotifLane(c);
        const MotifEntry* g = entry(l, "ghost");
        CHECK(g && !g->stored && g->occurrences.size() == 1 && g->occurrences[0].relation.reason == UnknownReason::MotifNotStored);
        CHECK(l.text().find("Unknown motif 'ghost'") != std::string::npos);
        CHECK(l.motifs[0].id == "m-test" && l.motifs[0].occurrences.empty());
    }
    // Symmetric motif: several relations fit; the first in the fixed order is shown, the others are listed.
    {
        MotifDef sym{"sym", {0, 1, 0}, {480, 480, 480}, ""};
        const MotifRelation s = relateToMotif(sym, {35, 36, 35}, {480, 480, 480}, 7);
        CHECK(s.known && s.pitch == PitchRelation::Original && !s.alsoMatches.empty());
        CHECK(s.label().find("also matches") != std::string::npos);
    }
    // Empty provenance is labelled.
    {
        Composition c = baseSong();
        c.motifs[0].provenance.clear();
        CHECK(buildMotifLane(c).text().find("lineage not stored in the song") != std::string::npos);
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(motif_lane_check) {
    CHECK(checkOccurrences() == 0);
    CHECK(checkRelations() == 0);
    std::printf("motif_lane_check: OK\n");
    return 0;
}
