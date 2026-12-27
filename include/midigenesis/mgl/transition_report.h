#pragma once
// MG-1973 (contract specs/1973-mg-1973-mgl-plan-and-diagnostics-system-interact/contracts/transitions-cli.md): which
// section changes of a set of plans carry a transition. Information only: no pass rule, no score, no quality claim.
// Part of mg_core: no Qt, no network, reads nothing but the text it is given.
//
// Sections are taken in the order the plan writes them; a change is each pair of neighbouring sections. In a section a
// track plays its section override's ENGINE, else its own ENGINE, unless the override MUTEs it or the track's SECTIONS
// list leaves the section out. A change (A, B) carries a transition when some track plays an engine of the catalogue's
// `transition` category in A or in B (unknown engines are not transitions).
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::gen { class GeneratorRegistry; }

namespace mg::mgl {

inline constexpr const char* kTransitionReportSchema = "mg.transition_report/1";

struct TransitionChange {
    std::string from, to;
    std::vector<std::string> engines;  // transition engines playing in `from` or `to`, sorted, unique
};

struct TransitionEntry {
    std::string file;
    bool checked = false;              // false: the plan did not load or validate
    std::string code;                  // when not checked: the first error code
    int sections = 0;
    std::vector<TransitionChange> changes;
    bool none = false;                 // checked, at least one change, and no change carries a transition
};

TransitionEntry transitionEntry(const std::string& file, std::string_view source, const gen::GeneratorRegistry& registry);
// "<file>: no transition at any of its N section changes (information)", "<file>: N section changes, M with a
// transition", "<file>: not checked (<code>)"; then "songs S, with a transition W, without O, not checked X".
std::string transitionReportText(const std::vector<TransitionEntry>& entries);
Json transitionReportJson(const std::vector<TransitionEntry>& entries);

}  // namespace mg::mgl
