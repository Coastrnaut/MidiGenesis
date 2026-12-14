// MG-971 (the platform plan HB): start a command that pauses itself at a test kill point, wait for its pause file and kill its
// whole process tree there (the converted kill-and-resume journal tests). The child runs in an HA Session: on Windows
// in a job object, so the kill ends the orchestrator and every runner, analysis and CLI child at once (what
// `taskkill /F /T` did for the old harness); on POSIX in its own process group, killed with SIGKILL. No helper process
// is started for the kill, so the old 3-try retry of a taskkill start failure (chore C8) has nothing left to retry;
// the wait for the pause point stays 300 s. Product-free.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace hb {

struct KillResult {
    std::optional<std::string> label;  // the label of the PAUSED line, nullopt when the run ended before the point
    bool started = false;
    bool killed = false;  // the tree ended (killed, or it had already exited)
    std::string error;    // "pid <n> still alive" or a start failure
};

// Runs `command` (program then arguments) in cwd with output discarded; polls `pauseFile` every 50 ms for a line
// starting with "PAUSED " (its label is the text after the second space) until it appears, the child exits or
// `waitSeconds` pass; then kills the tree.
KillResult startPausedAndKill(const std::vector<std::string>& command, const std::filesystem::path& cwd,
                              const std::filesystem::path& pauseFile, double waitSeconds = 300.0);

}  // namespace hb
