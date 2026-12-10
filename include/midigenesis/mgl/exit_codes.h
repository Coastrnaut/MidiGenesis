#pragma once
// MGL command-line exit codes (MG-161). Contract: specs/161-mg-161-mgl-cli/contracts/cli.md and mgl-ast-v1.md §9.10.
// Classifies MGL diagnostics into the existing CLI exit-code convention so that every front end (CLI, tests, tools)
// agrees on what a failure means. Part of mg_core: no Qt, no I/O.
#include <string>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/mgl/diagnostic.h"

namespace mg::mgl {

enum class CliExit : int { Ok = 0, Usage = 2, Io = 3, Parse = 4, Validation = 5, Generation = 6 };
// MG-1023: every value agrees with the canonical table (Generation is the canonical `export`).
static_assert(mg::exitcode::agrees(static_cast<int>(CliExit::Ok), "ok") &&
              mg::exitcode::agrees(static_cast<int>(CliExit::Usage), "usage") &&
              mg::exitcode::agrees(static_cast<int>(CliExit::Io), "io") &&
              mg::exitcode::agrees(static_cast<int>(CliExit::Parse), "parse") &&
              mg::exitcode::agrees(static_cast<int>(CliExit::Validation), "validation") &&
              mg::exitcode::agrees(static_cast<int>(CliExit::Generation), "generation"));

// Exit class of one error code: Parse (mgl.lex/parse/schema/migrate, mgl.tx.schema, mgl.decompile.midi), Generation
// (mgl.compile.engine_failed/invalid_score/too_large, mgl.fmt.unrepresentable), otherwise Validation.
CliExit exitClassOf(const std::string& code);
// Highest exit class over the error diagnostics; Ok when there are none.
CliExit cliExitCode(const std::vector<Diagnostic>& diagnostics);

}  // namespace mg::mgl
