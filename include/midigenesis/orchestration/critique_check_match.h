#pragma once
// MG-741 (R6-210): critique fact matcher and support labeller. Maps each statement of the MG-723 splitter to a
// measured fact (metric, located or direction fact) and labels it supported, contradicted (number outside its stated
// precision, wrong direction, wrong locator), unsupported (unknown metric, no matching fact) or not_checkable. The
// construct is support of atomic statements by measured facts, not faithfulness to model internals and not musical
// judgement. Deterministic, Qt-free, offline; never guesses an alias.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/critique_check.h"

namespace mg::orch {

struct CritiqueFact {
    std::string id;
    std::string kind;  // metric | located | direction
    std::string metric;
    std::string section;    // located facts
    std::string direction;  // direction facts: above | below
    double value = 0.0;
    double median = 0.0;  // direction facts
};

struct CritiqueSection {
    std::string id;
    std::string name;
    int startBar = 0;  // inclusive
    int endBar = 0;    // inclusive
};

struct CritiqueFactSet {
    std::vector<CritiqueFact> facts;
    std::vector<CritiqueFact> postFacts;  // post-change metric facts, for advice that states an expected value
    std::vector<CritiqueSection> sections;
};

struct CritiqueMatch {
    std::size_t statement = 0;
    std::string label;   // supported | contradicted | unsupported | not_checkable
    std::string reason;  // number | locator | direction | no_fact | unknown_metric | no_claim |
                         // prediction_without_post_facts | the splitter's not-checkable reason; empty when supported
    std::string factId;
    std::optional<double> stated;
    std::optional<double> measured;
    std::string locator;  // as the statement named it (section id or "bars a-b")
};

std::vector<CritiqueMatch> matchCritique(const std::vector<CritiqueStatement>& statements, const CritiqueFactSet& facts);

// Canonical JSON (mg.critique.match/1 per statement, sorted keys): byte-stable for the same input.
std::string critiqueMatchesJson(const std::vector<CritiqueMatch>& matches);

// One song entry of the MG-701 facts.json shape ({facts: [...], sections: [...]}).
CritiqueFactSet critiqueFactSetFromJson(const mg::Json& song);

}  // namespace mg::orch
