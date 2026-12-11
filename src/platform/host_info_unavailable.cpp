// Platform seam, host and process measurements where the platform has no implementation yet (chore C47a): POSIX
// targets other than Linux, today macOS. Every function answers "not available" (the callers report that), so the
// test tools still build and run. A macOS file (host_statistics for the processor load, task_info for the memory
// counters, sysctl machdep.cpu.brand_string, proc_listpids + proc_name) replaces this one behind the same signatures.
#include "midigenesis/core/platform.h"

namespace mg::platform {

std::optional<double> hostCpuLoad(std::chrono::milliseconds) {
    return std::nullopt;
}

ProcessMemory processMemory() {
    ProcessMemory m;
    m.source = "unavailable";
    return m;
}

std::optional<std::string> cpuBrand() {
    return std::nullopt;
}

std::vector<std::string> otherProcessExeNames() {
    return {};
}


// MG-1151: no start-time source on this target; every process reads as not readable (stop then refuses to act).
std::optional<std::string> processStartTime(long long) {
    return std::nullopt;
}

}  // namespace mg::platform
