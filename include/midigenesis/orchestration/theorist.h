#pragma once
// Music theorist role (MG-204). Contract: specs/204-mg-204-music-theorist-role/contracts/theorist-api.md.
// Reviews the harmony of an MG-202 snapshot against its key (and key changes): roman-numeral analysis and harmonic
// function of every chord event, diatonic membership, explained exceptions (secondary dominants that resolve,
// modal mixture), functional retrogressions and unresolved dominants, static harmony, section-end cadences against
// the plan's cadence goals, and the tonal target of the final cadence. Every finding is linked to a score bar,
// a chord index, the chord symbol and its section, with an explanation. Suggested fixes become an MG-202 transaction
// proposal (MGL revise_chord) that never touches locked chords. Offline and deterministic; an enabled provider may
// add a short commentary over the symbolic findings only (bounded, validated, labelled).
// Part of mg_core (ADR 0003).
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr const char* kMusicTheoristRole = "music_theorist";

enum class FindingSeverity { Info, Warning, Error };
std::string findingSeverityName(FindingSeverity s);  // info | warning | error

struct TheoryFinding {
    std::string code;  // theory.*
    FindingSeverity severity = FindingSeverity::Info;
    int bar = 1;                  // 1-based score bar of the chord (or section end)
    std::size_t chordIndex = 0;   // index into the score's chord list
    std::string chord;            // chord symbol as in the score
    std::string roman;            // analysis in the key in force ("?" when no diatonic degree)
    std::string function;         // tonic | predominant | dominant | chromatic
    std::string section;          // label of the section containing the chord
    std::string key;              // key in force, e.g. "G major"
    std::string explanation;      // full sentence naming bar and chord
    bool exception = false;       // an intentional, explained departure from the grammar
    std::string exceptionReason;
    std::string suggestion;       // replacement chord symbol, empty when none
    bool locked = false;          // the chord is locked: no suggestion is proposed
};

struct ChordAnalysis {
    std::size_t index = 0;
    int bar = 1;
    std::string chord, roman, function, section, key;
    bool diatonic = false;
};

struct TheoryOptions {
    int staticBars = 8;                 // same chord for more than this many bars -> theory.static_harmony
    bool expectTonicEnding = true;      // tonal target: the piece ends on the tonic
    std::size_t maxFindings = 500;
};

struct TheoryReview {
    std::vector<ChordAnalysis> chords;
    std::vector<TheoryFinding> findings;  // ordered by bar, then chord index, then code
    int warnings = 0, errors = 0, exceptions = 0;
    std::string summary;      // one paragraph, offline
    std::string commentary;   // optional provider commentary (empty offline)
    Provenance provenance;
    bool truncated = false;
};

TheoryReview reviewHarmony(const Snapshot& snapshot, const TheoryOptions& options = {}, const RoleContext& ctx = {});

// Transaction proposal (MGL revise_chord) applying the review's suggestions to unlocked chords that come from plan
// harmonies; nullopt when there is nothing to propose.
std::optional<ChangeRequest> theoristProposal(const TheoryReview& review, const Snapshot& snapshot);

Json theoryReviewToJson(const TheoryReview& r);

}  // namespace mg::orch
