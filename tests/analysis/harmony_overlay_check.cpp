// MG-1472: harmony overlay view model, and the carried MG-1470 AC-1 passage states. Parts (argument):
//   overlay     backlog.cap_0149.ac01_show_analysis_harmony_overlay_apart_
//   provenance  backlog.cap_0149.ac04_mark_authored_inferred_harmony_annot
//   spelling    backlog.cap_0149.ac03_explain_enharmonic_spelling_choice
//   tooltip     backlog.cap_0149.ac05_metric_card_tooltip_verbatim
//   passages    backlog.cap_0147.ac01_separate_no_chord_data_unanalysed_pa
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/harmony_overlay.h"
#include "midigenesis/analysis/metric_registry.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

ChordEvent cMajor(const Composition& c, int bar) {
    ChordEvent e;
    e.start = c.timeMap.barToTick(bar);
    e.duration = c.timeMap.ticksPerBar(bar);
    e.symbol = "C";
    e.roman = "I";
    e.root = 0;
    e.pitchClasses = {0, 4, 7};
    return e;
}

void triad(Track& t, const Composition& c, int bar, int a, int b, int d) {
    for (int p : {a, b, d}) t.notes.push_back({0, c.timeMap.barToTick(bar), c.timeMap.ticksPerBar(bar), p, 90});
}

// `bars` bars of authored C; the piano plays C major except bar 2 (A minor); `silent` bars (0-based) have no notes.
Composition planted(int bars, int silent) {
    Composition c;
    c.key = {0, "major"};
    c.sections = {{"a", "verse", 0, bars}};
    Track piano;
    piano.name = "Piano";
    piano.role = TrackRole::Piano;
    Track kit;
    kit.name = "Kit";
    kit.role = TrackRole::Drums;
    kit.channel = kPercussionChannel;
    for (int b = 0; b < bars; ++b) {
        c.chords.push_back(cMajor(c, b));
        kit.notes.push_back({0, c.timeMap.barToTick(b), 120, 37, 100});  // drums sound everywhere, never analysed
        if (b == silent) continue;
        if (b == 1) triad(piano, c, b, 57, 60, 64);
        else triad(piano, c, b, 60, 64, 67);
    }
    c.tracks = {piano, kit};
    return c;
}

