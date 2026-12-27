#pragma once
// Percussion specialist role (MG-209). Contract: specs/209-mg-209-percussion-specialist/contracts/percussion-api.md.
// Reviews drum and percussion tracks for playability: General MIDI channel 10, GM percussion keys 35..81, timing on
// the sixteenth or sixteenth-triplet grid within a small tolerance, double-struck keys, limb counts (two hands, two
// feet) and open/closed hi-hat conflicts, plus hits per bar and section-end fills, each linked to bar and track.
// Proposes genre-sensitive drum parts for a section (the genre profile's drum strategy first, then the catalog drum
// strategies), each dry-run on a private project copy and kept only when fully playable, inside a hits-per-bar range
// and with a requested fill. Offline and deterministic; an enabled provider may add a short commentary over the
// symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kPercussionSpecialistRole = "percussion_specialist";
inline constexpr std::size_t kMaxPercCandidates = 8;
inline constexpr double kMinPercDistance = 0.1;
inline constexpr double kFillFactor = 1.5;

bool isGmPercussionKey(int key);  // GM1 percussion keys 35..81

struct PercFinding {
    std::string code;  // perc.channel | perc.unmapped_key | perc.timing | perc.duplicate | perc.limbs | perc.hihat
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string track;
    std::vector<int> keys;
    Tick tick = 0;
    std::string explanation;
    bool inFill = false;  // MG-2373: set only when PercOptions::markFillIntents; the bar is a fill bar of the track
};

// MG-2373 (contract specs/2373-mg-2373-extends-mg-209-percussion-specialist/contracts/fill-intent.md): a section-end fill
// reported as intended, apart from the playability findings (never a finding, never changes `playable`).
struct PercFillIntent {
    std::string track;
    int bar = 1;               // 1-based last bar of the section
    std::string section;       // section label
    std::string reason;        // "toms" (a tom hit in the bar, checked first) or "density" (>= kFillFactor x the other bars)
    int hits = 0;              // hits in the bar
    double othersMean = 0;     // mean hits of the section's other bars, 2 decimals (0 for a one-bar section)
};

struct PercBar {
    std::string track;
    int bar = 1;
    int hits = 0;
    bool sectionEnd = false;
    bool fill = false;  // only for a section's last bar
};

struct PercOptions {
    std::string track;  // "" = every drum track
    std::size_t maxFindings = 500;
    // MG-2373: list fill intents and mark findings in fill bars; off = the MG-209 review and document, byte for byte.
    bool markFillIntents = false;
};

struct PercReview {
    std::vector<std::string> drumTracks;
    std::vector<PercBar> bars;
    std::vector<PercFinding> findings;  // ordered by bar, track, code
    bool playable = true;               // no findings
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.perc.no_drums
    bool truncated = false;
    std::vector<PercFillIntent> fillIntents;  // MG-2373: ordered by bar, then track; only when marked
    bool fillIntentsMarked = false;           // MG-2373: the document adds fill_intents and in_fill only when true
};

PercReview analysePercussion(const Snapshot& snapshot, const PercOptions& options = {}, const RoleContext& ctx = {});
Json percussionReviewToJson(const PercReview& review);

struct PercRequest {
    std::string track;    // "" = first drum track
    std::string section;  // plan section name
    std::string genre;    // genre profile id ("" = none)
    std::size_t candidates = 4;
    double minHitsPerBar = 0, maxHitsPerBar = 0;  // inclusive; 0 = unbounded
    bool fill = false;                            // require a fill in the section's last bar
    std::vector<std::string> strategies;          // optional explicit list (category drums)
};

struct PercCandidate {
    std::string id;
    std::string strategy;
    std::uint64_t seed = 0;
    bool genreMatch = false;
    std::vector<Note> hits;  // section notes of the dry run
    double meanHitsPerBar = 0;
    bool fill = false;
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
};

struct PercError {
    std::string code;  // orch.perc.*
    std::string message;
};

struct PercResult {
    std::vector<PercCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    std::string genreStrategy;              // the genre profile's drum strategy ("" when none)
    PercError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

PercResult proposeGrooves(const Snapshot& snapshot, const PercRequest& request, const RoleContext& ctx = {});
ChangeRequest percussionProposal(const Snapshot& snapshot, const PercCandidate& candidate);

}  // namespace mg::orch
