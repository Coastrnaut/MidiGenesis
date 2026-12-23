// MG-4218 file identity, POSIX implementation (include/midigenesis/core/file_identity.h). Compiled when not WIN32
// (src/CMakeLists.txt). The creation time is read on Linux (statx) and macOS (st_birthtimespec) only; this code is
// compiled and run by the Linux and macOS CI, never on Windows.
#include "midigenesis/core/file_identity.h"

#include <string>
#include <system_error>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace mg::platform {

std::optional<std::string> fileIdentity(const std::filesystem::path& path, bool* complete) {
    if (complete) *complete = false;
    struct stat st {};
    if (::stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return std::nullopt;
    std::string id = std::to_string(static_cast<unsigned long long>(st.st_dev)) + ":" + std::to_string(static_cast<unsigned long long>(st.st_ino));
#if defined(__linux__) && defined(STATX_BTIME)
    struct statx sx {};
    if (::statx(AT_FDCWD, path.c_str(), 0, STATX_INO | STATX_BTIME, &sx) == 0 && (sx.stx_mask & STATX_BTIME)) {
        id += ":" + std::to_string(static_cast<long long>(sx.stx_btime.tv_sec)) + "." + std::to_string(static_cast<unsigned long>(sx.stx_btime.tv_nsec));
        if (complete) *complete = true;
    }
#elif defined(__APPLE__)
    id += ":" + std::to_string(static_cast<long long>(st.st_birthtimespec.tv_sec)) + "." + std::to_string(static_cast<long>(st.st_birthtimespec.tv_nsec));
    if (complete) *complete = true;
#endif
    return id;
}

std::string comparablePath(const std::filesystem::path& path) {
    if (path.empty()) return {};
    std::error_code ec;
    std::filesystem::path abs = std::filesystem::absolute(path, ec);
    if (ec) abs = path;
    std::string s = abs.lexically_normal().generic_string();
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    return s;
}

}  // namespace mg::platform
