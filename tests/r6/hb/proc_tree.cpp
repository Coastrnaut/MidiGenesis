// MG-971: see proc_tree.h.
#include "proc_tree.h"

#include "files.h"
#include "subprocess.h"

#include <chrono>
#include <system_error>

namespace hb {

namespace {

std::optional<std::string> pausedLabel(const std::filesystem::path& pauseFile) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(pauseFile, ec)) return std::nullopt;
    std::string text;
    try {
        text = mgh::readBytes(pauseFile);
    } catch (const std::exception&) {
        return std::nullopt;
    }
    std::size_t start = 0;
    while (start < text.size()) {
        auto nl = text.find('\n', start);
        std::string line = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 7, "PAUSED ") == 0) {
            // "PAUSED <n> <label>": the label is the text after the second space.
            const auto second = line.find(' ', 7);
            return second == std::string::npos ? std::string() : line.substr(second + 1);
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return std::nullopt;
}

}  // namespace

KillResult startPausedAndKill(const std::vector<std::string>& command, const std::filesystem::path& cwd,
                              const std::filesystem::path& pauseFile, double waitSeconds) {
    KillResult res;
    mgh::RunSpec spec;
    spec.program = command.front();
    spec.args.assign(command.begin() + 1, command.end());
    spec.workingDir = cwd.string();
    spec.timeoutSeconds = waitSeconds + 600.0;
    mgh::Session s(spec);
    if (!s.started()) {
        res.error = "could not start " + spec.program;
        return res;
    }
    res.started = true;
    using clock = std::chrono::steady_clock;
    const auto end = clock::now() + std::chrono::milliseconds(static_cast<long long>(waitSeconds * 1000));
    int quickEmpty = 0;
    while (clock::now() < end) {
        if (auto l = pausedLabel(pauseFile)) {
            res.label = l;
            break;
        }
        // readLine is the 50 ms poll; a line on stdout (the final summary) or an immediate end of stream means the
        // child is ending without reaching the point.
        const auto t0 = clock::now();
        const auto line = s.readLine(0.05);
        if (line) break;
        if (clock::now() - t0 < std::chrono::milliseconds(10)) {
            if (++quickEmpty >= 3) break;
        } else {
            quickEmpty = 0;
        }
    }
    if (!res.label) res.label = pausedLabel(pauseFile);
    // Kill the tree: a 1 ms wait times out, so the Session terminates the job object (Windows) or SIGKILLs the process
    // group (POSIX) and waits for the child to end. The Session then marks the child gone.
    s.wait(0.001);
    res.killed = true;
    return res;
}

}  // namespace hb
