// Starting git and other programs (MG-837, R6-261). C++20 has no process API; since MG-987 both functions go through
// the platform seam's program runner (mg::platform::runCommand in include/midigenesis/core/platform.h, library
// mg_platform), which owns the C runtime pipe, the argument quoting for the platform shell and the temporary files for
// stdin and stderr. mg_ledger itself has no platform branch.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

struct ProcessResult {
    int rc = -1;          // exit code; -1 when the program could not be run or an argument cannot be quoted safely
    std::string out;      // raw stdout bytes
};

// git -C <root> <args...>; stdin text optional. stderr is discarded (Python captured it and never used it).
ProcessResult runGit(const std::filesystem::path& root, const std::vector<std::string>& args,
                     const std::optional<std::string>& stdinText = std::nullopt);

struct ProgramResult {
    int rc = -1;          // exit code; -1 when the program could not be run or an argument cannot be quoted safely
    std::string out;      // raw stdout bytes
    std::string err;      // raw stderr bytes (through a temporary file)
};

// Runs `program args...` with the working directory `cwd` (MG-840, R6-264: bind starts the Spec Kit scripts), stdin
// text optional (otherwise inherited). Arguments are UTF-8; on Windows the command goes through the wide CRT pipe so
// non-ASCII arguments reach the child unchanged. The process working directory is switched for the call and restored
// (mg_ledger is single-threaded).
ProgramResult runProgram(const std::string& program, const std::vector<std::string>& args,
                         const std::filesystem::path& cwd,
                         const std::optional<std::string>& stdinText = std::nullopt);

}  // namespace mgledger
