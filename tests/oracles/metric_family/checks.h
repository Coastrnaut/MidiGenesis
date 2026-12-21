// Plan and check commands of the independent metric-family oracle (MG-843, R6-267). Standard C++20 only.
#pragma once

#include <string>
#include <vector>

namespace oracle {

// Writes <work>/pcm/*.wav, <work>/fixtures.txt and <work>/plan.txt (the product steps the CMake driver runs).
int runPlan(const std::string& workDir, const std::vector<std::string>& fixtures);
// Recomputes and compares; prints defect lines and the summary line. 0 = no mismatch, 1 = mismatches.
int runCheck(const std::string& workDir, const std::vector<std::string>& options);
// MG-1926: reads the `song` object of one planted song file and prints every symbolic family value as
// "<id>\t<value>" ("unknown" when not computable), then compares the file's `expect` entries (values worked out by
// hand) and prints "hand-checked planted value: k/N". Returns 0 when every entry matches, 1 otherwise.
int runHand(const std::string& songFile);

}  // namespace oracle
