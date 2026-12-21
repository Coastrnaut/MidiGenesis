#pragma once
// MG-2708: what is wrong with a plan, as typed counterexamples, and what a repair must leave as it is.
// Contract: specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen/contracts/commands.md.
// Statements are found in the words of the text, so a plan that does not parse has them too. Part of mg_core: no Qt, no I/O.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

inline constexpr const char* kCounterexamplesSchema = "mg.mgl.counterexamples/1";
inline constexpr std::size_t kMaxCounterexamples = 20;  // of each kind, hard and soft

// One statement outside every block. `name` is its first word and the name after it ("TRACK BASS"), or the first word alone.
struct PlanStatement {
    std::string name;
    std::string text;  // from its first word to its last, without the space around it
    int firstLine = 0, lastLine = 0;
    std::size_t start = 0, end = 0;  // bytes in the plan
};
// In plan order; none for a plan in JSON form.
std::vector<PlanStatement> planStatements(std::string_view plan);

struct PlanCounterexample {
    std::string type;  // the stage of the code in the diagnostic registry, "lint", or "rule" for a rule of the planner
    bool hard = true;  // an error; warnings and advice are soft
    std::string code;
    int line = 0, column = 0;  // 0 = not known
    std::string statement;     // empty = not known
    std::string found;
    std::string required;
};

struct PlanCounterexamples {
    std::vector<PlanCounterexample> list;  // hard ones first, each kind in the order given
    std::size_t hardLeftOut = 0, softLeftOut = 0;
    std::vector<std::string> keep;     // statements without a hard counterexample
    bool keepChecked = false;          // false: the plan does not load, so nobody has checked these statements
};

std::string counterexampleType(const std::string& code);
PlanCounterexample counterexampleOf(const Diagnostic& d);  // hard for an error, soft for a warning
// Fills the statement of each entry and the keep list from `plan`; keeps the first kMaxCounterexamples of each kind.
PlanCounterexamples counterexampleSet(std::string_view plan, const std::vector<PlanCounterexample>& all);
// Every error and warning of mgl::checkPlan and, when the plan loads, of the lint. Notes are left out.
PlanCounterexamples planCounterexamples(std::string_view plan);

// The names of `set.keep` whose text differs in `repaired` or is not there any more.
std::vector<std::string> changedKeptStatements(const PlanCounterexamples& set, std::string_view plan, std::string_view repaired);

std::string counterexamplesText(const PlanCounterexamples& set);
Json counterexamplesJson(const PlanCounterexamples& set);

}  // namespace mg::mgl
