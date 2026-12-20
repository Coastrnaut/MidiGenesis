#pragma once
// MG-1967: the section-activity guard (specs/1967-mg-1967-mgl-plan-and-diagnostics-system-guard-part-2-of-2). For each
// TRACK and SECTION position of a plan it gives the planned activity (silent because of IN s { MUTE }, a SECTIONS list
// that leaves the section out, or ARRANGE ENERGY below the track's entry; otherwise playing with its DENSITY) next to the
// realised notes of the compiled song, and names every cell where they disagree. Report only: no compile output changes.
// Part of mg_core: no Qt, no I/O, deterministic.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr const char* kSectionActivitySchema = "mg.mgl.section_activity/1";
inline constexpr const char* kActivityPlaying = "playing";
inline constexpr const char* kActivitySilent = "silent";
inline constexpr const char* kActivityMuted = "muted";
inline constexpr const char* kActivityNotInSections = "not_in_sections";
inline constexpr const char* kActivityBelowEnergyEntry = "below_energy_entry";
inline constexpr const char* kActivitySilentSounds = "silent_cell_sounds";
inline constexpr const char* kActivityDensityZeroSounds = "density_zero_sounds";
inline constexpr const char* kActivityDensityNotThinned = "density_not_thinned";

struct ActivityCell {
    std::string track, section;
    std::size_t sectionIndex = 0;
    std::string planned = kActivityPlaying;  // playing | silent
    std::string reason;                      // "" | muted | not_in_sections | below_energy_entry
    double density = 1.0;                    // the cell's planned DENSITY (1 when none)
    bool engine = false;                     // an ENGINE cell (density applies only there)
    std::size_t notes = 0, onsets = 0;       // notes starting in the section, distinct starts
    std::size_t carried = 0;                 // notes starting earlier and still sounding at the section start
    std::optional<std::size_t> unthinnedNotes;  // same plan without any DENSITY (only for engine cells below 1)
    std::string violation;                   // "" | silent_cell_sounds | density_zero_sounds | density_not_thinned
};

struct ActivityReport {
    std::uint64_t seed = 1;
    std::vector<ActivityCell> cells;  // track-major, sections in order
    std::vector<Diagnostic> diagnostics;
    bool ok = false;
    std::size_t violations() const;
};

ActivityReport sectionActivity(const Document& doc, std::uint64_t seed = 1);
// The violation rules (FR-004) on the cells' counts: sets each cell's violation. sectionActivity applies it already;
// exposed so a report can be checked again after its counts are changed.
void checkSectionActivity(ActivityReport& r);
std::string sectionActivityText(const ActivityReport& r);
Json sectionActivityJson(const ActivityReport& r);

}  // namespace mg::mgl
