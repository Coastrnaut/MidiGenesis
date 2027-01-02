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
#include "midigenesis/analysis/smf_view.h"
#include "midigenesis/generators/song.h"

namespace mg::analysis {

struct SectionRequest {
    std::string label;                   // reported (soft item when different), never used to re-match
    std::optional<int> bars;             // hard, >= 1
    std::optional<double> energy;        // soft, relative energy 0..1
    std::vector<TrackRole> requiredRoles;  // hard: the role has a note starting in the section
    std::vector<TrackRole> excludedRoles;  // hard: no note of the role starts in the section
    std::optional<std::string> motifReturn;  // soft: a note tagged with this motif id starts in the section
    std::optional<std::string> themeReturn;  // MG-2376 soft: an earlier section's theme returns here, on any instrument
    std::optional<KeySignature> key;     // declared key hard, estimated key soft
    bool silent = false;                 // MG-1054 brief field: the section may hold no note (findings only)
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
    bool judged = true;  // MG-4920: false = section.key_estimate of a mode the estimate can't name; it counts nowhere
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

// MG-920 (Round 7 G4): notes-only form segmentation and the brief-level form score of E02, ported exactly from
// scripts/experiments/e02/analysis.py (bar_vectors, segment, canon, form_score; the entry names the earlier path
// scripts/r6/e02/segment_notes.py). Parameters fixed before the run on the genre fixtures (research R1): half kernel
// 2 bars, threshold mean + 0 sd, minimum 2 bars per segment, same label at cosine >= 0.95. Float sums follow CPython
// 3.12 sum() (py_sum.h) so values are bit-identical to the script on the same input. The plan's SECTION statements and
// tags are never read: only the realised notes of the SMF.
inline constexpr int kFormHalfKernel = 2;
inline constexpr double kFormThresholdSd = 0.0;
inline constexpr int kFormMinBars = 2;
inline constexpr double kFormSameLabel = 0.95;

struct FormSegmentation {
    int bars = 0;                 // number of bar vectors
    std::vector<int> starts;      // segment start bars (0 first); empty when the song has no bar
    std::vector<int> labels;      // recurrence label per segment (0, 1, ... in order of first use)
};

struct FormScore {
    bool countOk = false;         // segment count equals the target length
    bool orderOk = false;         // canonical label order equals the canonical target order
    double score = 0.0;           // (countOk + orderOk) / 2
};

// One vector per bar: per-channel (16) onset counts, log1p, L2-normalised (a zero row stays zero). Empty when the
// view has no note or a bar length <= 0.
std::vector<std::vector<double>> formBarVectors(const smfview::SmfView& song);
// Checkerboard novelty peaks with the minimum spacing, then recurrence labels by cosine of segment means.
FormSegmentation formSegment(const std::vector<std::vector<double>>& barVectors);
// First-occurrence canonical order of a token sequence (["verse", "chorus", "verse"] -> [0, 1, 0]).
std::vector<int> formCanon(const std::vector<std::string>& tokens);
std::vector<int> formCanon(const std::vector<int>& tokens);
// count and order checks of `labels` against a canonical target order.
FormScore formScore(const std::vector<int>& labels, const std::vector<int>& canonTarget);

}  // namespace mg::analysis
