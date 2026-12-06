#pragma once
// MG-270 originality and diversity measurements. A transposition- and tempo-invariant melodic-rhythmic
// fingerprint (units of consecutive (pitch interval, inter-onset-ratio class) steps on every pitched track's
// skyline, after Doraisamy & Rueger 2003), pairwise comparison with located matches, and batch statistics:
// within-batch duplicate rate, nearest-neighbour distances and coverage of a reference set (after Naeem et
// al. 2020, k-NN balls). References are passed in memory and must be original or the project's own fixtures
// or outputs; nothing is fetched or stored. Every result is a similarity measurement, never a legal
// determination of originality, infringement or non-infringement. Independent of the MG-085 screening
// (`fingerprint` / `screenOriginality`), which is unchanged. Qt-free.
#include <compare>
#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"

namespace mg::analysis {

extern const char* const kSimilarityDisclaimer;

// Step between notes i-1 and i of a line (i >= 2): interval p_i - p_(i-1) clamped to -12..12 and rhythm class
// round(2 log2((s_i - s_(i-1)) / (s_(i-1) - s_(i-2)))) clamped to -6..6.
struct FingerprintStep {
    int interval = 0;
    int rhythm = 0;
    auto operator<=>(const FingerprintStep&) const = default;
};
using FingerprintUnit = std::vector<FingerprintStep>;  // unitSteps consecutive steps of one line

struct UnitOccurrence {
    int track = 0;      // index into Composition::tracks
    std::string voice = "top1";  // MG-687: voice line label (motif_search.h voiceLines); "top1" in top mode
    Tick start = 0;     // start of the first of the unitSteps + 2 notes
    Tick end = 0;       // end of the last note
    std::vector<StableId> noteIds;
};

struct InvariantFingerprint {
    int unitSteps = 4;
    std::map<FingerprintUnit, std::vector<UnitOccurrence>> units;  // set semantics over units; all occurrences kept
    bool empty() const { return units.empty(); }
};
// MG-687 (R6-019): which lines are fingerprinted. Top (default, unchanged): per pitched track the highest note per onset.
// All: every voice line of every pitched track (motif_search.h voiceLines: top1..top8, bottom1..bottom8, identical lines
// once), each occurrence naming its voice. Near-duplicate similarity (DiversityOptions::voices) uses the same fingerprints.
enum class FingerprintVoices { Top, All };
const char* fingerprintVoicesName(FingerprintVoices v);  // "top" | "all"

// Lines: per pitched track (not drums/percussion), notes with duration > 0, highest note per onset, onset order.
InvariantFingerprint invariantFingerprint(const Composition& c, int unitSteps = 4, FingerprintVoices voices = FingerprintVoices::Top);

struct FingerprintMatch {
    FingerprintUnit unit;
    std::vector<UnitOccurrence> inA;
    std::vector<UnitOccurrence> inB;
};
struct FingerprintComparison {
    bool known = false;             // false when either fingerprint is empty
    double similarity = 0.0;        // Jaccard |A n B| / |A u B|
    double distance = 1.0;          // 1 - similarity
    double containmentAinB = 0.0;   // |A n B| / |A|
    double containmentBinA = 0.0;   // |A n B| / |B|
    std::vector<FingerprintMatch> matches;  // unit order
    std::string disclaimer;
};
FingerprintComparison compareFingerprints(const InvariantFingerprint& a, const InvariantFingerprint& b);

// provenance: "original", "project:fixture:<name>" or "project:output:<id>"; anything else is refused.
struct ReferencePiece {
    std::string name;
    std::string provenance;
    Composition composition;
};
struct DiversityOptions {
    int unitSteps = 4;
    double duplicateThreshold = 0.8;  // similarity at or above which a later item duplicates an earlier one
    int coverageK = 1;                // k of the reference k-NN radius
    FingerprintVoices voices = FingerprintVoices::Top;  // MG-687: fingerprints of batch items and references
};
struct BatchItemResult {
    std::string name;
    bool hasFingerprint = false;
    std::size_t units = 0;
    int nearest = -1;                 // index of the nearest other batch item, -1 when unknown
    double nearestDistance = 0.0;
    int duplicateOf = -1;             // first earlier item with similarity >= threshold, -1 when none
    bool referenceKnown = false;
    std::string nearestReference;
    double nearestReferenceDistance = 0.0;
};
struct BatchDiversityReport {
    std::vector<BatchItemResult> items;
    std::vector<std::vector<double>> similarity;  // batch x batch; -1 when unknown
    bool duplicateRateKnown = false;
    double duplicateRate = 0.0;       // duplicates / items with a fingerprint
    bool nearestKnown = false;
    double meanNearestDistance = 0.0;
    double minNearestDistance = 0.0;
    bool coverageKnown = false;
    double coverage = 0.0;            // covered references / references with a fingerprint
    std::size_t referencesWithFingerprint = 0;
    std::vector<std::string> coveredReferences;
    std::string disclaimer;
};
// Errors: originality.unapproved_reference, originality.bad_options.
Result<BatchDiversityReport> analyzeBatchDiversity(const std::vector<NamedComposition>& batch, const std::vector<ReferencePiece>& references,
                                                   const DiversityOptions& options = {});

}  // namespace mg::analysis
