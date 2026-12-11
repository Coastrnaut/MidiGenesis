// Platform seam, host and process measurements on macOS (chore C47a seams, MAC-RUN-007, docs/lab/macos.md).
// Compiled only when the target is Apple (src/CMakeLists.txt); Linux has host_info_linux.cpp, other POSIX targets
// host_info_unavailable.cpp. Used by the test tools and benches only; product output never reads these numbers.
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <thread>

#include <libproc.h>
#include <mach/mach.h>
#include <sys/sysctl.h>
#include <unistd.h>

namespace mg::platform {

namespace {

struct CpuTicks {
    unsigned long long idle = 0;
    unsigned long long total = 0;
};

// Processor ticks of all processors since boot (host_statistics HOST_CPU_LOAD_INFO: user, system, idle, nice).
std::optional<CpuTicks> readCpuTicks() {
    host_cpu_load_info_data_t info{};
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    const mach_port_t host = mach_host_self();
    const kern_return_t kr = host_statistics(host, HOST_CPU_LOAD_INFO, reinterpret_cast<host_info_t>(&info), &count);
    mach_port_deallocate(mach_task_self(), host);
    if (kr != KERN_SUCCESS) return std::nullopt;
    CpuTicks t;
    t.idle = info.cpu_ticks[CPU_STATE_IDLE];
    for (int s = 0; s < CPU_STATE_MAX; ++s) t.total += info.cpu_ticks[s];
    return t;
}

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trimSpaces(std::string s) {
    s.erase(0, s.find_first_not_of(" \t"));
    s.erase(s.find_last_not_of(" \t") + 1);
    return s;
}

}  // namespace

std::optional<double> hostCpuLoad(std::chrono::milliseconds window) {
    const auto a = readCpuTicks();
    if (!a) return std::nullopt;
    std::this_thread::sleep_for(window);
    const auto b = readCpuTicks();
    if (!b || b->total <= a->total) return std::nullopt;
    const double idle = double(b->idle - a->idle);
    const double total = double(b->total - a->total);
    return std::clamp(1.0 - idle / total, 0.0, 1.0);
}

// task_info TASK_VM_INFO: phys_footprint is the memory charged to this process (private and dirty, what Activity
// Monitor shows as Memory), the closest counterpart of Windows PrivateUsage and Linux RssAnon; resident_size and
// resident_size_peak are the resident set. The footprint peak needs revision 2 of the structure (macOS 10.15+); with an
// older answer the current footprint stands in for it.
ProcessMemory processMemory() {
    ProcessMemory m;
    task_vm_info_data_t vm{};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&vm), &count) != KERN_SUCCESS ||
        count < TASK_VM_INFO_REV1_COUNT) {
        m.source = "task_info failed";
        return m;
    }
    m.privateBytes = static_cast<std::int64_t>(vm.phys_footprint);
    m.workingSet = static_cast<std::int64_t>(vm.resident_size);
    m.peakWorkingSet = static_cast<std::int64_t>(vm.resident_size_peak);
    m.peakPrivateBytes = count >= TASK_VM_INFO_REV2_COUNT && vm.ledger_phys_footprint_peak > 0
                             ? static_cast<std::int64_t>(vm.ledger_phys_footprint_peak)
                             : m.privateBytes;
    m.peakWorkingSet = std::max(m.peakWorkingSet, m.workingSet);
    m.peakPrivateBytes = std::max(m.peakPrivateBytes, m.privateBytes);
    m.source = "task_info";
    m.ok = true;
    return m;
}

std::optional<std::string> cpuBrand() {
    char buf[256] = {};
    size_t len = sizeof(buf);
    if (sysctlbyname("machdep.cpu.brand_string", buf, &len, nullptr, 0) != 0) return std::nullopt;
    std::string s = trimSpaces(std::string(buf, ::strnlen(buf, sizeof(buf))));
    if (s.empty()) return std::nullopt;
    return s;
}

std::vector<std::string> otherProcessExeNames() {
    // proc_pidpath names the full executable file; proc_name (cut at 2*MAXCOMLEN) is the fallback. Processes of other
    // users answer neither and are left out, as on Linux.
    std::vector<std::string> names;
    const int bytes = proc_listallpids(nullptr, 0);
    if (bytes <= 0) return names;
    std::vector<pid_t> pids(static_cast<size_t>(bytes) + 64);
    const int n = proc_listallpids(pids.data(), static_cast<int>(pids.size() * sizeof(pid_t)));
    const pid_t self = ::getpid();
    for (int i = 0; i < n; ++i) {
        const pid_t pid = pids[static_cast<size_t>(i)];
        if (pid <= 0 || pid == self) continue;
        std::string name;
        char path[PROC_PIDPATHINFO_MAXSIZE] = {};
        if (proc_pidpath(pid, path, sizeof(path)) > 0) {
            name = path;
            const size_t slash = name.find_last_of('/');
            if (slash != std::string::npos) name.erase(0, slash + 1);
        } else {
            char comm[2 * MAXCOMLEN + 1] = {};
            if (proc_name(pid, comm, sizeof(comm)) > 0) name = comm;
        }
        if (!name.empty()) names.push_back(lower(name));
    }
    return names;
}


// MG-1151: start time of a live process from proc_pidinfo PROC_PIDTBSDINFO (seconds and microseconds).
std::optional<std::string> processStartTime(long long pid) {
    if (pid <= 0) return std::nullopt;
    struct proc_bsdinfo info {};
    if (proc_pidinfo(static_cast<int>(pid), PROC_PIDTBSDINFO, 0, &info, sizeof info) != static_cast<int>(sizeof info))
        return std::nullopt;
    constexpr unsigned kZombie = 5;  // SZOMB in <sys/proc.h>
    if (info.pbi_status == kZombie) return std::nullopt;
    return std::to_string(info.pbi_start_tvsec) + "." + std::to_string(info.pbi_start_tvusec);
}

}  // namespace mg::platform
