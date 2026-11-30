#pragma once
// Transition specialist role (MG-213). Contract: specs/213-mg-213-transition-specialist/contracts/transition-api.md.
// Analyses every boundary between consecutive sections: energy change, pickups, drum fills, general pauses, the
// harmonic connection (dominant, common tone, none) and notes held across it; reports abrupt changes, harmonic gaps,
// hanging notes and out-of-range events by boundary bar and track. Bridges a boundary with the catalog transition
// strategies (pickup, fill, pivot bridge, dropout, thinning, register sweep, energy ramp) by regenerating only the
// transition window (the last bar before the boundary) with the planned engine restored in the same transaction;
// every candidate is dry-run on a private copy and kept only with zero out-of-range events, no change outside the
// window and the requested device confirmed. Offline and deterministic; an enabled provider may add a short
// commentary over the symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kTransitionSpecialistRole = "transition_specialist";
inline constexpr std::size_t kMaxTrCandidates = 8;
inline constexpr double kMinTrDistance = 0.1;
inline constexpr double kAbruptEnergy = 0.3;
inline constexpr double kTrFillFactor = 1.5;

enum class TrDevice { Pickup, Fill, Harmonic, Silence, Thinning, Sweep, Ramp };
std::string trDeviceName(TrDevice d);  // pickup | fill | harmonic | silence | thinning | sweep | ramp
std::optional<TrDevice> trDeviceFromName(const std::string& name);
std::string trDeviceStrategy(TrDevice d);  // tr_motif_pickup | tr_drum_fill | tr_pivot_bridge | tr_dropout | ...
std::optional<TrDevice> trDeviceOfStrategy(const std::string& strategy);

struct TrBoundary {
    std::string from, to;  // section labels
    int bar = 1;           // first bar of `to` (1-based)
    Tick tick = 0;
    double energyChange = 0;  // energy(to) - energy(from)
    std::vector<std::string> pickupTracks, fillTracks;
    bool silence = false;            // general pause of at least one beat in the last bar
    std::string connection = "unknown";  // dominant | common_tone | none | unknown
    std::string chordBefore, chordAfter;
    int crossing = 0;                // notes sounding across the boundary
};

struct TrFinding {
    std::string code;  // tr.abrupt | tr.harmonic_gap | tr.hanging_note | tr.out_of_range
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string boundary;  // "from->to" ("" for the score end)
    std::vector<std::string> tracks;
    Tick tick = 0;
    int pitch = -1;
    std::string explanation;
};

struct TrOptions {
    std::size_t maxFindings = 500;
};

struct TrReview {
    std::vector<TrBoundary> boundaries;
    std::vector<TrFinding> findings;  // ordered by bar, code, tracks
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.tr.no_boundaries
    bool truncated = false;
};

TrReview analyseTransitions(const Snapshot& snapshot, const TrOptions& options = {}, const RoleContext& ctx = {});
Json transitionReviewToJson(const TrReview& review);

struct TrRequest {
    std::string into;    // the section after the boundary
    std::string track;
    std::string device;  // "" = every transition strategy for the track role
    std::size_t candidates = 4;
    std::vector<std::string> strategies;  // optional explicit list (category transition)
};

struct TrCandidate {
    std::string id;
    std::string strategy;
    std::string device;
    std::uint64_t seed = 0;
    Tick windowStart = 0, windowEnd = 0;  // [windowStart, windowEnd) = last bar before the boundary
    std::vector<Note> notes;              // window notes of the track after the dry run
    int outOfRange = 0;                   // always 0 for a returned candidate
    bool confirmed = false;               // the device's detector holds (false when it has none)
    std::map<std::string, double> metrics;
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct TrError {
    std::string code;  // orch.tr.*
    std::string message;
};

struct TrResult {
    std::vector<TrCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    TrError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

TrResult proposeTransitions(const Snapshot& snapshot, const TrRequest& request, const RoleContext& ctx = {});
ChangeRequest transitionProposal(const Snapshot& snapshot, const TrCandidate& candidate);

}  // namespace mg::orch
