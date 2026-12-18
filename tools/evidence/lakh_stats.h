// MG-3705: per-genre and all-genre metric statistics from the Lakh scores (`mg_evidence lakh-stats`).
// Rules: research-lakh.md sections 1, 2, 7, 8 and amendment 1 (section 10), frozen part pinned (kRulesFrozenSha256).
// The corpus rules themselves are applied by MG-3704 (`lakh-select`): corpus.tsv is the kept set, and its artist key and
// fold are read, never recomputed. This file reads inputs as text, joins them, assigns the T1/T2/T3 genre tiers and
// writes one aggregate JSON document (specs/3705-mg-3705-lakh-genre-statistics/contracts/lakh-genre-statistics-file.md):
// quantiles (type 7), artist-cluster bootstrap CIs, five fold rotations, Spearman matrices and counts. It never writes
// a path, file name, MD5, track id, title or artist key, and no statistic over fewer than 100 files.
// Portable standard C++; links mg_core only.
#pragma once

#include "midigenesis/core/json.h"

#include <optional>
#include <string>

namespace mgevidence::lakhstats {

inline constexpr const char* kRulesFrozenSha256 = "4478ee85f546857cac1aff453ad07ec7f602c4f42c8c50c44d925c0f412d1c91";
inline constexpr const char* kSchema = "mg.lakh.genre_statistics";
inline constexpr int kResamples = 2000;
inline constexpr std::size_t kMinFiles = 100;      // no statistic other than counts below this (FR-022)
inline constexpr std::size_t kProfileFiles = 200;  // profile status (rules 2.3)

// The text of every input (read by the command; the tests pass synthetic text).
struct Inputs {
    std::string rules;
    std::string corpus;
    std::string selection;
    std::string table;
    std::optional<std::string> restTable;
    std::string cd2c;
    std::string cd2;
    std::optional<std::string> lastfm;
    std::string computedUtc;
    std::optional<std::string> leadRule;
    int jobs = 1;
};

// The frozen part of the rules file: the whole text without an amendment, otherwise the bytes before the blank line
// that precedes the `## 10.` heading (FR-002).
std::string rulesFrozenPart(const std::string& rules);

// Parses and checks every input (lakh.columns, lakh.join, lakh.scorer, lakh.fold), then checks the rules file's frozen
// part against `rulesPin` (lakh.rules), then computes the document. Throws EvidenceError on a refusal; its message names
// only the input, never a row's content.
mg::Json computeStatistics(const Inputs& in, const std::string& rulesPin = kRulesFrozenSha256);

// The committed bytes (FR-023) and the one-line stdout summary.
std::string render(const mg::Json& doc);
mg::Json summaryOf(const mg::Json& doc, const std::string& outSha256);

// True when `s` has the form YYYY-MM-DDTHH:MM:SSZ.
bool validUtc(const std::string& s);

}  // namespace mgevidence::lakhstats
