#pragma once
// MG-3833: what the directions of a plan really change (specs/3833-mg-3833-tension-cadence-realisation-part-2). A direction is a
// statement that is meant to shape the notes (ENERGY, TENSION, VOICING, CADENCE, PARAM, ...). Its effect is measured: the plan is
// compiled once as written and once without that one direction, with the same seed, and the notes and controllers are compared. The
// ends of energy ramps and the chords of cadences are read from the notes too. Report only: compiling never calls this.
// Part of mg_core: no Qt, no I/O, deterministic.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

struct NoteChanges {
    std::size_t notes = 0;  // notes added, removed or changed, and controller events
    bool starts = false, pitches = false, lengths = false, loudness = false, controllers = false;
    bool tempo = false;  // MG-2339: the tempo map differs (only a CUE changes it)
    bool any() const { return starts || pitches || lengths || loudness || controllers || tempo; }
    std::vector<std::string> names() const;  // "starts", "pitches", "lengths", "loudness", "controllers", "tempo"
};
NoteChanges compareNotes(const Composition& a, const Composition& b);

enum class EffectState { Acts, NoEffect, NotMeasured };
struct DirectionEffect {
    std::string path;  // place in the plan, e.g. "/sections/0/tension"
    std::string kind;  // "energy", "energy_to", "tension", "velocity", "velocity_to", "level", "ending", "voicing", "cadence",
                       // "development", "density", "variation", "param", "follow", "controller", "arrange_energy", "cue"
    std::string text;  // "section A: TENSION 0.9"
    EffectState state = EffectState::NoEffect;
    NoteChanges changes;
    bool asMeant = false;  // something changed that this kind is meant to change
    std::string reason;    // NoEffect: why, or "without it the notes are the same"; NotMeasured: the error
    SourceLocation loc;
};

// The energy that the loudness of the notes at one onset shows, beside the energy of the plan there. `measured` is empty when no note
// with the same start and pitch exists without the ENERGY, or when they are all at a limit of the velocity range.
struct RampPoint {
    Tick tick = 0;
    double planned = 0.0;
    std::optional<double> measured;
};
struct RampEnds {
    std::string section, path;
    RampPoint first, last;  // the first and the last onset of the section
};

struct HeardChord {
    std::string planned;               // the chord of the plan as spelled ("G7")
    std::optional<std::string> heard;  // the chord read from the notes; empty when none fits
    std::vector<std::string> notes;    // the pitch classes that sound, from C up
    bool same = false;                 // same root, and one of the two chords holds all notes of the other
};
struct HeardCadence {
    std::string type, harmony, section;
    int bar = 1;  // score bar of the arrival chord, from 1
    std::optional<HeardChord> approach;
    HeardChord arrival;
    bool realised = false;   // the arrival chord of the plan is heard
    bool confirmed = false;  // and the approach chord, when there is one, and the goal is met (MG-4137)
    // MG-4137: the goal compared with the planned chords, numerals or names read in the key in force.
    std::string goal = "not_checked";  // "met" | "missed" | "not_checked"
    std::string goalReason;            // why missed or not checked; empty when met
};
// Reads the chords of the cadence points from the notes of the song's pitched tracks.
std::vector<HeardCadence> hearCadences(const Composition& song, const std::vector<CadenceEvidence>& points);

struct DirectionReport {
    std::uint64_t seed = 1;
    bool ok = false;
    std::vector<DirectionEffect> directions;
    std::vector<RampEnds> ramps;
    std::vector<HeardCadence> cadences;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: of the plan as written
    std::vector<Diagnostic> diagnostics;  // ok: one warning kNoEffectCode for each direction without effect; else those of the compile
};
DirectionReport directionEffects(const Document& doc, const CompileOptions& options = {});
std::string directionText(const DirectionReport& r);
Json directionJson(const DirectionReport& r);

}  // namespace mg::mgl
