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
    // MG-4291, located facts: the bars the value was measured over (from 1, both included) and the track of a track finding.
    // firstBar 0: the fact has no bars and is judged by its section. Last, so that a list of values may leave them out.
    std::string track{};
    int firstBar = 0;
    int lastBar = 0;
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
    std::string reason;  // number | locator | direction | no_fact | no_finding_at_place | unknown_metric |
                         // no_claim | prediction_without_post_facts | track_without_place | the splitter's not-checkable reason;
                         // empty when supported
    std::string factId;
    std::optional<double> stated;
    std::optional<double> measured;
    std::string locator;  // as the statement named it (section id or "bars a-b")
};

// A sentence with a place is compared with the located facts of its metric at that place: the same first and last bar; for a
// section name, all bars inside a section of that name; the same track, when the sentence names a track that a fact has. It
// is supported when its number fits one of them. A fact without bars is judged by its section. With no fact at the place, a
// number that a fact elsewhere has is contradicted (locator) and any other number is unsupported (no_finding_at_place), as is
// a number in a section the song does not have (MG-4291).
// A sentence with the word "track" and no bars or section is not checkable (track_without_place): nothing says whether it means
// the song or one finding of that track, so it is not compared with the value of the whole song.
std::vector<CritiqueMatch> matchCritique(const std::vector<CritiqueStatement>& statements, const CritiqueFactSet& facts);

// Canonical JSON (mg.critique.match/1 per statement, sorted keys): byte-stable for the same input.
std::string critiqueMatchesJson(const std::vector<CritiqueMatch>& matches);

// One song entry of the MG-701 facts.json shape ({facts: [...], sections: [...]}); a located fact may hold first_bar,
// last_bar and track.
CritiqueFactSet critiqueFactSetFromJson(const mg::Json& song);

}  // namespace mg::orch
