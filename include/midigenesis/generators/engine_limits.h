#pragma once
// MG-636 engine robustness per section (research EP-15): measured engine limits (minimum section bars and minimum
// register span, probed on the catalogue fixture) and a per-section fallback for the whole-song writers (MGL compile
// and the song engine). Qt-free and network-free.

#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/math.h"

namespace mg::gen {

inline constexpr int kLimitProbeMaxBars = 8;  // the catalogue fixture length

// Limits of one engine, measured on catalogFixtureInput (D minor, 128 BPM, 4/4, i-VI-III-VII, seed 2026, default
// parameters, first role). Not a guarantee for other contexts: harmony-dependent search engines may still fail above
// them, which the fallback covers.
struct EngineLimits {
    std::string id;
    TrackRole role = TrackRole::Lead;
    // Smallest section length n in 1..8 such that every length n..8 succeeds (start bar 0); 0 = none.
    int minBars = 0;
    // Smallest register span s in 1..fixtureSpan (register centred on the fixture register's midpoint, 8 bars) such that
    // every span s..fixtureSpan succeeds; at least 1 (the registry requires low < high); -1 = none.
    int minSpan = -1;
    int fixtureSpan = 0;     // fixture register span for the role
    std::string barsReason;  // error code at minBars-1 (empty when minBars <= 1)
    std::string spanReason;  // error code at minSpan-1 (empty when minSpan <= 1)
};

EngineLimits measureEngineLimits(const GeneratorRegistry& reg, const StrategyInfo& s);

// MG-3789: the same measurement in two situations. Catalogue = catalogFixtureInput (the engine alone, from bar 1), the one
// that measureEngineLimits(reg, s), the replacement hint and the planner prompt use. Song = a section inside a song: C major,
// 100 BPM, 4/4, I-V-vi-IV, starting at bar 9 of 16, with the register, role and seed of the catalogue fixture.
enum class LimitSituation { Catalogue, Song };
const char* limitSituationName(LimitSituation situation);  // catalogue | song
StrategyInput limitProbeInput(const StrategyInfo& s, LimitSituation situation);
EngineLimits measureEngineLimits(const GeneratorRegistry& reg, const StrategyInfo& s, LimitSituation situation);
// Where a measurement comes from, read from the input that is used: "D minor, 128 BPM, 4/4, chords i VI III VII, from bar 1,
// role lead, register 60..91, seed 2026, engine version 1".
std::string limitProvenance(const StrategyInfo& s, LimitSituation situation);
std::vector<EngineLimits> measureCatalogLimits(const GeneratorRegistry& reg);  // reg.list(true) order

// Ordered fallback engines per role (documented on tests/resources/generated/reference/catalog/engine-limits.md). Each is measured at 1 bar.
const std::vector<std::string>& fallbackChain(TrackRole role);

// MG-2605: where a refusal came from. "validation" for the registry's input checks before the engine ran (codes
// beginning "registry.": unknown, disabled, unknown parameter, parameter out of range, bad input), "engine" for any
// other code (the engine's own precondition), an empty code included.
std::string refusalStage(const std::string& code);

struct EngineFallback {
    std::string requested;              // engine named by the plan or preset
    std::string used;                   // engine that wrote the section; empty = the section is left silent
    std::string code, message;          // the requested engine's error
    std::vector<std::string> attempts;  // "engine: [code] message" for each fallback that also failed
    std::string stage;                  // MG-2605: refusalStage(code); kept with code and message when a fallback succeeds
};

struct SectionRun {
    std::vector<Note> notes;
    std::optional<EngineFallback> fallback;  // unset when the requested engine succeeded
};

// Runs `engine` exactly as reg.run(engine, in, stream). Only when it fails, tries fallbackChain(in.role) in order
// (skipping the requested engine and unregistered or disabled ids) with the same input, passing only the parameters
// each fallback declares. Never fails; deterministic for a given input, stream and registry.
SectionRun runWithFallback(const GeneratorRegistry& reg, const std::string& engine, const StrategyInput& in, const RandomStream& stream);

// "engine E failed for track T in section S ([code] message); section written by fallback engine F" or
// "...; no fallback engine could write the section (attempts), so it is left silent".
std::string describeFallback(const EngineFallback& f, const std::string& track, const std::string& section);

// Fix hint for an announced fallback: the requested engine's measured limits next to the section's bars and register span.
std::string fallbackHint(const GeneratorRegistry& reg, const std::string& engine, int sectionBars, int registerSpan);

// MG-897 (E44 engine-family factor; contract docs/lab/engineering/rounds/round6/contracts/engine-families.md): the
// four engine families an MGL song can be realised with. Declared keeps the plan's engines (the default; output
// byte-identical to the build before MG-897). Primary and Alternate use fallbackChain(role)[0] and [1]. Contrast uses
// the first enabled engine, in ascending id order, whose registered roles include the role and that is neither chain
// engine nor the declared one. Registry facts only: no metric, output feature or listening target is consulted.
enum class EngineFamily { Declared, Primary, Alternate, Contrast };
std::string engineFamilyName(EngineFamily f);                                // declared | primary | alternate | contrast
std::optional<EngineFamily> engineFamilyFromName(const std::string& name);  // nullopt for any other value
inline constexpr const char* kEngineFamilyValues = "declared|primary|alternate|contrast";

// The engine a cell of a track with `role` and declared engine `declared` is realised with under `family`; nullopt when
// the cell stays declared (family Declared, the pick equals the declared engine, the chain is too short, the pick is
// not an enabled registered engine, or no contrast candidate exists).
std::optional<std::string> familyEngine(const GeneratorRegistry& reg, EngineFamily family, TrackRole role, const std::string& declared);

}  // namespace mg::gen
