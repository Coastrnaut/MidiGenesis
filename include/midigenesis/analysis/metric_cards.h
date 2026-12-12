#pragma once
// MG-733 (R6-147; paper reasons C13-R1, C13-R2, C14-R1): the full metric documentation card. One card per registered
// metric: the MG-730 validity record and MG-712 relation declarations (unchanged), the definition fields of the
// registry and the result fields (relation verdicts, known-groups sensitivity, monotonicity, redundancy). A result
// field other than `untested` exists only with a citation (result file path, file sha256, experiment entry hash) read
// from a validity-results file (`midigenesis.r6.metric_card_results.v1`). Cards never state a quality reading.
// Contract: specs/733-mg-733-metric-documentation-cards/contracts/metric-cards.md. Qt-free, offline, deterministic.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kMetricCardResultsSchema = "midigenesis.r6.metric_card_results.v1";
inline constexpr const char* kMetricCardsPagesFolder = "tests/resources/generated/engineering/rounds/round6/metric-cards";
inline constexpr const char* kUntested = "untested";

struct CardResultInput {
    std::string path;   // as cited: relative, forward slashes
    std::string bytes;  // the file content
};

struct CardCitation {
    std::string file;
    std::string sha256;
    std::string entryHash;
};

// A relation, known-groups or monotonicity field. verdict "untested" has no other data.
struct CardVerdict {
    std::string verdict = kUntested;
    std::optional<double> estimate;
    std::optional<std::pair<double, double>> interval;
    std::optional<CardCitation> citation;
};

struct CardPartner {
    std::string metric;
    double rho = 0.0;
};

struct CardRedundancy {
    bool reported = false;  // false = untested
    std::string cluster;
    std::vector<CardPartner> partners;
    std::optional<CardCitation> citation;
};

struct MetricCardResults {
    std::map<std::string, CardVerdict> relations;  // relation key -> verdict (absent key = untested)
    CardVerdict knownGroups;
    CardVerdict monotonicity;
    CardRedundancy redundancy;
};

struct CardResults {
    std::map<std::string, MetricCardResults> byMetric;  // metric id -> fields from the files
};

// Validates and merges the result files in the given order. Error code "metric_cards.results" with a message naming
// the file and the problem: not JSON, wrong schema, missing or malformed entry_hash (64 lowercase hex), unknown key,
// unknown verdict word (including `untested`), unregistered metric or partner, a metric repeated in one file, a second
// source for one field, an interval that is not two numbers lo <= hi, a correlation outside [-1, 1].
Result<CardResults> parseCardResults(const std::vector<CardResultInput>& inputs);

// {schema midigenesis.r6.metric_card.v1, id, family, kind, card, relations, definition, results}.
Json metricCardFullJson(const MetricSpec& m, const CardResults& results);

// The reader-facing page of one metric and the index of every registered metric (registry order).
std::string metricCardMarkdown(const MetricSpec& m, const CardResults& results);
std::string metricCardsIndexMarkdown(const CardResults& results);
std::string metricCardPageName(const std::string& id);  // "<id>.md"

// The quality readings in a text: each forbidden word or phrase (better, worse, good, bad, quality score, higher
// quality, lower quality; whole words, any case) left after removing "not a quality score" and "not quality".
std::vector<std::string> qualityReadings(const std::string& text);

}  // namespace mg::analysis
