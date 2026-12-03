#pragma once
// MG-271 structure adherence: typed evaluation of a structured request (sections with length, relative energy,
// required/excluded roles, motif return and key; song duration, roles and excluded pitch classes) against a
// composition. Every item carries a hard/soft category and an exact region (section, bars, ticks, track, note
// ids). Extends, and does not change, the MG-084 `promptAdherence`. Requests are structured data (song plan,
// compose request or hand-built); no prompt text is parsed. Read-only, deterministic, Qt-free.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/song.h"

namespace mg::analysis {

struct SectionRequest {
    std::string label;                   // reported (soft item when different), never used to re-match
    std::optional<int> bars;             // hard, >= 1
    std::optional<double> energy;        // soft, relative energy 0..1
    std::vector<TrackRole> requiredRoles;  // hard: the role has a note starting in the section
    std::vector<TrackRole> excludedRoles;  // hard: no note of the role starts in the section
    std::optional<std::string> motifReturn;  // soft: a note tagged with this motif id starts in the section
    std::optional<KeySignature> key;     // declared key hard, estimated key soft
};

struct StructureRequest {
    std::vector<SectionRequest> sections;  // matched to the composition's sections by order (sorted by start bar)
    std::optional<double> durationSeconds;  // hard, MG-084 rule (within one bar)
    std::vector<TrackRole> requiredRoles;  // hard, anywhere in the song
    std::vector<TrackRole> excludedRoles;  // hard, anywhere in the song
    std::vector<int> excludedPitchClasses;  // hard, pitched tracks only, 0..11
    double energyTolerance = 0.25;
};

struct AdherenceRegion {
    int sectionIndex = -1;      // -1: whole song
    std::string section;        // label of the matched composition section (or the requested label if missing)
    int startBar = 0;
    int endBar = 0;             // exclusive
    Tick startTick = 0;
    Tick endTick = 0;
    int track = -1;             // index into Composition::tracks, -1 when not track specific
    std::vector<StableId> noteIds;
};

struct StructureAdherenceItem {
    std::string constraint;     // section.exists, section.label, section.bars, section.energy, section.required_role, section.excluded_role,
                                // section.motif_return, section.key, section.key_estimate, song.duration, song.required_role,
                                // song.excluded_role, song.excluded_pitch_class. section.key_estimate is estimated from the
                                // section's own notes only (KeyEvidence::NotesOnly), never from the chord map.
    bool hard = true;
    bool satisfied = false;
    std::string requested;
    std::string actual;
    AdherenceRegion region;
};

struct StructureAdherenceReport {
    std::vector<StructureAdherenceItem> items;
    int hardViolations = 0;
    int softViolations = 0;
    double score = 1.0;         // satisfied weight / total weight, hard 2, soft 1
};

// Error: adherence.bad_request (energy outside 0..1, bars < 1, pitch class outside 0..11, tolerance < 0, duration <= 0).
Result<StructureAdherenceReport> evaluateStructureAdherence(const StructureRequest& request, const Composition& c);
StructureRequest structureRequestFromPlan(const ai::SongPlan& plan);
StructureRequest structureRequestFromCompose(const gen::ComposeRequest& request);

}  // namespace mg::analysis