// The song's chords and notes are unchanged (Composition has no equality operator).
bool same(const Composition& a, const Composition& b) {
    if (a.chords != b.chords || a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (a.tracks[i].notes != b.tracks[i].notes) return false;
    return true;
}

int partOverlay() {
    Composition song = planted(4, -1);
    const Composition before = song;
    const HarmonyOverlay o = harmonyOverlay(song);
    CHECK(same(song, before));  // making the overlay changes nothing
    CHECK(o.bars.size() == 4);
    CHECK(o.bars[1].authored.size() == 1 && o.bars[1].authored[0].symbol == "C");
    CHECK(o.bars[1].analysed && o.bars[1].analysed->root == 9 && o.bars[1].analysed->symbol.rfind("A", 0) == 0);
    CHECK(o.bars[0].analysed && o.bars[0].analysed->root == 0);
    // refusals change nothing
    CHECK(!chooseAnalysedChord(song, o, 0).ok() && chooseAnalysedChord(song, o, 0).error().code == "harmony.bad_bar");
    CHECK(!chooseAnalysedChord(song, o, 5).ok() && same(song, before));
    // the musician chooses bar 2: only bar 2 changes
    CHECK(chooseAnalysedChord(song, o, 2).ok());
    CHECK(song.chords.size() == 4 && song.chords[1].root == 9 && song.chords[1].start == song.timeMap.barToTick(1));
    CHECK(song.chords[0] == before.chords[0] && song.chords[2] == before.chords[2] && song.chords[3] == before.chords[3]);
    // a bar without an analysed chord is refused
    Composition gap = planted(4, 2);
    const HarmonyOverlay og = harmonyOverlay(gap);
    const auto r = chooseAnalysedChord(gap, og, 3);
    CHECK(!r.ok() && r.error().code == "harmony.no_analysis" && gap.chords == planted(4, 2).chords);
    return 0;
}

int partProvenance() {
    Composition song = planted(4, -1);
    const HarmonyOverlay o = harmonyOverlay(song);
    CHECK(labelMarkName(labelMark(o.bars[0].authored[0])) == "authored");
    CHECK(labelMarkName(labelMark(*o.bars[0].analysed)) == "inferred");
    ChordEvent guessed = song.chords[3];
    guessed.estimated = true;  // guessed from an imported file
    CHECK(labelMark(guessed) == LabelMark::Inferred);
    CHECK(chooseAnalysedChord(song, o, 2).ok());
    CHECK(labelMark(song.chords[1]) == LabelMark::Inferred && labelMark(song.chords[0]) == LabelMark::Authored);
    for (const auto& row : o.bars) {
        for (const auto& c : row.authored) CHECK(labelMark(c) == LabelMark::Authored);
        if (row.analysed) CHECK(labelMark(*row.analysed) == LabelMark::Inferred);
    }
    return 0;
}

int partSpelling() {
    const KeySignature cMaj{0, "major"};
    ChordEvent flat6;
    flat6.roman = "bVI";
    flat6.root = 8;
    const SpellingExplanation x = explainSpelling(flat6, cMaj);
    CHECK(x.conflict && x.keySignature == "G#" && x.scaleDegree == "Ab" && x.chosen == "Ab" && x.rule == "scale degree");
    CHECK(x.text == "key signature: G#; scale degree: Ab; chosen Ab (scale degree)");
    ChordEvent four;
    four.roman = "IV";
    four.root = 5;
    const SpellingExplanation y = explainSpelling(four, cMaj);
    CHECK(!y.conflict && y.chosen == "F" && y.text == "rules agree: F");
    ChordEvent bare;
    bare.root = 3;
    const SpellingExplanation z = explainSpelling(bare, {2, "major"});  // D major prefers sharps: D#; no roman numeral
    CHECK(!z.conflict && z.scaleDegree == "none" && z.chosen == "D#" && z.rule == "key signature");
    // a degree that would need a double accidental: the key-signature spelling is chosen and both are named
    ChordEvent odd;
    odd.roman = "II";
    odd.root = 4;  // E as "II" in C would be D##
    const SpellingExplanation w = explainSpelling(odd, cMaj);
    CHECK(w.conflict && w.scaleDegree == "D##" && w.chosen == "E" && w.rule == "key signature");
    return 0;
}

int partTooltip() {
    const MetricSpec* spec = findMetricSpec("harmony.chord_tone_ratio");
    CHECK(spec != nullptr);
    const std::string tip = harmonyTooltip();
    CHECK(!tip.empty() && tip == metricCardText(spec->card));
    if (spec->card.status == EvidenceStatus::Checked)
        CHECK(tip.find("construct check only: 24 prose-arm pieces at seed 1, 19 of them progressive_trance") != std::string::npos);
    return 0;
}

int partPassages() {
    const Composition song = planted(8, 2);
    const auto p = harmonyPassages(harmonyOverlay(song, 0, 4));
    CHECK(p.size() == 4);
    CHECK(p[0] == (HarmonyPassage{BarHarmonyState::Analysed, 1, 2}));
    CHECK(p[1] == (HarmonyPassage{BarHarmonyState::NoChordData, 3, 1}));
    CHECK(p[2] == (HarmonyPassage{BarHarmonyState::Analysed, 4, 1}));
    CHECK(p[3] == (HarmonyPassage{BarHarmonyState::Unanalysed, 5, 4}));
    CHECK(harmonyPassageText(p) == "analysed: bar 1 (2 bars)\nno chord data: bar 3 (1 bar)\nanalysed: bar 4 (1 bar)\nunanalysed: bar 5 (4 bars)\n");
    // the silent bar offers no chord (not a repeat of the previous one)
    CHECK(!harmonyOverlay(song, 0, 4).bars[2].analysed);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(harmony_overlay_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if ((which.empty() || which == "overlay") && partOverlay() != 0) return 1;
    if ((which.empty() || which == "provenance") && partProvenance() != 0) return 1;
    if ((which.empty() || which == "spelling") && partSpelling() != 0) return 1;
    if ((which.empty() || which == "tooltip") && partTooltip() != 0) return 1;
    if ((which.empty() || which == "passages") && partPassages() != 0) return 1;
    std::printf("harmony_overlay_check: OK\n");
    return 0;
}
