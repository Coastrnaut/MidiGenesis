// Command dispatch for the MG-839 (R6-263) commands: evidence, owner-review, baseline, ci-evidence. Kept apart from
// main.cpp so parallel mg_ledger features touch main.cpp by one line.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace mgledger {

// Returns true when cmd is one of this file's commands; rc then holds the exit code.
bool dispatchReportCommand(const std::string& cmd, const std::vector<std::string>& args,
                           const std::optional<std::filesystem::path>& root, int& rc);

}  // namespace mgledger
