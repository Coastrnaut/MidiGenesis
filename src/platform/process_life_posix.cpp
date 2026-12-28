// MG-5242, macOS and Linux: see include/midigenesis/core/process_life.h.
#include "midigenesis/core/process_life.h"

#include <cerrno>
#include <limits>
#include <optional>

#include <signal.h>
#include <sys/types.h>
#if defined(__APPLE__)
#include <sys/proc.h>
#include <sys/sysctl.h>
#elif defined(__linux__)
#include <fstream>
#include <sstream>
#endif

namespace mg::platform {
namespace {

struct Seen {
    bool ended = false;     // it has ended and only waits to be collected
    std::string startTime;  // in the form of processStartTime
};

// What the system says about the process with this id; nullopt when it says nothing.
std::optional<Seen> look(pid_t pid) {
#if defined(__APPLE__)
    // Not proc_pidinfo: it answers neither for a process of another user nor for one that has ended.
    int name[] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, pid};
    struct kinfo_proc info {};
    std::size_t size = sizeof info;
    if (::sysctl(name, 4, &info, &size, nullptr, 0) != 0 || size != sizeof info) return std::nullopt;
    const auto& start = info.kp_proc.p_starttime;
    return Seen{info.kp_proc.p_stat == SZOMB, std::to_string(start.tv_sec) + "." + std::to_string(start.tv_usec)};
#elif defined(__linux__)
    std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
    std::string text;
    if (!in || !std::getline(in, text)) return std::nullopt;
    const auto close = text.rfind(')');  // the command name may hold spaces and parentheses
    if (close == std::string::npos) return std::nullopt;
    std::istringstream rest(text.substr(close + 1));
    std::string field;
    bool ended = false;
    for (int i = 3; i <= 22; ++i) {  // field 3 is the state, field 22 the start time
        if (!(rest >> field)) return std::nullopt;
        if (i == 3) ended = field == "Z" || field == "X" || field == "x";
    }
    return Seen{ended, field};
#else
    (void)pid;
    return std::nullopt;
#endif
}

#if defined(__linux__)
constexpr bool kStartTimeCountsFromBoot = true;
#else
constexpr bool kStartTimeCountsFromBoot = false;
#endif

}  // namespace

std::string currentBootId() {
    std::string id;
#if defined(__linux__)
    std::ifstream in("/proc/sys/kernel/random/boot_id");
    if (!in || !std::getline(in, id)) return {};
#endif
    return id;
}

ProcessLife recordedProcessLife(long long pid, const std::string& startTime, const std::string& bootId) {
    if (pid <= 0 || pid > std::numeric_limits<pid_t>::max()) return ProcessLife::gone;
    const auto id = static_cast<pid_t>(pid);
    const std::string boot = currentBootId();
    if (!boot.empty() && !bootId.empty() && boot != bootId) return ProcessLife::gone;  // the computer was started again since
    if (const auto seen = look(id)) {
        if (seen->ended) return ProcessLife::gone;
        if (startTime.empty()) return ProcessLife::unknown;
        if (seen->startTime != startTime) return ProcessLife::gone;
        return kStartTimeCountsFromBoot && (boot.empty() || bootId.empty()) ? ProcessLife::unknown : ProcessLife::alive;
    }
    // Signal 0 sends nothing. Only "no such process" proves that it is gone; "not allowed" means that one is there.
    return ::kill(id, 0) != 0 && errno == ESRCH ? ProcessLife::gone : ProcessLife::unknown;
}

}  // namespace mg::platform
