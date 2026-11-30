#pragma once
// Counterpoint specialist role (MG-210). Contract: specs/210-mg-210-counterpoint-specialist/contracts/counterpoint-api.md.
// Reviews voice pairs (two single-line tracks, or a two-voice track split into an upper and a lower voice by pitch
// continuity) for crossings, parallel perfect intervals, strong- and weak-beat dissonance treatment, dissonance share,
// spacing and similar-motion runs under a named, overridable style ("species" or "free"), each finding linked to bar
// and tracks. Composes two-voice candidates for a track and section with the registered counterpoint and canon
// strategies, each dry-run on a private project copy and kept only with zero style violations (so no crossing the
// style does not allow). Offline and deterministic; an enabled provider may add a short commentary over the symbolic
// findings only. Part of mg_core (ADR 0003).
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

inline constexpr const char* kCounterpointSpecialistRole = "counterpoint_specialist";
inline constexpr std::size_t kMaxCpCandidates = 8;
inline constexpr double kMinCpDistance = 0.1;
inline constexpr int kMinCpSimultaneities = 4;

enum class StrongDissonance { None, Prepared, Free };
std::string strongDissonanceName(StrongDissonance s);  // none | prepared | free

struct CpStyle {
    std::string name = "species";
    bool allowCrossings = false;
    bool forbidParallelPerfects = true;
    StrongDissonance strongDissonance = StrongDissonance::Prepared;
    bool weakStepwise = true;
    double maxDissonance = 0.35;  // share of dissonant simultaneities, 0..1
    int maxSpacing = 19;          // semitones, 1..48
    int maxSimilarRun = 3;        // consecutive similar-motion transitions, 1..64
};

// "species" | "free"; nullopt for any other name.
std::optional<CpStyle> counterpointStyle(const std::string& name);
// "" when every field is in range, else the reason.
std::string validateStyle(const CpStyle& s);
// Interval class (|semitones| mod 12) in {1, 2, 5, 6, 10, 11}.
bool isCpDissonant(int semitones);

struct CpFinding {
    // cp.crossing | cp.parallel_perfect | cp.strong_dissonance | cp.weak_dissonance | cp.dissonance_share |
    // cp.spacing | cp.similar_run | cp.texture
    std::string code;
    FindingSeverity severity = FindingSeverity::Warning;
    bool allowed = false;  // a crossing the style allows (Info)
    int bar = 1;
    std::string pair;      // pair id
    std::string upper, lower;  // track names
    Tick tick = 0;
    std::vector<int> pitches;  // {upper, lower} where meaningful
    std::string explanation;
};

struct CpMeasures {
    int simultaneities = 0;
    int crossings = 0;
    int parallels = 0;
    int dissonances = 0;
    double dissonanceShare = 0;
    double contraryShare = 0;          // contrary transitions / transitions where both voices move
    double rhythmicIndependence = 0;   // onsets of one voice only / all distinct onsets
    int violations = 0;                // warnings under the style (allowed crossings excluded)
};

struct CpPair {
    std::string id;            // "LEAD/BASS" or "STRINGS:upper/STRINGS:lower"
    std::string upper, lower;  // track names
    bool split = false;        // a two-voice track
    CpMeasures measures;
};

struct CpOptions {
    std::vector<std::string> tracks;  // empty = every eligible track
    CpStyle style;
    std::size_t maxFindings = 500;
};

struct CpReview {
    CpStyle style;
    std::vector<CpPair> pairs;
    std::vector<CpFinding> findings;  // ordered by bar, pair, code
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.cp.no_voices | orch.cp.bad_request
    bool truncated = false;
};

CpReview analyseCounterpoint(const Snapshot& snapshot, const CpOptions& options = {}, const RoleContext& ctx = {});
Json counterpointReviewToJson(const CpReview& review);

struct CpRequest {
    std::string track;    // a track whose role a counterpoint or canon strategy supports
    std::string section;  // plan section name
    CpStyle style;
    std::size_t candidates = 4;
    std::vector<std::string> strategies;  // optional explicit list (category counterpoint or canon)
};

struct CpCandidate {
    std::string id;
    std::string strategy;
    std::uint64_t seed = 0;
    std::vector<Note> notes;  // section notes of the dry run
    CpMeasures measures;
    std::map<std::string, double> metrics;  // registry metric id -> normalized value (whole dry-run score)
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct CpError {
    std::string code;  // orch.cp.*
    std::string message;
};

struct CpResult {
    std::vector<CpCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    CpError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

CpResult proposeCounterpoint(const Snapshot& snapshot, const CpRequest& request, const RoleContext& ctx = {});
ChangeRequest counterpointProposal(const Snapshot& snapshot, const CpCandidate& candidate);

}  // namespace mg::orch
