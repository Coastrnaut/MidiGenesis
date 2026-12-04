#pragma once
// Genre specialist role (MG-215). Contract: specs/215-mg-215-genre-specialist/contracts/genre-api.md.
// Selects a catalog genre profile (MG-250; generic stylistic conventions, no artist, work or recording) for a piece and
// states its explicit style targets: tempo range, metre, key mode, harmonic rhythm, required roles, the profile's
// strategy per role, and the documented advisory metric ranges of the matching metric style (MG-261/264/265). Each
// target is reported as met, missed, excepted or unknown, linked to bars and tracks where it can be localized.
// Ranges are soft: a tempo or harmonic rhythm outside its range is missed with a graded penalty proportional to its
// distance (see GenreTarget::penalty), never rejected.
// Exceptions are transparent: every exception names its target, reason and owner, comes from the request or from a
// hard intent constraint, and is reported; nothing is silently waived. Adapts the plan to the profile by minimal,
// lock-respecting proposals (tempo clamped into the range by a plan revision; a track switched to the profile's
// strategy by a transaction), each dry-run on a private copy with the MG-202 lock invariant. Style requests that name
// an artist or a work ("in the style of", "sounds like", ...) are refused: no imitation. Offline and deterministic;
// an enabled provider may add a short commentary over the symbolic findings only. Part of mg_core (ADR 0003).
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/theorist.h"

namespace mg::orch {

inline constexpr const char* kGenreSpecialistRole = "genre_specialist";
inline constexpr std::size_t kMaxGenreCandidates = 8;
inline constexpr std::size_t kMaxGenreRanking = 5;

// The phrase of `text` that refers to imitating an artist or a work ("in the style of", "sounds like", "imitate",
// "cover of", ...), or nullopt. Case-insensitive.
std::optional<std::string> artistReference(const std::string& text);

struct GenreException {
    std::string target;  // a target id of the review (e.g. "tempo", "engine:BASS", "metric:groove.timing_deviation")
    std::string reason;  // non-empty
    std::string owner = kUserAuthor;
    std::string origin = "request";  // request | intent (from a hard intent constraint)
};

struct GenreTarget {
    std::string id;  // tempo | meter | key_mode | harmonic_rhythm | role:<role> | engine:<track> | metric:<metric id> | band:<metric id>
    std::string expected, actual;
    std::string status = "unknown";  // met | missed | excepted | unknown
    std::string source;              // the profile or the style-target rationale
    bool advisory = false;           // true for metric conventions and engine choices (info findings)
    std::vector<int> bars;           // 1-based bars the target is localized to (empty = whole piece)
    std::vector<std::string> tracks;
    std::string exception;  // reason when excepted
    // Soft ranges (research mismatch item 5): for range targets (tempo, harmonic rhythm) `deviation` is the relative
    // distance outside the range (gen::rangeDeviation; the largest over all tempos) and `penalty` = gen::softRangePenalty
    // (0..1). Categorical targets (meter, key mode, roles) have penalty 1 when missed. A missed range target is never a
    // rejection: it costs `penalty` of one target in the score and is an info finding up to gen::kSoftRangeWarnDeviation,
    // a warning beyond.
    double deviation = 0.0;
    double penalty = 0.0;
    // MG-661 (R6-049): true for every range target (tempo, harmonic_rhythm, metric:*, band:*), which is soft: a value
    // outside costs `penalty`, never a rejection; false for categorical targets (meter, key_mode, role:*, engine:*).
    bool soft = false;
};

struct GenreFinding {
    std::string code;  // genre.target_missed | genre.exception | genre.unknown_profile | genre.unused_exception
    FindingSeverity severity = FindingSeverity::Warning;
    int bar = 1;
    std::string target;
    std::vector<std::string> tracks;
    std::string explanation;
};

struct GenreMatch {
    std::string profile;
    std::string family;
    // (met + sum over missed of (1 - penalty)) / (met + missed) over the core targets (tempo, meter, key mode, harmonic
    // rhythm, roles): a range target just outside its range keeps most of its credit (soft ranges).
    double score = 0;
    int met = 0, missed = 0, unknown = 0;
};

struct GenreOptions {
    std::string profile;  // "" = the genre intent constraint when it names a catalog profile, else the best match
    std::vector<GenreException> exceptions;
    std::string styleHint;  // free text; refused when it refers to an artist or a work
    // MG-661 (R6-049): human-referenced bands used for band:<metric id> targets; nullptr = analysis::builtinStyleBands().
    const analysis::StyleBandSet* styleBands = nullptr;
};

struct GenreReview {
    std::string profile, family, metricStyle;
    std::string selection;  // request | intent | best_match
    std::vector<GenreMatch> ranking;  // best kMaxGenreRanking matches
    std::vector<GenreTarget> targets;
    std::vector<GenreException> exceptions;  // applied exceptions (intent first, then request)
    std::vector<GenreFinding> findings;      // ordered by bar, code, target
    std::string summary, commentary;
    Provenance provenance;
    std::string error;  // orch.genre.unknown_profile | orch.genre.artist_reference | orch.genre.no_profile
};

// Every catalog profile ranked by its core-target score (desc), ties in catalog order.
std::vector<GenreMatch> rankGenreProfiles(const Snapshot& snapshot);
GenreReview analyseGenre(const Snapshot& snapshot, const GenreOptions& options = {}, const RoleContext& ctx = {});
Json genreReviewToJson(const GenreReview& review);

struct GenreRequest {
    std::string profile;               // catalog id (required)
    std::vector<std::string> targets;  // "tempo", "engines" (empty = both)
    std::vector<GenreException> exceptions;
    std::string styleHint;
    std::size_t candidates = 4;
};

struct GenreCandidate {
    std::string id;
    std::string target;  // tempo | engine:<track>
    std::string track;
    std::string strategy;  // the profile strategy (engine) or "" (tempo)
    std::string before, after;
    std::uint64_t seed = 0;
    ChangeKind kind = ChangeKind::Transaction;
    mgl::Transaction transaction;
    std::optional<mgl::Document> plan;
    std::vector<std::string> honoredExceptions;  // targets left alone because of an exception
    double score = 0;                            // core-target score after the change
    std::string rationale;
    std::string source = "offline";
};

struct GenreError {
    std::string code;  // orch.genre.*
    std::string message;
};

struct GenreResult {
    std::vector<GenreCandidate> candidates;  // score desc, then tempo first, then profile role order
    std::vector<std::string> dropped;        // including every excepted or out-of-scope target, with its reason
    GenreError error;
    Provenance provenance;
    bool ok() const { return error.code.empty(); }
};

GenreResult proposeGenre(const Snapshot& snapshot, const GenreRequest& request, const RoleContext& ctx = {});
ChangeRequest genreProposal(const Snapshot& snapshot, const GenreCandidate& candidate);

}  // namespace mg::orch
