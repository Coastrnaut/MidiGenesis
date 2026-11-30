#pragma once
// Harmony specialist role (MG-206). Contract: specs/206-mg-206-harmony-specialist/contracts/harmony-api.md.
// Reviews the harmony of an MG-202 snapshot (chords linked to bars and sections, per-section harmonic rhythm, key
// changes, and a voicing check of every harmony-role track at every chord), plans progression candidates from the
// catalog's harmonic-progression strategies (one or two chords per bar) that keep every locked bar exactly, evaluates
// each candidate by a dry run on a private project copy (chord revisions plus harmony-track regeneration, lock
// invariant, voicing checks) and turns a chosen candidate into an MG-202 transaction proposal. Modulations (with an
// optional voicing style) become MG-202 plan revisions. Offline and deterministic; an enabled provider may add a short
// commentary over the symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kHarmonySpecialistRole = "harmony_specialist";
inline constexpr std::size_t kMaxHarmonyCandidates = 8;

// FR-002 voicing rule. Empty when valid, otherwise "<rule>: <detail>" with rule one of too_few_notes,
// non_chord_tone, missing_root, spacing, register. `pitches` ascending MIDI; `pcs` chord pitch classes; `root` pc.
std::string voicingProblem(const std::vector<int>& pitches, int root, const std::vector<int>& pcs, int low = 0, int high = 127);

// Harmony-role tracks: pad, piano, chords, strings.
bool isHarmonyRole(TrackRole r);

struct HarmonyChord {
    std::size_t index = 0;
    int bar = 1;  // 1-based score bar
    std::string chord, section, key;
    bool locked = false;
};

struct VoicingCheck {
    std::size_t chordIndex = 0;
    int bar = 1;
    std::string chord, track;
    std::vector<int> pitches;  // ascending, deduplicated
    bool checked = false;      // false: fewer than two notes sound (texture), not counted
    bool valid = false;
    std::string problem;       // voicingProblem() text when invalid
};

struct HarmonicRhythm {
    std::string section;
    int bars = 0;
    int changes = 0;
    double changesPerBar = 0;
};

struct HarmonyFinding {
    std::string code;  // harmony.*
    FindingSeverity severity = FindingSeverity::Info;
    int bar = 1;
    std::size_t chordIndex = 0;
    std::string chord, track, section, explanation;
    bool locked = false;
};

struct HarmonyReviewOptions {
    double fastChangesPerBar = 2.0;   // more -> harmony.rhythm_fast
    double slowChangesPerBar = 0.25;  // fewer -> harmony.rhythm_slow
    std::size_t maxFindings = 500;
};

struct HarmonyReview {
    std::vector<HarmonyChord> chords;
    std::vector<VoicingCheck> voicings;
    std::vector<HarmonicRhythm> rhythm;
    std::vector<std::string> keyChanges;  // "D major@3" (1-based score bar)
    std::vector<HarmonyFinding> findings; // ordered by bar, chord index, code
    int voicingsChecked = 0, voicingsValid = 0;
    std::string summary;
    std::string commentary;
    Provenance provenance;
    bool truncated = false;
};

HarmonyReview reviewHarmonyPlan(const Snapshot& snapshot, const HarmonyReviewOptions& options = {}, const RoleContext& ctx = {});
Json harmonyReviewToJson(const HarmonyReview& review);

struct HarmonyRequest {
    std::string harmony;         // plan harmony name ("" = the first one used by a section, else the first)
    std::size_t candidates = 4;  // 1..8
    int chordsPerBar = 1;        // 1..2 for changed bars
    std::string engine;          // "" = keep; else a registered voice_leading / progression / texture strategy
};

struct HarmonyCandidate {
    std::string id;
    std::string strategy;                          // hp_* catalog id
    std::vector<std::vector<std::string>> bars;    // chord symbols per expanded harmony bar
    std::vector<int> changedBars, keptBars;        // 1-based harmony bars
    std::vector<std::string> regenerated;          // "TRACK@SECTION"
    int voicingsChecked = 0, voicingsValid = 0;
    double movement = 0;                           // mean semitone movement per chord change on regenerated tracks
    bool tonicEnding = false;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;                  // baseRevision = the snapshot's content revision
    std::string source = "offline";
};

struct HarmonyError {
    std::string code;  // orch.harmony.*
    std::string message;
};

struct HarmonyPlanResult {
    std::vector<HarmonyCandidate> candidates;  // fully valid first, then score desc, then id
    std::vector<std::string> dropped;          // "<strategy>: <reason>"
    HarmonyError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

HarmonyPlanResult planProgressions(const Snapshot& snapshot, const HarmonyRequest& request, const RoleContext& ctx = {});
ChangeRequest harmonyProposal(const Snapshot& snapshot, const HarmonyCandidate& candidate);

struct ModulationRequest {
    std::string harmony;     // "" = as HarmonyRequest
    KeySignature target;
    int bar = 2;             // 1-based harmony bar of the boundary (2..bars)
    std::string voicing;     // "" | close | open | drop2 | drop3 | spread
};

struct ModulationResult {
    std::optional<ChangeRequest> proposal;  // plan revision authored by harmony_specialist
    std::vector<int> changedBars, keptBars;
    std::string pivot, method;
    HarmonyError error;
    bool ok() const { return error.code.empty(); }
};

ModulationResult modulationProposal(const Snapshot& snapshot, const ModulationRequest& request);

}  // namespace mg::orch
