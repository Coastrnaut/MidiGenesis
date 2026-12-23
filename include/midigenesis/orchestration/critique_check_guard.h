#pragma once
// MG-747 (R6-159): critique check and commentary guard. Runs the MG-723 splitter and the MG-741 matcher over a critique
// text and a fact set and returns the statement map, the counts per label and an outcome (all_supported when no
// statement is contradicted or unsupported, else unsupported_present). Contradicted and unsupported statements are
// marked in a copy of the text, never removed; every other byte of the text stays as it was. The front ends (`studio
// critique check`, MCP evaluate.critique_support, the independent critic's commentary and diff) only serialise this.
// The construct is support of statements by measured facts, not faithfulness to model internals and not musical
// judgement. Deterministic, Qt-free, offline: it never contacts a provider.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/critique_check.h"
#include "midigenesis/orchestration/critique_check_match.h"
#include "midigenesis/orchestration/prompt_kit.h"

namespace mg::orch {

struct CriticReport;

inline constexpr const char* kCritiqueCheckSchema = "mg.critique.check/1";
// The rules that choose the fact and the label, named as `checker_version` in every new answer that holds labels. Raise it when
// a rule changes. 2 (MG-4291): the finding at the sentence's own bars; no finding there is not a contradiction by itself; a
// track without bars or a section is not checkable. An answer without a version was made by version 1.
inline constexpr int kCritiqueCheckerVersion = 2;

struct CritiqueCounts {
    std::size_t supported = 0, contradicted = 0, unsupported = 0, notCheckable = 0, total = 0;
};

struct CritiqueCheck {
    std::vector<CritiqueStatement> statements;
    std::vector<CritiqueMatch> matches;
    CritiqueCounts counts;
    std::string outcome;  // all_supported | unsupported_present
};

// Splits and matches (see matchCritique for how a place is compared). Without options.extraSectionNames the fact set's
// section names are passed to the splitter.
CritiqueCheck checkCritique(const std::string& text, const CritiqueFactSet& facts, const CritiqueSplitOptions& options = {});

// The text with " [contradicted: <reason>]" or " [unsupported: <reason>]" inserted right after each such statement.
std::string markCritique(const std::string& text, const CritiqueCheck& check);

// {schema, checker_version, outcome, counts, statements, matches, marked}: canonical (sorted keys), byte-stable for the same input.
Json critiqueCheckJson(const CritiqueCheck& check, const std::string& text);
Json critiqueCountsJson(const CritiqueCounts& counts);

// Facts of a score as the critique saw it: registered metric values (registry report, id "M-<metric>"), the score's
// sections (name = label upper-cased, spaces as '_', bars 1-based inclusive) and the critic's findings as located facts
// (id "F<n>" in finding order, the finding's bars and track, the section holding its first bar, value = the slice value).
CritiqueFactSet critiqueFactsFromScore(const Composition& score, const CriticReport& report);
// Canonical JSON of a fact set in the MG-701 per-song shape ({facts, sections}).
Json critiqueFactSetJson(const CritiqueFactSet& facts);

// Each accepted critic-diff change's `expected` text checked against the facts (one check per change; nothing applied).
std::vector<CritiqueCheck> checkCriticDiffClaims(const std::vector<CriticDiffChange>& changes, const CritiqueFactSet& facts);

// The guard result attached to a critic report.
struct CommentaryCheck {
    std::string state;  // checked | unchecked (empty: no commentary)
    CritiqueCheck check;
    std::string marked;
    std::string reason;  // why unchecked
};

}  // namespace mg::orch
