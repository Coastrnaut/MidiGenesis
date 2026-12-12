// mg_evidence command line (MG-906, Round 7 G1): the command table, option parsing, the mg.evidence.cli/1 envelope
// and the R6-061 exit table. Later features add commands to builtinCommands() (commands.cpp); the envelope, the exit
// table and the output rules below stay fixed (a change needs a new envelope schema version).
//
// Output rules: stdout is binary, LF only. Without --json a command prints its text (when it has one) or its result in
// the pretty form; an error prints "error: <message>" on stderr and nothing on stdout. With --json every outcome is one
// envelope in the pretty form: {"schema": "mg.evidence.cli/1", "command", "ok", "result" | "error": {code, message}}.
#pragma once

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/json.h"

#include <functional>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace mgevidence {

inline constexpr int kExitOk = 0;
inline constexpr int kExitInternal = 1;
inline constexpr int kExitUsage = 2;
inline constexpr int kExitIo = 3;
inline constexpr int kExitValidation = 5;
inline constexpr int kExitRefused = 7;
// MG-1023: each constant agrees with the canonical table (number and meaning; values and wording unchanged).
static_assert(mg::exitcode::agrees(kExitOk, "ok") && mg::exitcode::agrees(kExitInternal, "internal") &&
              mg::exitcode::agrees(kExitUsage, "usage") && mg::exitcode::agrees(kExitIo, "io") &&
              mg::exitcode::agrees(kExitValidation, "validation") && mg::exitcode::agrees(kExitRefused, "refused"));

inline constexpr const char* kEnvelopeSchema = "mg.evidence.cli/1";
inline constexpr const char* kToolVersion = "mg_evidence/1 (MG-906)";

// Thrown by a handler to end with an error envelope (exit code, code evidence.<class>.<detail>, message).
struct EvidenceError : std::runtime_error {
    EvidenceError(int exitCode, std::string errCode, const std::string& message)
        : std::runtime_error(message), exit(exitCode), code(std::move(errCode)) {}
    int exit;
    std::string code;
};

struct Args {
    std::vector<std::string> positional;
    std::map<std::string, std::string> values;            // --name VALUE or --name=VALUE
    std::map<std::string, std::vector<std::string>> lists;  // repeated list options, in order
    std::set<std::string> flags;                          // --name
    bool flag(const std::string& name) const { return flags.count(name) > 0; }
    std::optional<std::string> value(const std::string& name) const;
};

struct Outcome {
    int exit = kExitOk;
    mg::Json result;                  // the result object when exit == 0
    std::optional<std::string> text;  // printed instead of the pretty result when --json is absent
    static Outcome ok(mg::Json r) { return Outcome{kExitOk, std::move(r), std::nullopt}; }
};

struct Command {
    std::string name;      // one or two words: "canon", "registry check"
    std::string summary;   // one line for --help
    std::string schema;    // output schema id, e.g. mg.evidence.canon/1
    std::string usage;     // argument synopsis after the name
    std::set<std::string> valueOptions;  // options that take a value
    std::set<std::string> listOptions;   // options that may repeat (each takes a value)
    std::set<std::string> flagOptions;   // options without a value
    std::size_t minPositional = 0;
    std::size_t maxPositional = 0;
    std::function<Outcome(const Args&)> run;
    // MG-956: a raw command gets the words after its one-word name unparsed, before the --json strip and the general
    // secret-like check (it runs its own) and prints its own document; returns the exit code. `run` is then unused.
    std::function<int(const std::vector<std::string>& words, std::string& out, std::string& err)> raw;
};

std::vector<Command> builtinCommands();  // commands.cpp
int runCli(const std::vector<std::string>& argv, std::string& out, std::string& err);

}  // namespace mgevidence
