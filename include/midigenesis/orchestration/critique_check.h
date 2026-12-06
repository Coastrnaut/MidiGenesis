#pragma once
// MG-723 (R6-158): deterministic, rule-based critique statement splitter. Cuts critique text into atomic statements
// (sentences, and clauses that carry their own claim) and records for each its number and written precision, the
// registry metric (id or frozen alias) or the unrecognised phrase, the locator, the direction, hedges, cited fact ids
// and whether it is checkable. It never labels support (that is the MG-741 matcher). Qt-free, offline, no randomness.
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace mg::orch {

struct CritiqueLocator {
    std::optional<std::pair<int, int>> bars;  // first and last bar (inclusive), "bar 5" -> (5, 5)
    std::string section;                      // normalised section id (VERSE_2, OUTRO); empty when none
    std::string ordinalSection;               // the same id when it came from an ordinal phrase ("the second verse")
    std::string track;                        // name after "track"
    std::string note;                         // note id n<digits>
    bool empty() const { return !bars && section.empty() && track.empty() && note.empty(); }
};

struct CritiqueStatement {
    std::size_t index = 0;
    std::string text;
    std::size_t begin = 0;  // byte offsets of `text` in the input
    std::size_t end = 0;
    std::optional<double> number;  // percents as fractions
    std::string numberText;
    std::optional<double> precision;  // half a unit of the last written decimal (/100 for percents)
    bool percent = false;
    std::string metric;        // registry id, or empty
    std::string metricPhrase;  // the unrecognised metric phrase when no id or alias matched
    std::vector<std::string> otherMetrics;  // further metrics named in the text, in order of position
    CritiqueLocator locator;
    std::string direction;  // above | below | rises | falls | empty
    bool hedge = false;
    std::vector<std::string> factIds;  // sorted, unique (F1..Fn)
    bool checkable = true;
    std::string reason;  // taste | advice | listening | language | no_claim | empty
};

struct CritiqueSplitOptions {
    // Section words recognised after "in the [ordinal]" besides the built-in list (e.g. the song's section names,
    // VERSE_2 -> "verse").
    std::vector<std::string> extraSectionNames;
};

std::vector<CritiqueStatement> splitCritique(const std::string& text, const CritiqueSplitOptions& options = {});

// Canonical JSON (schema mg.critique.statement/1 per statement, sorted keys): byte-stable for the same input.
std::string critiqueStatementsJson(const std::vector<CritiqueStatement>& statements);

// Frozen copy of the MG-701 template list's alias table (registry id -> alias); a test checks it equals
// scripts/experiments/critique_templates.json.
const std::vector<std::pair<std::string, std::string>>& critiqueMetricAliases();

}  // namespace mg::orch
