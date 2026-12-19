// MG-3705: per-genre and all-genre metric statistics over the combined Lakh + GigaMIDI corpus (`mg_evidence lakh-stats`).
// Rules: research-lakh.md through amendment 18 (section 30; one combined corpus, artist variant groups share a fold,
// an industrial reference block),
// pinned whole (kRulesPinSha256). The corpus rules are applied by MG-3704 (`lakh-select`) and MG-3709 (`giga-select`),
// which writes the combined corpus (Lakh plus GigaMIDI, a source column, final folds): its artist key, artist group and
// fold are read, never recomputed. This file reads inputs as text, joins every corpus row to its source's score table
// by file sha256 (only the selected rows are read), assigns the genre
// tiers (Lakh T1/T2/T3 from CD2C, CD2 and the artist majority; GigaMIDI G1/G2/G3 as giga-select wrote them) and the
// levels A/B/C, and writes one aggregate JSON document
// (specs/3705-mg-3705-lakh-genre-statistics/contracts/lakh-genre-statistics-file.md): quantiles (type 7), artist-cluster
// bootstrap CIs, five fold rotations, Spearman matrices and counts. It never writes a path, file name, MD5, sha256,
// track id, title or artist key, and no statistic over fewer than 100 files.
// Portable standard C++; links mg_core only.
#pragma once

#include "midigenesis/core/json.h"

#include <optional>
#include <string>
#include <vector>

namespace mgevidence::lakhstats {

// research-lakh.md through section 32 (amendment 19); sections 1-9 alone hash to 4478ee85... (the first pin).
inline constexpr const char* kRulesPinSha256 = "c9cba21ec4da3268f186ab5014055cd8c6053c418d2bd7dcd4e4d6edc3209f4a";
inline constexpr const char* kRulesNextHeading = "## 33.";
inline constexpr const char* kSchema = "mg.lakh.genre_statistics";
inline constexpr int kResamples = 2000;
inline constexpr std::size_t kMinFiles = 100;      // no statistic other than counts below this (FR-022)
inline constexpr std::size_t kProfileFiles = 200;  // profile status (rules 2.3)

// One source: its selection.json and its score table. The selection schema names the source
// (mg.lakh.selection.v1 = lakh, mg.giga.selection.v1 = giga).
struct Source {
    std::string selection;
    std::string table;
};

// The text of every input (read by the command; the tests pass synthetic text).
struct Inputs {
    std::string rules;
    std::string corpus;           // the combined corpus.tsv (optional columns source, artist_group, file_sha256, genre, tier)
    std::vector<Source> sources;  // exactly one lakh source, at most one giga source, any order
    std::string cd2c;
    std::string cd2;
    std::optional<std::string> lastfm;
    std::optional<std::string> artistKeys;  // MG-3704 artist_keys.tsv: MSD-wide T1/T2 labels for the Lakh T3 majority
    std::string computedUtc;
    std::optional<std::string> leadRule;
    int jobs = 1;
};

// The pinned part of the rules file: the whole text, or, once a later amendment exists, the bytes before the blank line
// that precedes its heading (kRulesNextHeading), so later dated amendments need no new pin.
std::string rulesFrozenPart(const std::string& rules);

// Parses and checks every input (lakh.columns, lakh.join, lakh.scorer, lakh.fold), then checks the rules file's pinned
// part against `rulesPin` (lakh.rules), then computes the document. Throws EvidenceError on a refusal; its message names
// only the input, never a row's content.
mg::Json computeStatistics(const Inputs& in, const std::string& rulesPin = kRulesPinSha256);

// The committed bytes (FR-023) and the one-line stdout summary.
std::string render(const mg::Json& doc);
mg::Json summaryOf(const mg::Json& doc, const std::string& outSha256);

// True when `s` has the form YYYY-MM-DDTHH:MM:SSZ.
bool validUtc(const std::string& s);

}  // namespace mgevidence::lakhstats
