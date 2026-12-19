// MG-3547: every function that changes, plans or checks notes knows the low tuning of the song. Each case is also run on the same
// song without the tuning, where the usual range of the role counts. The song is made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/ai/ai.h"
#include "midigenesis/arrange/register_planner.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/theory/checkers.h"
#include "midigenesis/theory/low_tuning.h"

using namespace mg;

#define LT_CHECK(x) do { if (!(x)) { std::printf("low_tuning_everywhere_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr int kLowestC = 24, kUsualLowest = 28;  // C1 and E1

// Four bars in C minor; the bass plays C1 and G1 in turn, one note on each beat.
Composition lowSong(bool tuned) {
    Composition c;
    c.title = "Made up";
    c.key = {0, "natural_minor"};
    Section s;
    s.label = "A";
    s.type = "verse";
    s.bars = 4;
    c.sections.push_back(s);
    Track t;
    t.id = c.allocateId();
    t.name = "BASS";
    t.role = TrackRole::Bass;
    t.program = 33;  // MG-3712: a 4-string bass (E1); PROGRAM 34 is now a 5-string picked bass that reaches B0
    for (int beat = 0; beat < 16; ++beat) {
        Note n;
        n.id = c.allocateId();
        n.start = beat * 480;
        n.duration = 480;
        n.pitch = beat % 2 == 0 ? kLowestC : 31;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    if (tuned) c.metadata[theory::kLowTunedMetadata] = "drop_c";
    return c;
}

int lowest(const Composition& c) {
    int low = 127;
    for (const auto& n : c.tracks[0].notes) low = std::min(low, n.pitch);
    return low;
}

int changesKeepLowNotes() {
    // A phrase of the AI: the low note is taken, or refused as out of range.
    for (const bool tuned : {true, false}) {
        Composition c = lowSong(tuned);
        ai::MockProvider model({R"({"notes":[{"start":0,"duration":480,"pitch":24,"velocity":90},{"start":480,"duration":480,"pitch":40,"velocity":90}]})"});
        const ai::PhraseRequest request{0, 0, 0, 4, TrackRole::Bass, "bass riff"};
        const auto done = ai::generatePhraseWithModel(model, c, c.tracks[0].id, request, "bass_root_fifth", 1);
        LT_CHECK(done.ok() && done.value().usedModel);
        LT_CHECK(lowest(c) == (tuned ? kLowestC : 40));
    }
    // A pedal note goes below the riff only as far as the instrument reaches: from D1 and F1 down to C1, or up to the next C.
    for (const bool tuned : {true, false}) {
        Composition c = lowSong(tuned);
        for (auto& n : c.tracks[0].notes) n.pitch += 5;
        RandomStream rng(3);
        LT_CHECK(evo::applyMutation(c, "arrangement.pedal_tonic", {0, 0, 4}, rng).ok());
        LT_CHECK(lowest(c) == (tuned ? kLowestC : 29));
    }
    // A crossover folds borrowed notes into the range of the track that gets them.
    for (const bool tuned : {true, false}) {
        const Composition a = lowSong(tuned), b = lowSong(tuned);
        RandomStream rng(3);
        const auto child = evo::crossoverWithProvenance(a, "a", b, "b", evo::CrossoverKind::Section, rng);
        LT_CHECK(child.ok());
        bool lifted = false;
        for (const auto& origin : child.value().noteOrigins) lifted = lifted || (origin.parent == 'B' && origin.repaired);
        LT_CHECK(lifted == !tuned);
    }
    // A variation of the export may use the low strings, and never goes below them. The octave bass keeps its root an octave
    // under the top of the range, so the tuning shows (root and fifth start near the middle of the range: the same notes either way).
    for (const bool tuned : {true, false}) {
        const auto other = exporter::makeVariation(lowSong(tuned), {"bass", TrackRole::Bass, "bass_octave"}, 5);
        LT_CHECK(other.ok() && !other.value().tracks[0].notes.empty());
        LT_CHECK(tuned ? lowest(other.value()) >= kLowestC && lowest(other.value()) < kUsualLowest : lowest(other.value()) >= kUsualLowest);
    }
    return 0;
}

int checksKnowTheTuning() {
    for (const bool tuned : {true, false}) {
        const auto passage = theory::voicedPassageFromComposition(lowSong(tuned));
        LT_CHECK(passage.ok() && passage.value().voices.size() == 1);
        LT_CHECK(passage.value().voices[0].low == (tuned ? kLowestC : kUsualLowest));
    }
    // The plan's own tuning counts in the orchestration report, also for a second bass without INSTRUMENT.
    const std::string head = "MGL 1\nCOMPOSITION \"Made up\"\nKEY C_MINOR\nTEMPO 96\nMETER 4/4\nSECTION A 4 BARS { HARMONY main }\nHARMONY main { Cm | Cm | Cm | Cm }\n"
                             "TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER E1..D2 }\n";
    const std::string low = "TRACK LOW { ENGINE bass_root_fifth; ROLE BASS; REGISTER C1..D2; INSTRUMENT drop_c_bass }\n";
    for (const bool tuned : {true, false}) {
        const auto plan = mgl::checkPlan(tuned ? head + low : head);
        LT_CHECK(plan.document.has_value());
        const auto found = orch::resolveInstrument(*plan.document, lowSong(tuned).tracks[0]);
        LT_CHECK(found.low == (tuned ? kLowestC : kUsualLowest));
        LT_CHECK((found.source == "tuning") == tuned);
    }
    return 0;
}

// A pad that hides the low bass: the planner may move the bass down by an octave only when the tuning allows it.
int registerPlannerKnowsTheTuning() {
    for (const bool tuned : {true, false}) {
        Composition c = lowSong(tuned);
        for (auto& n : c.tracks[0].notes) n.pitch += 12;  // C2 and G2
        Track pad = c.tracks[0];
        pad.id = c.allocateId();
        pad.name = "PAD";
        pad.role = TrackRole::Pad;
        pad.program = 89;
        for (auto& n : pad.notes) n.id = c.allocateId();
        c.tracks.push_back(pad);
        for (const auto& t : arrange::planScoreRegisters(c).tracks) {
            if (t.track != 0) continue;
            LT_CHECK(t.shift == (tuned ? -12 : 0));  // an octave down is C1: below the usual range
            if (tuned) LT_CHECK(t.suggested.low == kLowestC);
        }
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(low_tuning_everywhere_check) {
    if (changesKeepLowNotes() != 0 || checksKnowTheTuning() != 0 || registerPlannerKnowsTheTuning() != 0) return 1;
    std::printf("low_tuning_everywhere_check: OK\n");
    return 0;
}
