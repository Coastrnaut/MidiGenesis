// Plan and check commands of the independent metric-family oracle (MG-843, R6-267). Standard C++20 only.
#pragma once

#include <string>
#include <vector>

namespace oracle {

// Writes <work>/pcm/*.wav, <work>/fixtures.txt and <work>/plan.txt (the product steps the CMake driver runs).
int runPlan(const std::string& workDir, const std::vector<std::string>& fixtures);
// Recomputes and compares; prints defect lines and the summary line. 0 = no mismatch, 1 = mismatches.
int runCheck(const std::string& workDir, const std::vector<std::string>& options);

}  // namespace oracle
