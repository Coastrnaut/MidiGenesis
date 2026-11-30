#pragma once
// Rhythm specialist role (MG-207). Contract: specs/207-mg-207-rhythm-specialist/contracts/rhythm-api.md.
// Builds a meter-aware sixteenth grid with metrical weights for every bar's own meter, profiles every track bar by
// bar (onsets, density, syncopation, accent alignment, off-grid onsets), measures how often tracks strike together,
// reports findings linked to bar, track and section, and proposes distinct candidate rhythms for one track in one
// section made by catalog rhythm/groove strategies, each evaluated by a dry run on a private project copy. A chosen
// candidate becomes an MG-202 transaction proposal. Offline and deterministic; an enabled provider may add a short
// commentary over the symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kRhythmSpecialistRole = "rhythm_specialist";
inline constexpr std::size_t kMaxRhythmCandidates = 8;
inline constexpr double kMinRhythmDistance = 0.2;

struct MetricGrid {
    int numerator = 4, denominator = 4;
    Tick unit = 0;              // ticks of a sixteenth (PPQ / 4)
    int positions = 0;          // sixteenths per bar
    std::vector<int> groups;    // beat-group sizes in denominator pulses
    std::vector<int> weights;   // per position: 4 downbeat, 3 middle group, 2 group start, 1 pulse/half-group, 0 other
};
// Weights per spec Clarifications; numerator 1..32, denominator 2, 4, 8 or 16 (others: empty grid).
MetricGrid metricGrid(int numerator, int denominator, int ppq);

using Onset = std::pair<int, int>;  // (1-based bar, grid position)
// Jaccard distance between onset sets (0 identical, 1 disjoint; two empty sets: 0).
double onsetDistance(const std::vector<Onset>& a, const std::vector<Onset>& b);

struct BarProfile {
    std::string track;
    int bar = 1;                // 1-based score bar
    std::string meter;          // "N/D"
    int onsets = 0;
    std::vector<int> positions; // snapped grid positions (ascending, distinct)
    double density = 0;         // onsets per denominator beat
    double syncopation = 0;
    double accentAlignment = 0; // mean velocity strong (w >= 2) minus weak (w <= 1); 0 when either is empty
    int offGrid = 0;
};

struct TrackPair {
    std::string a, b;
    double coincidence = 0;     // Jaccard similarity of (bar, position) onsets
};

struct RhythmFinding {
    std::string code;  // rhythm.*
    FindingSeverity severity = FindingSeverity::Info;
    int bar = 1;
    std::string track, section, explanation;
};

struct RhythmReviewOptions {
    double accentMargin = 10;   // weak minus strong mean velocity above this -> rhythm.accent_against_meter
    double densityFactor = 2;   // neighbouring bars differing by more -> rhythm.density_jump
    std::size_t maxFindings = 500;
};

struct RhythmReview {
    std::vector<BarProfile> profiles;  // by track order, then bar
    std::vector<TrackPair> pairs;
    std::vector<RhythmFinding> findings;  // ordered by bar, track, code
    std::string summary;
    std::string commentary;
    Provenance provenance;
    bool truncated = false;
};

RhythmReview reviewRhythm(const Snapshot& snapshot, const RhythmReviewOptions& options = {}, const RoleContext& ctx = {});
Json rhythmReviewToJson(const RhythmReview& review);

struct RhythmRequest {
    std::string track;
    std::string section;                 // plan section name
    std::size_t candidates = 4;          // 1..8
    std::vector<std::string> strategies; // optional explicit list (each must be compatible)
    std::string partner;                 // optional track to interlock with
};

struct RhythmCandidate {
    std::string id;
    std::string strategy;
    std::uint64_t seed = 0;
    std::vector<Onset> onsets;  // snapped, distinct, ascending
    double onGridShare = 1;
    double density = 0;         // mean over the section's bars
    double syncopation = 0;     // mean over bars with onsets
    double accentAlignment = 0; // mean over bars
    double distanceToCurrent = 1;
    double partnerCoincidence = -1;  // -1 without partner
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct RhythmError {
    std::string code;  // orch.rhythm.*
    std::string message;
};

struct RhythmResult {
    std::vector<RhythmCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    RhythmError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

RhythmResult proposeRhythms(const Snapshot& snapshot, const RhythmRequest& request, const RoleContext& ctx = {});
ChangeRequest rhythmProposal(const Snapshot& snapshot, const RhythmCandidate& candidate);

}  // namespace mg::orch
