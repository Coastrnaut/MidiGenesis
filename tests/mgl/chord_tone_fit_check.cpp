// MG-1960: mgl.chord_tone_fit_alarm. A GENRE plan whose compiled song has harmony.chord_tone_ratio strictly above the
// upper edge of the profile's calibrated band (pop 0.97) gets one advisory note mgl.compile.chord_tone_fit; nothing
// else changes. No alarm without GENRE, at or below the edge, or for a band edge of 1.00. Planted faults: a rule that
// alarms at the edge (>=) and a rule that never alarms both disagree with the real rule.
// Spec: specs/1960-mg-1960-mgl-plan-and-diagnostics-system-create-part-1-of-part-3. Qt-free, offline.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;

std::string plan(const std::string& genre, const std::string& motif) {
    return "MGL 1\n" + (genre.empty() ? std::string() : "GENRE " + genre + "\n") +
           "KEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | C | C | C }\nTHEME M { MOTIF " + motif +
           " }\nTRACK L { ROLE LEAD; PROGRAM 0; THEME M }\n";
}

mgl::CompileResult compileText(const std::string& text) {
    auto parsed = mgl::parseAny(text);
    check(parsed.ok(), "parses: " + text);
    if (!parsed.ok()) return {};
    return mgl::compile(*parsed.document);
}

std::vector<const mgl::Diagnostic*> alarms(const mgl::CompileResult& r) {
    std::vector<const mgl::Diagnostic*> out;
    for (const auto& d : r.diagnostics)
        if (d.code == mgl::kChordToneFitCode) out.push_back(&d);
    return out;
}

double ratio(const mgl::CompileResult& r) {
    for (const auto& m : analysis::computeMetrics(*r.composition))
        if (m.id == "harmony.chord_tone_ratio") return m.unknown ? -1.0 : m.value;
    return -1.0;
}

bool sameNotes(const Composition& a, const Composition& b) {
    if (a.tracks.size() != b.tracks.size()) return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i].notes == b.tracks[i].notes)) return false;
    return true;
}

bool has(const std::string& t, const char* w) { return t.find(w) != std::string::npos; }

// The acceptance rule and two planted wrong rules (edge 0.97 for pop).
bool realRule(double v) { return mgl::chordToneFitAlarm("pop", v).has_value(); }
bool plantedAtEdge(double v) { return v >= 0.97; }
bool plantedNever(double) { return false; }
}  // namespace

MG_TEST_MAIN(chord_tone_fit_check) {
    // US1: every on-beat note is a chord tone (ratio 1.0 > 0.97): one advisory note, compile ok, notes unchanged.
    const std::string tones = "C5 E5 G5 C6";
    const auto pop = compileText(plan("pop", tones));
    check(pop.ok(), "pop plan compiles");
    if (pop.ok()) {
        check(ratio(pop) > 0.97, "fixture ratio above the pop edge");
        const auto a = alarms(pop);
        check(a.size() == 1, "exactly one alarm");
        if (a.size() == 1) {
            const auto& d = *a[0];
            check(d.severity == mgl::Severity::Note && d.path == "/genre", "note at /genre");
            check(d.message == "harmony.chord_tone_ratio 1.000 is above the upper edge 0.970 of the GENRE pop band (advisory only: the band "
                               "is engine-calibrated, not a quality target)",
                  "message: " + d.message);
            check(has(d.message, "advisory") && has(d.message, "engine-calibrated, not a quality target"), "required words");
            check(!has(d.message, "phrase"), "no phrase-end marking (MG-1966)");
        }
        const auto plain = compileText(plan("", tones));
        check(plain.ok() && alarms(plain).empty(), "no GENRE: no alarm");
        if (plain.ok()) check(sameNotes(*pop.composition, *plain.composition), "the alarm changes no note");
    }

    // US2: below the edge, a band edge of 1.00, and the helper at the edge.
    const auto below = compileText(plan("pop", "C5 D5 E5 F5"));
    check(below.ok() && ratio(below) <= 0.97 && alarms(below).empty(), "below the edge: no alarm");
    const auto lofi = compileText(plan("lofi_hiphop", tones));
    check(lofi.ok() && alarms(lofi).empty(), "band edge 1.00: no alarm");
    check(!mgl::chordToneFitAlarm("pop", 0.97), "exactly at the edge: no alarm");
    check(!mgl::chordToneFitAlarm("pop", 0.90), "below: no alarm");
    check(mgl::chordToneFitAlarm("pop", 0.9705).has_value(), "unrounded 0.9705 is above 0.97");
    check(!mgl::chordToneFitAlarm("lofi_hiphop", 1.0), "edge 1.00 never alarms");
    check(!mgl::chordToneFitAlarm("no_such_genre", 1.0), "unknown genre: no alarm");

    // SC-002: a song without a pitched note has no such ratio, and a plan that doesn't compile has no song: no alarm.
    const std::string drums = "MGL 1\nGENRE pop\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nTRACK DRUMS { ROLE drums; ENGINE drums_four_on_floor }\n";
    const auto unknown = compileText(drums);
    check(unknown.ok() && ratio(unknown) == -1.0, "drums only: the ratio is unknown");
    check(alarms(unknown).empty(), "unknown metric: no alarm");
    const auto failed = compileText(drums + "TRACK X { ROLE lead; ENGINE no_such_engine }\n");
    check(!failed.ok() && alarms(failed).empty(), "failed compile: no alarm");

    // Planted faults: each wrong rule disagrees with the real rule on the case it gets wrong.
    check(plantedAtEdge(0.97) != realRule(0.97), "planted fault caught: alarm at the edge");
    check(plantedNever(1.0) != realRule(1.0), "planted fault caught: no alarm above the edge");

    if (failures) {
        std::printf("chord_tone_fit_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("chord_tone_fit_check: OK\n");
    return 0;
}
