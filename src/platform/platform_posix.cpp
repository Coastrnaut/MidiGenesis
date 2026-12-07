// Platform seam, POSIX implementation (MG-986). Compiled when not WIN32 (src/CMakeLists.txt). Linux x64 is the
// second platform (owner amendment 2026-12-06); it runs on dev fixtures only, the run of record stays on Windows.
#include "midigenesis/core/platform.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#include <sys/resource.h>
#include <sys/time.h>
#include <sys/wait.h>

namespace mg::platform {

std::optional<std::string> getEnv(std::string_view name) {
    const std::string n(name);
    const char* v = std::getenv(n.c_str());
    if (!v) return std::nullopt;
    return std::string(v);
}

bool setEnv(std::string_view name, std::string_view value) {
    return ::setenv(std::string(name).c_str(), std::string(value).c_str(), 1) == 0;
}

bool unsetEnv(std::string_view name) {
    return ::unsetenv(std::string(name).c_str()) == 0;
}

void suppressErrorDialogs() {}

bool errorDialogsSuppressed() {
    return true;
}

std::tm utcCalendar(std::time_t t) {
    std::tm tm{};
    gmtime_r(&t, &tm);
    return tm;
}

bool isLinkOrReparsePoint(const std::filesystem::file_status& status) { return std::filesystem::is_symlink(status); }

std::filesystem::path noFollowTempDirectory(std::error_code& ec) {
    std::filesystem::path tmp = std::filesystem::temp_directory_path(ec);
    if (!ec) tmp = std::filesystem::canonical(tmp, ec);
    return tmp;
}

CpuTimes processCpuTimes() {
    CpuTimes t;
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
        auto toSec = [](const struct timeval& v) { return static_cast<double>(v.tv_sec) + static_cast<double>(v.tv_usec) * 1e-6; };
        t.userSeconds = toSec(ru.ru_utime);
        t.kernelSeconds = toSec(ru.ru_stime);
        t.source = "getrusage";
        return t;
    }
    t.source = "getrusage failed";
    return t;
}

std::optional<std::string> quoteArgument(std::string_view a) {
    std::string q = "'";
    for (char c : a) {
        if (c == '\0' || c == '\r' || c == '\n') return std::nullopt;
        if (c == '\'') q += "'\\''";
        else q.push_back(c);
    }
    q.push_back('\'');
    return q;
}

PipeResult runShellPipe(const std::string& commandLine) {
    PipeResult res;
    std::FILE* p = popen(commandLine.c_str(), "r");
    if (!p) return res;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) res.out.append(buf, n);
    const int st = pclose(p);
    res.exitCode = (st != -1 && WIFEXITED(st)) ? WEXITSTATUS(st) : -1;
    return res;
}

}  // namespace mg::platform
