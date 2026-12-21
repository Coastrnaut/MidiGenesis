#pragma once
// MG-2128 engine rule report (contract: specs/2128-mg-2128-generation-engines-system-present-part-3/contracts/
// engine-rules.md). Every engine lists its rules, each labelled hard or soft and guaranteed or not, and each render (one
// registry run on one input) reports, rule by rule, how many notes were checked, how many broke the rule and the rate.
// Guaranteed rules are the registry's own post-processing (span, duration, velocity, octave-folded register for pitched
// roles with a register of at least 11 semitones); they are measured like every other rule, never assumed. Read-only over
// notes: engine outputs and catalogue fingerprints are unchanged. Qt-free, deterministic.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/random.h"
#include "midigenesis/core/result.h"
#include "midigenesis/generators/math.h"

namespace mg::gen {

enum class RuleLevel { Hard, Soft };
std::string ruleLevelName(RuleLevel l);  // "hard", "soft"

struct EngineRule {
    std::string id;           // span | positive_duration | velocity_range | register | scale | strong_beat_chord_tone | no_unison_overlap
    std::string description;
    RuleLevel level = RuleLevel::Hard;
    bool levelSet = true;     // false only in planted reports (an unlabelled rule)
    bool guaranteed = false;
};

struct RuleMeasure {
    EngineRule rule;
    std::size_t checked = 0;
    std::size_t violations = 0;
    double rate = 0.0;        // violations / checked, 0 when checked == 0
    bool measured = false;
};

struct RuleReport {
    std::string engine;
    std::size_t notes = 0;
    std::vector<RuleMeasure> measures;  // one per listed rule, in list order
};

// Pitched: the input's role is neither Drums nor Percussion.
bool isPitchedRole(TrackRole r);
// The rules of `info` for input `in`, in the order above (register, scale and strong_beat_chord_tone omitted for drums
// and percussion; register guaranteed iff pitched and in.high - in.low >= 11).
std::vector<EngineRule> engineRules(const StrategyInfo& info, const StrategyInput& in);
// Measures every rule of engineRules(info, in) on `notes`.
RuleReport measureRules(const StrategyInfo& info, const StrategyInput& in, const std::vector<Note>& notes);
// Runs `id` through reg.run(id, in, stream) and measures the render; registry refusals are returned unchanged.
Result<RuleReport> renderRuleReport(const GeneratorRegistry& reg, const std::string& id, const StrategyInput& in, const RandomStream& stream);
// rules.no_rules, rules.unlabelled (empty id or no level), rules.unmeasured (a rule without its own measurement),
// rules.bad_rate (rate differs from violations / checked).
Status validateRuleReport(const RuleReport& report);
// One line per rule: "<id> <hard|soft> <guaranteed|not guaranteed> <violations>/<checked> (<rate %.3f>)".
std::string formatRuleReport(const RuleReport& report);

}  // namespace mg::gen
