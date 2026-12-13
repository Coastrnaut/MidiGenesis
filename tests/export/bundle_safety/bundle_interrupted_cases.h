// MG-1041 amendment 001: cases of bundle_safety_check that stop a replace for real, in a child process.
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace bundle_interrupted {
// `<runner> bundle_safety_check --child STEP stop|wait PARENT`: replaces the bundle "song" in PARENT. At STEP ("before_moves",
// "between_moves" or "after_moves") "stop" ends the process at once with kStopCode and "wait" waits for a line on stdin.
int runChild(int argc, char** argv);
// Appends one outcome line per case to `got`. `runner` is this program's own path.
void runCases(const std::string& runner, const std::filesystem::path& root, std::vector<std::string>& got);
}  // namespace bundle_interrupted
