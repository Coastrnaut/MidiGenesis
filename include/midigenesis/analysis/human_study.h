#pragma once
// MG-285 human evaluation study: package and preregistered analysis. NO STUDY HAS BEEN RUN and no participant
// exists; the study is owner-blocked (docs/lab/engineering/protocol/human-study/status.json). This module provides what the owner
// needs once volunteers take part: extended rating forms built on an MG-284 blind::StudyPackage (preregistered R1
// coherence and R2 description match, exploratory melody, groove, emotional expression, arrangement and overall
// liking, a once-per-session usability block, and a consent line that must read "yes"), strict form import, rating
// data labelled by provenance, the rater-combination rule of draft preregistration v2 (mean over raters, median as
// sensitivity), and the preregistered analysis (Wilcoxon signed-rank, Holm step-down over a fixed family,
// rank-biserial r with a percentile bootstrap interval, 10 000 resamples, seed 20261130). Synthetic data come only
// from synthesize() and are always labelled "synthetic-test"; reports on them say they are not human evidence.
// Nothing here writes docs/lab/engineering/protocol/human-evidence.json. Pure C++20, no Qt, no network; deterministic.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/blind_listening.h"
#include "midigenesis/analysis/paired_stats.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::study {

inline constexpr const char* kRatingsSchema = "midigenesis.study-ratings";
inline constexpr const char* kReportSchema = "midigenesis.study-report";
inline constexpr int kFormatVersion = 1;
inline constexpr int kPreregistrationVersion = 2;          // docs/lab/engineering/protocol/preregistration-v2.json (draft until frozen)
inline constexpr int kBootstrapResamples = 10000;          // preregistered
inline constexpr std::uint64_t kBootstrapSeed = 20261130;  // preregistered
inline constexpr const char* kSyntheticLabel = "synthetic-test: not human evidence";
inline constexpr const char* kMixedLabel = "mixed provenance: not human evidence";
inline constexpr const char* kOwnerRunLabel = "owner-run ratings with recorded consent";

enum class ScaleRole { Primary, Secondary, Exploratory, Usability };
std::string scaleRoleName(ScaleRole r);   // primary | secondary | exploratory | usability

struct StudyScale {
    std::string id;          // R1, R2, X1..X5, U1..U5
    std::string question;
    int levels = 7;
    ScaleRole role = ScaleRole::Exploratory;
    std::string outcome;     // preregistered outcome id (O6, O7, O8..O12) or "" for usability items
    std::string dimension;   // coherence, description match, melody, groove, emotion, arrangement, overall, usability
};
const std::vector<StudyScale>& studyScales();     // all twelve, in form order
const std::vector<StudyScale>& stimulusScales();  // R1, R2, X1..X5 (rated per stimulus)
const std::vector<StudyScale>& usabilityScales(); // U1..U5 (rated once per session, or "na")
const StudyScale* findScale(const std::string& id);

// ---------------- forms ----------------
// Blank extended form for one rater slot: header lines (study, provenance owner-run, empty consent line, scale
// wording), one row per stimulus in the rater's order with empty cells for R1, R2, X1..X5, then one usability row.
std::string extendedFormCsv(const blind::StudyPackage& p, const std::string& rater);

struct StimulusRating { std::string code; int position = 0; std::map<std::string, int> scores; };
struct StudyResponses {
    std::string rater;
    std::string provenance;                 // owner-run | synthetic-test
    bool consent = false;
    std::vector<StimulusRating> ratings;
    std::map<std::string, int> usability;   // U1..U5 -> 1..7; absent = "na"
};
// Errors: study.no_consent (consent line not "yes"), study.bad_form (header, rater, code/position, value outside
// 1..7, empty cell, missing stimulus, missing usability row, provenance not owner-run / synthetic-test).
Result<StudyResponses> parseExtendedForm(const blind::StudyPackage& p, const std::string& rater, const std::string& csv);

// ---------------- rating data ----------------
struct RatingRecord {
    std::string rater, arm, promptId;
    std::uint64_t seed = 0;
    std::map<std::string, int> scores;      // stimulus scale id -> 1..7
};
struct RatingData {
    std::string provenance;                 // owner-run | synthetic-test | mixed
    std::vector<RatingRecord> records;
    std::map<std::string, std::map<std::string, int>> usability;  // rater -> item -> 1..7
};
bool isHumanEvidence(const RatingData& d);  // true only for owner-run data
// Joins locked, consented forms with the package key. Errors: study.not_locked (a rater slot has no complete form),
// study.duplicate_rater, study.no_consent.
Result<RatingData> ratingData(const blind::StudyPackage& p, const std::vector<StudyResponses>& responses);
Json ratingDataToJson(const RatingData& d);               // schema midigenesis.study-ratings v1
Result<RatingData> ratingDataFromJson(const Json& j);     // study.bad_data

