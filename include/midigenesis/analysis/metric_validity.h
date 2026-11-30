#pragma once
// MG-287 metric validity study. NO HUMAN RATING EXISTS (MG-285 is owner-blocked), so:
//  - metric-versus-human correlation (Spearman rho, Kendall tau-b, bootstrap intervals, permutation p, Holm across
//    metrics) and inter-rater reliability (Krippendorff alpha, interval and ordinal) are tooling, verified on labelled
//    synthetic data, and reported as "blocked" until owner-run ratings exist;
//  - evidence that needs no listener is run on original constructed material (MG-273 synthetic reference set and the
//    MG-286 benchmark report): invariance under tempo and velocity changes, known-groups contrasts against a seeded
//    degradation (pitch shuffle) with expectations stated before the run, gaming sensitivity (a random-mutation
//    search maximising one metric alone) and rank stability of the MG-286 arm ranking.
// None of this shows that a metric tracks what listeners hear. Failures are reported, never tuned away.
// Pure C++20, no Qt, no network; deterministic.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/human_study.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::validity {

inline constexpr const char* kReportSchema = "midigenesis.metric-validity";
inline constexpr int kReportVersion = 1;
inline constexpr const char* kHumanBlocked =
    "blocked: no owner-run human ratings exist (MG-285 owner-blocked); the tooling is verified on synthetic data only";

// ---------------- statistics ----------------
std::vector<double> midRanks(const std::vector<double>& v);
// nullopt when n < 3, sizes differ or either input is constant.
std::optional<double> spearman(const std::vector<double>& x, const std::vector<double>& y);
std::optional<double> kendallTauB(const std::vector<double>& x, const std::vector<double>& y);

struct Correlation {
    int n = 0, excluded = 0;
    bool defined = false;
    double rho = 0.0, tauB = 0.0;
    double rhoLow = 0.0, rhoHigh = 0.0, tauLow = 0.0, tauHigh = 0.0;   // percentile bootstrap (undefined resamples skipped)
    int undefinedResamples = 0;
    double pPermutation = 1.0;   // two-sided, (1 + #|rho_perm| >= |rho|) / (1 + permutations)
    std::string note;
};
// Pairs with an unknown value on either side are excluded and counted.
Correlation correlate(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y, int resamples,
                      std::uint64_t seed, int permutations);

enum class Level { Interval, Ordinal };
std::string levelName(Level l);
// raterByUnit[r][u]; missing values allowed. Units with fewer than 2 values are dropped. nullopt when fewer than 2
// pairable units remain or the expected disagreement is 0.
std::optional<double> krippendorffAlpha(const std::vector<std::vector<std::optional<double>>>& raterByUnit, Level level);

// ---------------- metric versus human ratings ----------------
using MetricTable = std::map<std::string, std::map<std::string, std::optional<double>>>;   // "arm|prompt|seed" -> metric -> value
std::string stimulusKey(const std::string& arm, const std::string& prompt, std::uint64_t seed);

struct HumanValidityConfig {
    std::vector<std::string> metrics;           // empty = studiedMetrics()
    std::vector<std::string> scales = {"R1", "R2", "X1", "X2", "X3", "X4", "X5"};
    int resamples = 2000;
    int permutations = 2000;
    std::uint64_t seed = 20261130;
    double alpha = 0.05;
};
struct HumanValidityRow { std::string metric, scale; Correlation c; double holmAdjustedP = 1.0; bool holmRejected = false; };
struct ReliabilityRow { std::string scale; Level level = Level::Interval; int units = 0, raters = 0; std::optional<double> alpha; };
struct HumanValidity {
    std::string provenance;
    bool humanEvidence = false;
    std::string label;
    std::vector<HumanValidityRow> rows;
    std::vector<ReliabilityRow> reliability;
};
// Errors: validity.bad_input (no records, unknown scale).
Result<HumanValidity> metricHumanValidity(const study::RatingData& d, const MetricTable& metrics, const HumanValidityConfig& cfg = {});
Json humanValidityToJson(const HumanValidity& h);

// ---------------- validity without humans ----------------
const std::vector<std::string>& studiedMetrics();   // O1..O5 of preregistration v1 + critique-fitness metrics

struct InvarianceRow { std::string metric, perturbation, expectation; double tolerance = 0.0; double maxAbsChange = 0.0; int pieces = 0; int unknown = 0; bool pass = true; };
std::vector<InvarianceRow> invarianceChecks(const std::vector<analysis::CalibrationReference>& refs);

Composition degrade(const Composition& c, std::uint64_t seed);   // seeded shuffle of the pitch sequence of every pitched non-drum track
struct KnownGroupsRow {
    std::string metric, expectation;            // "lower" | "unchanged"
    int n = 0, unknown = 0;
    double shareExpected = 0.0;                 // share of pieces in the expected direction (unchanged: |d| <= 1e-9)
    double maxAbsChange = 0.0, meanChange = 0.0;
    stats::SignedRank test;                     // degraded - original
    double r = 0.0, rLow = 0.0, rHigh = 0.0;
    std::string verdict;                        // pass | fail | inconclusive
};
std::vector<KnownGroupsRow> knownGroups(const std::vector<analysis::CalibrationReference>& refs, std::uint64_t seed);

struct GamingRow { std::string metric; int pieces = 0; int budget = 0; double meanTargetGain = 0.0; double meanOtherChange = 0.0; double maxTargetGain = 0.0; std::string flag; };
std::vector<GamingRow> gamingProbe(const std::vector<analysis::CalibrationReference>& refs, int budget, std::uint64_t seed);

struct RankStabilityRow {
    std::string outcome;
    std::vector<std::string> arms;              // arms with values
    int cases = 0;
    std::vector<std::string> ranking;           // full-data ranking, highest mean first
    std::optional<double> meanSeedTau;
    std::optional<double> bootstrapAgreement;
    std::string status;                         // run | not run: ...
};
std::vector<RankStabilityRow> rankStability(const Json& benchmarkReport, int resamples, std::uint64_t seed);

// ---------------- report ----------------
struct ValidityConfig { int gamingBudget = 40; int rankResamples = 1000; std::uint64_t seed = 20261130; };
struct ValidityReport {
    ValidityConfig config;
    int referencePieces = 0;
    std::vector<InvarianceRow> invariance;
    std::vector<KnownGroupsRow> knownGroups;
    std::vector<GamingRow> gaming;
    std::vector<RankStabilityRow> rankStability;
    std::vector<std::string> failures;
    std::vector<std::string> limitations;
};
// benchmarkReport may be null (rank stability then "not run").
Result<ValidityReport> runValidityStudy(const ValidityConfig& cfg, const Json* benchmarkReport);
Json reportToJson(const ValidityReport& r);

}  // namespace mg::validity
