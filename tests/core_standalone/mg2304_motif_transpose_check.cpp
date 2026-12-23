// MG-2304 backlog.r8_031.ac02 (US2, FR-002): a fixed 2-bar Lead motif that follows its progression with FOLLOW HARMONY
// main TRANSPOSE keeps melody.motif_recurrence when the whole song moves up a fourth (KEY, chords and the written motif):
// the Lead notes differ by exactly +5 semitones note for note, then the value on a copy holding only the Lead track is
// equal to 6 decimals. The SNAP version and the literal reading (key and motif kept in C, only the chords up a fourth)
// are printed, not asserted: the shipped TRANSPOSE moves by scale steps from the key tonic to each chord root, so that
// reading is not a uniform +5 (a lead decision, reported to research; no metric change).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;

namespace {
int g_failures = 0;
void check(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}

std::string plan(const char* key, const char* chords, const char* motif, const char* mode) {
    return std::string("MGL 1\nCOMPOSITION \"MG-2304 motif\"\nPPQ 96\nTEMPO 100\nKEY ") + key +
           "\nMETER 4/4\nSECTION A 4 BARS\nHARMONY main { " + chords + " }\n" +
           "THEME M { MOTIF " + motif + "; RHYTHM 1/4 1/8 1/8 1/4 1/4 1/4 1/4 1/2 }\n" +
           "TRACK Lead { ROLE LEAD; THEME M; FOLLOW HARMONY main " + mode + " }\n";
}

std::optional<Composition> leadOnly(const std::string& text) {
    auto p = mgl::parseText(text);
    if (!p.ok()) return std::nullopt;
    auto r = mgl::compile(*p.document, mgl::CompileOptions{});
    if (!r.ok()) {
        for (const auto& d : r.diagnostics) std::fprintf(stderr, "%s\n", mgl::formatDiagnostic(d).c_str());
        return std::nullopt;
    }
    Composition c = *r.composition;
    std::erase_if(c.tracks, [](const Track& t) { return t.name != "Lead"; });
    return c;
}

std::optional<double> recurrence(const Composition& c) {
    for (const auto& v : analysis::computeSymbolicMetrics(c))
        if (v.id == "melody.motif_recurrence") return v.unknown ? std::nullopt : std::optional<double>(v.value);
    return std::nullopt;
}
}  // namespace

MG_TEST_MAIN(mg2304_motif_transpose_check) {
    // Diatonic motif (C major; written +5 it is diatonic in F major), two bars, played twice.
    const char* inC = "C4 E4 D4 G4 A4 G4 E4 D4";
    const char* inF = "F4 A4 G4 C5 D5 C5 A4 G4";
    const auto a = leadOnly(plan("C_MAJOR", "C | F | G | C", inC, "TRANSPOSE"));
    const auto b = leadOnly(plan("F_MAJOR", "F | Bb | C | F", inF, "TRANSPOSE"));
    check(a && b, "both plans compile");
    if (!a || !b) return 1;
    const auto& na = a->tracks.at(0).notes;
    const auto& nb = b->tracks.at(0).notes;
    bool shifted = !na.empty() && na.size() == nb.size();
    for (std::size_t i = 0; shifted && i < na.size(); ++i)
        shifted = nb[i].pitch == na[i].pitch + 5 && nb[i].start == na[i].start && nb[i].duration == na[i].duration;
    check(shifted, "the Lead notes differ by exactly +5 semitones note for note");
    const auto ra = recurrence(*a), rb = recurrence(*b);
    check(ra && rb, "melody.motif_recurrence is known on both");
    if (ra && rb) {
        std::printf("melody.motif_recurrence: C %.6f, F %.6f\n", *ra, *rb);
        check(std::round(*ra * 1e6) == std::round(*rb * 1e6), "melody.motif_recurrence is equal to 6 decimals");
    }
    // Recorded, not asserted.
    if (const auto s = leadOnly(plan("F_MAJOR", "F | Bb | C | F", inF, "SNAP")); s)
        if (const auto rs = recurrence(*s)) std::printf("SNAP (F): melody.motif_recurrence %.6f\n", *rs);
    if (const auto l = leadOnly(plan("C_MAJOR", "F | Bb | C | F", inC, "TRANSPOSE")); l)
        if (const auto rl = recurrence(*l)) std::printf("literal (C key, chords up a fourth): melody.motif_recurrence %.6f\n", *rl);
    if (g_failures) {
        std::fprintf(stderr, "mg2304_motif_transpose_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2304_motif_transpose_check: OK\n");
    return 0;
}