// ---------------- analysis ----------------
enum class Combination { Mean, Median };
std::string combinationName(Combination c);

struct Comparison { std::string id; std::string treatment; std::string reference; };   // difference = treatment - reference
const std::vector<Comparison>& preregisteredComparisons();   // A1 vs A0, A2 vs A1, A3 vs A1, A4 vs A1

struct AnalysisPlan {
    std::vector<Comparison> comparisons = preregisteredComparisons();
    std::vector<std::string> scales = {"R1", "R2", "X1", "X2", "X3", "X4", "X5"};
    double alpha = 0.05;
    int resamples = kBootstrapResamples;
    std::uint64_t seed = kBootstrapSeed;
    Combination combination = Combination::Mean;
    // Holm family. true: the 12 preregistered primary cells "O1|O3|O6:<comparison>"; O1/O3 cells take their p from
    // metricCells (MG-286 output) or count as not run (p = 1). false: only the O6 (R1) cells of this analysis.
    bool preregisteredFamily = true;
    std::vector<stats::FamilyCell> metricCells;
};
Status validatePlan(const AnalysisPlan& p);   // study.bad_plan

struct ComparisonResult {
    std::string comparison, scale, outcome, role;
    bool run = false;
    std::string note;                       // why not run, small-sample notes
    int pairs = 0;                          // complete (prompt, seed) pairs
    int excluded = 0;                       // pairs with one side missing
    double meanDifference = 0.0;            // mean of combined treatment - reference
    stats::SignedRank test;
    double r = 0.0;
    stats::BootstrapInterval ci;
    double medianSensitivityP = 1.0;        // same test on median-combined values
    double medianSensitivityR = 0.0;
    bool inFamily = false;
    double holmAdjustedP = 1.0;
    bool holmRejected = false;
};
struct UsabilitySummary { std::string item; int n = 0; int notApplicable = 0; double median = 0.0; double mean = 0.0; };

struct StudyReport {
    std::string provenance;
    bool humanEvidence = false;
    std::string label;                      // kOwnerRunLabel | kSyntheticLabel | kMixedLabel
    int raters = 0, records = 0, stimuli = 0;
    AnalysisPlan plan;
    std::string familyDescription;
    std::vector<ComparisonResult> results;  // comparison order x scale order
    std::vector<stats::HolmResult> family;
    std::vector<UsabilitySummary> usability;
    std::vector<std::string> limitations;
};
// Errors: study.bad_plan, study.bad_data (no records).
Result<StudyReport> analyze(const RatingData& d, const AnalysisPlan& plan = {});
Json reportToJson(const StudyReport& r);     // schema midigenesis.study-report v1; deterministic

// ---------------- synthetic data and power (never human evidence) ----------------
struct SyntheticSpec {
    std::vector<std::string> arms = {"A0", "A1"};
    std::map<std::string, double> armShift;  // scale points added to every rating of an arm
    int prompts = 10;                        // synthetic prompt ids S001..
    std::vector<std::uint64_t> seeds = {1, 2, 3};
    int raters = 8;
    double base = 4.0;
    double pairSd = 0.8;                     // shared by all arms of one (prompt, seed)
    double stimulusSd = 0.6;                 // per stimulus
    double raterBiasSd = 0.5;                // per rater
    double noiseSd = 0.8;                    // per rating
    bool usability = false;
    std::uint64_t seed = 1;
};
RatingData synthesize(const SyntheticSpec& s);   // provenance "synthetic-test", ratings rounded and clamped to 1..7

struct PowerAssumptions {
    int pairs = 30;
    int raters = 8;
    double shift = 0.5;                      // true mean difference in scale points
    double pairSd = 0.8, stimulusSd = 0.6, raterBiasSd = 0.5, noiseSd = 0.8;
    double alpha = 0.05 / 12.0;              // first Holm step of the 12-cell family (conservative)
    int replications = 1000;
    std::uint64_t seed = kBootstrapSeed;
};
struct PowerResult {
    double power = 0.0;
    double mcse = 0.0;                       // Monte Carlo standard error sqrt(p (1 - p) / replications)
    int replications = 0;
    std::string label = "simulation under stated planning assumptions, not data";
};
PowerResult simulatePower(const PowerAssumptions& a);

}  // namespace mg::study
