// Port of scripts/baseline_check.py (MG-839, R6-263): `baseline freeze|check|report` with the same messages, exit
// codes and files, plus `baseline evidence-paths` (the cited evidence of MG-001..MG-136, a helper for the CMake
// negative test driver). repo: the repository root (git runs there, Python's REPO); args after `baseline`.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace mgledger {

int cmdBaseline(const std::filesystem::path& repo, const std::vector<std::string>& args);

}  // namespace mgledger
