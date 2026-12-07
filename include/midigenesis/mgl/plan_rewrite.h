#pragma once
// MG-918 (Round 7 G3): text rewrites of an MGL plan for `studio mgl ablate` (the E02 ablations) and `studio plan set`
// (the E03 parameter edits). They work on the plan text exactly as scripts/experiments/e02/analysis.py and
// e03/analysis.py did (statements, clauses and the same patterns), never through the compiler, so a plan that does not
// compile is still rewritten. Patterns are matched on ASCII whitespace and word characters. Qt-free; contract
// specs/918-mg-918-studio-mgl-ablate/contracts/plan-rewrite-cli.md.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::mgl::rewrite {

// Python str.splitlines() on UTF-8 text (\n, \r, \r\n, \v, \f, \x1c-\x1e, U+0085, U+2028, U+2029).
std::vector<std::string> splitLines(const std::string& text);
// e02 statements(): comments (//) and blank lines dropped, lines joined with one space until braces balance.
std::vector<std::string> statements(const std::string& text);

// e02 sections(): the plan's SECTION statements in order, with their bar counts, TYPE (the name when absent), ENERGY
// (0.5 when absent) and the 0-based start bar (sum of the bars before).
struct PlanSection {
    std::string name, type;
    long long bars = 0, start = 0;
    double energy = 0.5;
};
Result<std::vector<PlanSection>> planSections(const std::string& text);

enum class AblateKind { Full, Flat, Looped, NoTheme, NoRegister };
std::optional<AblateKind> ablateKindFromName(const std::string& name);  // full, flat, looped, no-theme, no-register
const char* ablateKindName(AblateKind k);

struct Ablation {
    bool ablated = false;  // false: the rewrite left the statements unchanged (e02 "not_ablatable"); never for full
    int sectionsBefore = 0;
    int sectionsAfter = 0;
    std::string text;  // the rewritten plan: statements joined by "\n" plus a final "\n" (also when not ablated)
};
// Errors: mgl.ablate.energy (an ENERGY value that is not a number), mgl.ablate.zero_bars (looped over a 0-bar section).
Result<Ablation> ablate(const std::string& text, AblateKind kind);

enum class PlanParam { Density, Energy, Tension, Velocity, Swing };
std::optional<PlanParam> planParamFromName(const std::string& name);
const char* planParamName(PlanParam p);
// Python f"{v:g}".
std::string formatG(double v);

struct PlanSetOptions {
    PlanParam param = PlanParam::Density;
    double value = 0.0;
    std::optional<double> energy;    // the E03 interaction arm's second factor (ENERGY on every SECTION line)
    std::optional<std::string> section;  // only SECTION lines of this name are edited (absent: every SECTION line, as E03)
    bool probe = false;              // add the E03 probe track (swing always; velocity when no drums track exists)
};
struct PlanChange {
    int line = 0;  // 1-based
    std::string before, after;
};
struct PlanSet {
    std::string text;
    std::vector<PlanChange> changed;
    std::string probeTrack;  // E03_SWING, E03_DRUMS or empty
};
PlanSet planSet(const std::string& text, const PlanSetOptions& o);

}  // namespace mg::mgl::rewrite
