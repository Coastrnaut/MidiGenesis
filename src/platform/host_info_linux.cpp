// Platform seam, host and process measurements on Linux (chore C47a, Round 7 L5c). Compiled only when the target is
// Linux (src/CMakeLists.txt); other POSIX targets use host_info_unavailable.cpp until they get their own file (macOS:
// host_statistics, task_info, sysctl, proc_listpids). Used by the test tools and benches only; product output never
// reads these numbers.
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#include <unistd.h>

#if defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#define MG_HOST_INFO_CPUID 1
#else
#define MG_HOST_INFO_CPUID 0
#endif

namespace mg::platform {

namespace {

struct CpuTicks {
    unsigned long long idle = 0;
    unsigned long long total = 0;
};

// The aggregate "cpu" line of /proc/stat: user nice system idle iowait irq softirq steal (guest time is already in
// user and nice, so it is not added again).
std::optional<CpuTicks> readCpuTicks() {
    std::ifstream in("/proc/stat");
    std::string label;
    if (!(in >> label) || label != "cpu") return std::nullopt;
    std::array<unsigned long long, 8> v{};
    for (auto& x : v)
        if (!(in >> x)) return std::nullopt;
    CpuTicks t;
    t.idle = v[3] + v[4];
    for (auto x : v) t.total += x;
    return t;
}

// A "Name:   <n> kB" line of /proc/self/status, in bytes; -1 when absent.
std::int64_t statusKiB(const std::string& text, const char* key) {
    const std::string k = std::string("\n") + key + ":";
    const size_t at = ("\n" + text).find(k);
    if (at == std::string::npos) return -1;
    std::istringstream line(text.substr(at + k.size() - 1));
    std::int64_t kib = -1;
    if (!(line >> kib)) return -1;
    return kib * 1024;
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

ProcessMemory processMemory() {
    ProcessMemory m;
    std::ifstream in("/proc/self/status");
    std::stringstream ss;
    ss << in.rdbuf();
    const std::string text = ss.str();
    const std::int64_t priv = statusKiB(text, "RssAnon");
    const std::int64_t rss = statusKiB(text, "VmRSS");
    const std::int64_t hwm = statusKiB(text, "VmHWM");
    const std::int64_t peak = statusKiB(text, "VmPeak");
    if (priv < 0 || rss < 0 || hwm < 0 || peak < 0) {
        m.source = "procfs failed";
        return m;
    }
    m.privateBytes = priv;
    m.workingSet = rss;
    m.peakWorkingSet = hwm;
    m.peakPrivateBytes = peak;
    m.source = "procfs";
    m.ok = true;
    return m;
}

std::optional<std::string> cpuBrand() {
#if MG_HOST_INFO_CPUID
    unsigned int regs[4] = {};
    char brand[49] = {};
    if (__get_cpuid(0x80000000u, &regs[0], &regs[1], &regs[2], &regs[3]) && regs[0] >= 0x80000004u) {
        for (unsigned int i = 0; i < 3; ++i) {
            __get_cpuid(0x80000002u + i, &regs[0], &regs[1], &regs[2], &regs[3]);
            std::memcpy(brand + 16 * i, regs, 16);
        }
        std::string s = trimSpaces(brand);
        if (!s.empty()) return s;
    }
#endif
    std::ifstream in("/proc/cpuinfo");
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("model name", 0) != 0) continue;
        const size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string s = trimSpaces(line.substr(colon + 1));
        if (!s.empty()) return s;
    }
    return std::nullopt;
}

std::vector<std::string> otherProcessExeNames() {
    // /proc/<pid>/exe names the full file (comm is cut at 15 bytes); comm is the fallback when exe is not readable.
    std::vector<std::string> names;
    std::error_code ec;
    const std::string self = std::to_string(::getpid());
    for (std::filesystem::directory_iterator it("/proc", ec), end; !ec && it != end; it.increment(ec)) {
        const std::string pid = it->path().filename().string();
        if (pid.empty() || pid == self || !std::all_of(pid.begin(), pid.end(), [](unsigned char c) { return std::isdigit(c); }))
            continue;
        std::error_code lec;
        const std::filesystem::path exe = std::filesystem::read_symlink(it->path() / "exe", lec);
        std::string name;
        if (!lec) {
            name = exe.filename().string();
            const std::string deleted = " (deleted)";
            if (name.size() > deleted.size() && name.compare(name.size() - deleted.size(), deleted.size(), deleted) == 0)
                name.resize(name.size() - deleted.size());
        } else {
            std::ifstream comm(it->path() / "comm");
            std::getline(comm, name);
        }
        if (!name.empty()) names.push_back(lower(name));
    }
    return names;
}


// MG-1151: start time of a live process from /proc/<pid>/stat field 22 (clock ticks since boot), as a decimal string.
std::optional<std::string> processStartTime(long long pid) {
    if (pid <= 0) return std::nullopt;
    std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
    std::string text;
    if (!in || !std::getline(in, text)) return std::nullopt;
    const auto close = text.rfind(')');  // the command name may hold spaces and parentheses
    if (close == std::string::npos) return std::nullopt;
    std::istringstream rest(text.substr(close + 1));
    std::string field;
    for (int i = 3; i <= 22; ++i) {  // field 3 (state) is the first after the name
        if (!(rest >> field)) return std::nullopt;
        if (i == 3 && field == "Z") return std::nullopt;  // a zombie is not alive
    }
    return field;
}

}  // namespace mg::platform
