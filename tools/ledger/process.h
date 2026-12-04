// Starting git portably (MG-837, R6-261). C++20 has no process API; the C library's popen (MSVC: _popen) exists on
// every target platform and needs no operating-system header. This file holds the only platform branch of mg_ledger:
// the CRT function names and the argument quoting for the platform shell. stdin and stderr go through temporary files.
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

}  // namespace mgledger
