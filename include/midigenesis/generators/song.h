#pragma once
// Song engine and genre presets (MG-060): prompt-free deterministic arrangement of a complete multitrack song.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/engine_limits.h"
#include "midigenesis/generators/math.h"

namespace mg::gen {

struct RoleSpec {
    TrackRole role;
    std::string strategy;     // catalog strategy id
    std::string instrument;   // theory::instruments() name; empty = role default
    double minEnergy = 0.0;   // section energy below which the role rests
    std::string name;         // optional track name
};

struct GenrePreset {
    std::string id;
    std::string name;
    std::string description;   // style targets in genre terms only (no artists, no songs)
    double tempoMin, tempoMax, tempoDefault;
    KeySignature defaultKey;
    std::string form;          // form template id
    std::string grammar;       // harmonic grammar genre
    int barsPerChord = 2;
    std::vector<RoleSpec> roles;
    std::string groove = "straight";
    double grooveAmount = 0.0;
    HumanizeOptions humanize;
    std::vector<std::string> styleTargets;  // human-readable documented targets
};
const std::vector<GenrePreset>& genrePresets();
Result<GenrePreset> findPreset(const std::string& id);

struct ComposeRequest {
    std::string title = "Untitled";
    std::string preset = "progressive_trance";
    std::optional<double> tempo;
    std::optional<KeySignature> key;
    int meterNumerator = 4, meterDenominator = 4;
    std::string form;                        // template id or "label:bars,..."; empty = preset form
    std::vector<FormSection> sections;       // explicit sections (override form) e.g. from an AI plan
    std::vector<TrackRole> roles;            // empty = all preset roles; roles outside the preset need a strategyOverride
    std::map<TrackRole, std::string> strategyOverride;
    // MG-621 amendment 2026-12-03 (second): engine parameter values per role, set by AI-authored requests (the one-step
    // plan sets chord_snap = 1 on the lead). A value is passed only when the role's engine declares that parameter.
    std::map<TrackRole, std::map<std::string, double>> roleParams;
    std::uint64_t seed = 1;
    bool humanize = true;
};

struct ComposeReport {
    std::vector<std::string> notes;          // human-readable decisions
    std::map<std::string, std::string> engines;  // track name -> strategy id (the requested engine)
    // MG-636: sections written by a fallback engine (or left silent) because the requested engine failed there.
    struct Fallback { std::string track, section; EngineFallback detail; };
    std::vector<Fallback> fallbacks;
};

Result<Composition> composeSong(const ComposeRequest& req, ComposeReport* report = nullptr);
// Notes per bar for a track inside a section (used by tests and analysis).
double sectionDensity(const Composition& c, const Track& t, const Section& s);

}  // namespace mg::gen
