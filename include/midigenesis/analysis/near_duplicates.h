#pragma once
// MG-2701 (extends MG-743): near duplicates among ranked candidates and inside one song. Candidates whose notes are
// identical form one group named by the best-ranked member (metric ties with different notes stay apart); a shortlist
// walk drops a candidate whose resemblance (an MG-743 representation) to an already kept one reaches the threshold and
// always keeps the top candidate; section pairs of one song list their resemblance per representation, with verse pairs
// flagged at the interval threshold. A similarity measurement only: never a legal determination; the word "copy" is
// never used in the text. Read-only and opt-in: the ranking, its archive, the MG-743 functions and every stored project
// stay unchanged; no metric registry row. Contract: specs/2701-mg-2701-extends-mg-743-near-duplicate-representations-
// in-the-shared/contracts/near-duplicates.md. Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/similarity_representations.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kNearDuplicatesVersion = "mg-2701/1";

// A ranked candidate's music is a NamedComposition (metric_registry.h: candidate id, song); a candidate without one is
// grouped alone (fingerprint unknown).

struct FingerprintGroup {
    std::string name;                  // the best-ranked member
    std::vector<std::string> members;  // rank order, at least one
    bool fingerprintKnown = true;
};

// Identity of the notes: per track in order, the notes sorted by (start, pitch, duration, velocity), SHA-256.
std::string noteFingerprint(const Composition& song);
std::vector<FingerprintGroup> groupIdenticalCandidates(const RankingResult& ranking, const std::vector<NamedComposition>& music);
Json fingerprintGroupsJson(const std::vector<FingerprintGroup>& groups);

struct SuppressionOptions {
    SimRepr repr = SimRepr::Interval;
    int n = 0;  // 0: the representation's default
    double threshold = 0.8;
};

struct SuppressionEntry {
    std::string id;
    bool kept = true;
    std::string nearDuplicateOf;       // dropped only: the first kept candidate (by rank) it reaches the threshold with
    std::optional<double> resemblance; // to that candidate (dropped), or the highest to any kept one; unknown: none
};

struct Suppression {
    SuppressionOptions options;
    int n = 0;  // the n used
    std::vector<SuppressionEntry> entries;  // rank order
};

// Errors: originality.bad_options (threshold outside (0, 1]); the MG-743 representation errors pass through.
Result<Suppression> suppressNearDuplicates(const RankingResult& ranking, const std::vector<NamedComposition>& music, const SuppressionOptions& options = {});
Json suppressionJson(const Suppression& s);

struct SectionPair {
    std::string a, b;  // "label (bar N)"
    std::optional<double> interval, contour, onset;  // unknown when a side has no notes
    bool verseRepeat = false;
};

struct SectionPairs {
    double threshold = 0.8;
    std::vector<SectionPair> pairs;  // i < j in start order
};

// Errors: originality.bad_options (threshold outside (0, 1]).
Result<SectionPairs> similarSections(const Composition& song, double verseThreshold = 0.8);
// One line per pair; "no declared sections" without sections.
std::string similarSectionsText(const Composition& song, const SectionPairs& pairs);

}  // namespace mg::analysis
