#pragma once
// Melody specialist role (MG-205). Contract: specs/205-mg-205-melody-specialist/contracts/melody-api.md.
// Generates exact-note melodic candidates: hooks (short memorable cells), phrase arcs (single apex, stable ending),
// contrasting themes (opposed contour, different density and register against a given theme) and constrained
// revisions of an existing theme (locked positions kept exactly, head motif preserved as intervals and rhythm, range
// and scale respected, optional end-on-tonic / leap limit / raised apex). Candidates are deterministic for a seed,
// scored with an explainable expectancy model (MG-225), carry MG-153 motif identities and become MG-202 transaction
// proposals (MGL replace_motif) that the state stages, lock-checks and applies only on user approval. Offline by
// default; an enabled provider may propose scale-degree hooks that are validated and scored like the offline ones.
// Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/motif.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kMelodySpecialistRole = "melody_specialist";
inline constexpr std::size_t kMaxMelodyCandidates = 16;

enum class CandidateKind { Hook, PhraseArc, Contrast, Revision };
std::string candidateKindName(CandidateKind k);  // hook | phrase_arc | contrast | revision

struct MelodyRequest {
    KeySignature key;
    int meterNumerator = 4, meterDenominator = 4;
    int low = 60, high = 81;        // MIDI range, at least an octave (12..48 semitones)
    int bars = 1;                   // 1..4 (hooks: 1..2)
    std::size_t candidates = 4;     // 1..16
    // MG-625: the chord on every beat of the requested bars (bar 1 = the first requested bar); empty = unknown. With
    // chords, the provider is shown them and its hooks need >= kMinHookStrongBeatChordTones on strong beats.
    std::vector<MelodyChordSlot> chords;
};
inline constexpr double kMinHookStrongBeatChordTones = 0.9;  // lab prompt kit K5 guard

// MG-2370: what a candidate's score is: a model estimate from the notes, never a listening result.
inline constexpr const char* kMelodyScoreBasis = "model estimate, not listening";

struct MelodyCandidate {
    std::string id;  // e.g. "hook-1"
    CandidateKind kind = CandidateKind::Hook;
    std::vector<mgl::MotifNote> notes;      // exact notes (no rests)
    std::vector<std::string> pitchNames;    // MGL pitch names
    std::vector<mgl::Duration> rhythm;      // MGL durations
    std::string identity;                   // mgl::motifIdentity(notes)
    double expectancy = 0;   // mean MG-225 expectancy of notes 2..n (0..1)
    double leapRecovery = 1; // share of leaps (> 4 semitones) followed by a step in the opposite direction
    int apexIndex = 0;       // index of the highest note (first occurrence)
    int range = 0;           // semitones between lowest and highest note
    double score = 0;        // ranking score (higher first)
    std::string rationale;
    std::string source = "offline";  // offline | mock | model
    std::string scoreBasis = kMelodyScoreBasis;  // MG-2370
};

struct MelodyError {
    std::string code;  // orch.melody.*
    std::string message;
};

struct MelodyResult {
    std::vector<MelodyCandidate> candidates;  // ranked: score desc, then id
    MelodyError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

MelodyResult generateHooks(const MelodyRequest& req, const RoleContext& ctx = {});
MelodyResult generatePhraseArcs(const MelodyRequest& req, const RoleContext& ctx = {});
// Contrasting themes against `theme`: opposite contour direction, different note density and register centre.
MelodyResult generateContrasts(const std::vector<mgl::MotifNote>& theme, const MelodyRequest& req, const RoleContext& ctx = {});

struct RevisionConstraints {
    std::vector<std::size_t> lockedPositions;  // note indices kept exactly (pitch and length)
    std::size_t preserveHead = 0;              // first k notes kept exactly (lengths of all notes are always kept)
    bool endOnTonic = false;
    int maxLeap = 12;                          // largest interval allowed between consecutive notes (3..24)
    int raiseApexBy = 0;                       // raise the highest unlocked note by this many scale steps (0..4)
};

// Constrained revision of `theme`: candidates that satisfy every constraint (verified) or an error explaining which
// constraint cannot be met (orch.melody.infeasible).
MelodyResult reviseTheme(const std::vector<mgl::MotifNote>& theme, const RevisionConstraints& rc, const MelodyRequest& req, const RoleContext& ctx = {});

// Motif relations used by the acceptance tests and the revision checker.
bool headPreserved(const std::vector<mgl::MotifNote>& original, const std::vector<mgl::MotifNote>& candidate, std::size_t k);
bool lockedPreserved(const std::vector<mgl::MotifNote>& original, const std::vector<mgl::MotifNote>& candidate, const std::vector<std::size_t>& positions);
double contourCorrelation(const std::vector<mgl::MotifNote>& a, const std::vector<mgl::MotifNote>& b);  // -1..1 over step directions

// Exact notes of a theme or phrase from a snapshot's motif library (nullopt when absent).
std::optional<std::vector<mgl::MotifNote>> themeNotes(const Snapshot& snapshot, const std::string& name);
// MGL replace_motif transaction proposal by melody_specialist for theme `themeName`.
ChangeRequest melodyProposal(const Snapshot& snapshot, const std::string& themeName, const MelodyCandidate& candidate);

}  // namespace mg::orch
