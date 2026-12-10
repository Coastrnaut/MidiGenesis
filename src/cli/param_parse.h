// MG-653 (R6-015): one shared numeric parameter parser for the legacy `midigenesis` commands. Values are parsed
// completely (no silent truncation of trailing text), fractional values where only whole numbers act are rounded down
// with a warning and recorded (or refused under --strict), and the record can be written as midigenesis.param_record.
// Qt-free; compiled only into the `midigenesis` executable, which links only mg_core.
#pragma once

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/math.h"

namespace mg::cli {

// Exit codes of the existing CLI table (src/cli/main.cpp header): no new code is introduced.
constexpr int kExitUsage = 2;
constexpr int kExitIo = 3;
constexpr int kExitValidation = 5;
// MG-1023: each constant agrees with the canonical table (number and meaning).
static_assert(mg::exitcode::agrees(kExitUsage, "usage") && mg::exitcode::agrees(kExitIo, "io") &&
              mg::exitcode::agrees(kExitValidation, "validation"));

// A complete finite decimal number (optional sign, digits, fraction, exponent); nothing before or after it.
std::optional<double> parseNumber(const std::string& text);

struct ParamItem { std::string name, text; double value = 0.0; };
struct ParseFailure { int exitCode = kExitUsage; std::string message; };

// "K=V[,K=V]": every item needs a non-empty name, a complete number and a name not given before.
std::variant<std::vector<ParamItem>, ParseFailure> parseParamItems(const std::string& list);

struct ParamEntry {
    std::string kind;           // param | option
    std::string name;
    std::string requestedText;
    double requested = 0.0;
    double effective = 0.0;
    std::string action;         // as_given | default | rounded | no_effect
    std::string code;           // cli.param_rounded | cli.option_rounded | cli.param_no_effect | ""
};

struct ParamRecord {
    std::string strategy;
    int strategyVersion = 0;
    unsigned long long seed = 0;
    bool strict = false;
    std::string fingerprint;
    std::vector<ParamEntry> entries;
    Json toJson() const;        // schema midigenesis.param_record, version 1; no paths, no timestamps
};

// Shortest text for a number as the CLI prints it (2.5, 2, 0.70001).
std::string numberText(double v);

// Resolves one strategy parameter: the requested value must lie in [min, max] (registry.param_range, exit 5); a
// fractional value for an integer or round-down parameter is rounded down with warning cli.param_rounded, or refused
// with exit 5 under strict. On success returns the entry (action as_given or rounded) and prints any warning.
std::variant<ParamEntry, ParseFailure> resolveParam(const gen::ParamSpec& spec, const ParamItem& item, bool strict);

// Whole-number option (--seed, --bars, --start-bar): malformed -> exit 2; fractional -> rounded down with warning
// cli.option_rounded (exit 5 under strict). Appends the entry to `record` when given.
std::variant<long long, ParseFailure> wholeOption(const std::string& option, const std::string& text, bool strict,
                                                  std::vector<ParamEntry>* record);

// Prints `warning: [code] message` on standard error.
void warn(const std::string& code, const std::string& message);

}  // namespace mg::cli
