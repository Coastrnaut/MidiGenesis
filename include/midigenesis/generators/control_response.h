#pragma once
// MG-1545 engine control-response report (contract:
// specs/1545-mg-1545-generation-engines-musician-present-cap-0183/contracts/control-response.md). Measures what an
// engine control and a change of harmony really do to the notes. Reads engine output only; no engine is changed.
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/math.h"

namespace mg::gen {

struct ControlSettingResult {
    double value = 0.0;
    bool ok = false;
    std::string error;              // code: message, when the engine refused this setting
    int notes = 0;
    bool sameGridAsDefault = false;  // AC-1: same sixteenth-rounded starts and ends (pitch ignored)
    std::vector<int> silentBars;     // AC-2: 1-based bars of the run with no note start
    std::vector<int> restartBars;    // AC-2: 1-based later bars whose notes equal the first bar's
    std::vector<int> changedBars;    // AC-6: 1-based bars whose notes differ from the default's
};

struct ControlResponseReport {
    std::string engine, param;
    double defaultValue = 0.0;
    std::vector<ControlSettingResult> settings;  // in the probed order; the default first
    std::set<std::string> measuredEffects;       // AC-3: of pitch, onset, duration, velocity, count
    std::set<std::string> undeclaredEffects;     // measured but not declared
};

// Runs `id` on `input` at the parameter's default and at each value (empty: min, default, max), same seed, other
// parameters at their defaults. `declared` lists the dimensions the control states it changes (empty: invariant).
// Errors: control.unknown_engine, control.default_failed, and the shared op-parameter refusals of checkStrategyParam
// (params.unknown, params.range, params.integer) for the control name and every requested value.
Result<ControlResponseReport> controlResponse(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input,
                                              const std::string& param, std::vector<double> values = {},
                                              const std::set<std::string>& declared = {}, std::uint64_t seed = 1);
// One display line per setting, then one for the effects.
std::vector<std::string> controlResponseLines(const ControlResponseReport& r);
// MG-1545 wiring: the report as JSON (engine, param, default, settings[], measured_effects[], undeclared_effects[]).
Json controlResponseJson(const ControlResponseReport& r);
// The dimension names a control can declare (pitch, onset, duration, velocity, count).
const std::vector<std::string>& controlEffectNames();

// AC-5: the same input and seed over the input's chords (A) and the same chords moved by `shift` semitones (B).
struct ChordResponsivenessReport {
    double shareA = 0.0;       // run A's notes that are tones of harmony A
    double shareB = 0.0;       // run B's notes that are tones of harmony B
    double shareAUnderB = 0.0; // run A's notes that are tones of harmony B (what an unresponsive engine would give)
    bool pitchesChanged = false;
    int notesA = 0, notesB = 0;
};
Result<ChordResponsivenessReport> chordResponsiveness(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& input,
                                                      int shift = 2, std::uint64_t seed = 1);
Json chordResponsivenessJson(const ChordResponsivenessReport& r, int shift);

}  // namespace mg::gen
