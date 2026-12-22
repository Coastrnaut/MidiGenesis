#pragma once
// Bass specialist role (MG-208). Contract: specs/208-mg-208-bass-specialist/contracts/bass-api.md.
// Coordinates the bass with harmony and kick: reviews register, chord tones at chord changes, alignment with kick
// drum hits (GM 35/36), near-miss flams and low-register collisions with other pitched tracks, each linked to bar and
// tracks; proposes bass lines for a section made by catalog bass strategies, each dry-run on a private project copy
// and kept only when inside the register, free of collisions and distinct; locked tracks and sections are refused
// and locked notes (locked patterns) survive every dry run. Offline and deterministic; an enabled provider may add a
// short commentary over the symbolic findings only. Part of mg_core (ADR 0003).
// MG-2372 (specs/2372-mg-2372-extends-mg-208-bass-specialist), both opt-in: named deliberate rubs (person-locked bass
// notes within the flam window of a kick, not on it) are reported as bass.deliberate_rub instead of flams and kept by every
// proposal; the syncopated-kick switch measures off-beat kicks met by a bass start and adds 0.2 x that share to the
// ranking. With both off every MG-208 output is byte-identical.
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

inline constexpr const char* kBassSpecialistRole = "bass_specialist";
inline constexpr std::size_t kMaxBassCandidates = 8;
inline constexpr double kMinBassDistance = 0.1;
inline constexpr int kDefaultBassLow = 28;   // E1
inline constexpr int kDefaultBassHigh = 55;  // G3

struct BassMeasures {
    int notes = 0, notesInRegister = 0;
    double registerCompliance = 0;
    int chordChanges = 0, chordToneAtChange = 0, rootAtChange = 0;
    double chordToneShare = 0, rootShare = 0;
    int bassOnsets = 0, alignedOnsets = 0;
    double kickAlignment = -1;  // -1: no kick notes
    int flams = 0, collisions = 0;
    int lockedCollisions = 0;  // collisions involving user-locked bass notes (kept by the user, never disqualifying)
    // MG-2372 (reported only when requested)
    int deliberateRubs = 0;            // named rubs among the measured notes (not counted as flams)
    int syncopatedKicks = 0, syncopatedMet = 0;
    double syncopatedAlignment = -1;   // -1: no syncopated kick or the switch is off
};

struct BassFinding {
    std::string code;  // bass.register | bass.no_note_at_change | bass.non_chord_tone | bass.flam | bass.collision | bass.empty
    FindingSeverity severity = FindingSeverity::Info;
    int bar = 1;
    std::string track, other, chord, explanation;
    std::vector<int> pitches;
};

struct BassOptions {
    std::string bassTrack;  // "" = first bass-role track
    std::string kickTrack;  // "" = every drums-role or channel-10 track
    std::size_t maxFindings = 500;
    std::vector<StableId> deliberateRubs;  // MG-2372: person-locked bass notes kept as intended timing rubs
    bool syncopatedKicks = false;          // MG-2372: measure the off-beat kicks the bass meets
};

struct BassReview {
    std::string bassTrack, kickTrack;  // kickTrack "" when none
    int registerLow = kDefaultBassLow, registerHigh = kDefaultBassHigh;
    BassMeasures measures;
    std::vector<BassFinding> findings;  // ordered by bar, code
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.bass.no_bass when no bass track
    bool truncated = false;
    bool reportsRubs = false, reportsSyncopation = false;  // MG-2372: the options were set (JSON keys appear)
};

BassReview analyseBass(const Snapshot& snapshot, const BassOptions& options = {}, const RoleContext& ctx = {});
Json bassReviewToJson(const BassReview& review);

struct BassRequest {
    std::string track;                    // "" = first bass-role track
    std::string section;                  // plan section name
    std::size_t candidates = 4;           // 1..8
    std::vector<std::string> strategies;  // optional explicit list (category bass, role bass)
    std::string kickTrack;                // optional
    std::vector<StableId> deliberateRubs;  // MG-2372 (see BassOptions)
    bool syncopatedKicks = false;          // MG-2372
};

struct BassCandidate {
    std::string id;
    std::string strategy;
    std::uint64_t seed = 0;
    std::vector<Note> notes;  // bass notes starting in the section after the dry run
    BassMeasures measures;    // inside the section
    double distanceToCurrent = 1;
    double score = 0;
    std::string rationale;
    mgl::Transaction transaction;
    std::string source = "offline";
    std::vector<StableId> keptRubs;  // MG-2372: named rubs kept unchanged, ascending
};

struct BassError {
    std::string code;  // orch.bass.* (MG-2372: orch.bass.rub)
    std::string message;
};

struct BassResult {
    std::vector<BassCandidate> candidates;  // score desc, then attempt order
    std::vector<std::string> dropped;
    BassError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

BassResult proposeBassLines(const Snapshot& snapshot, const BassRequest& request, const RoleContext& ctx = {});
ChangeRequest bassProposal(const Snapshot& snapshot, const BassCandidate& candidate);

}  // namespace mg::orch
