// Scoped temporary directory for tests (chore C11, 2026-12-06). %TEMP% had about 200,000 MidiGenesis test leftovers
// (tens of GB): folders removed only at the end of a passing check (an early CHECK return or a std::exit skipped the
// removal) or not removed because a file in them was read-only (git objects). A ScopedTempDir removes its folder when
// it goes out of scope, pass or fail, read-only files included. MG_KEEP_TEMP=1 keeps it (and prints where) for
// debugging a failure. docs/lab/engineering/process/regression-and-ci.md (section 7) lists the temporary-folder
// rules; the mg_repo_check rule temp-cleanup flags new temporary folders without a removal path.
#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <random>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

namespace mgtest {

// True when MG_KEEP_TEMP=1: temporary folders are kept for inspection.
inline bool keepTemp() {
    const char* v = std::getenv("MG_KEEP_TEMP");  // NOLINT(concurrency-mt-unsafe): read-only test setting
    return v && std::string(v) == "1";
}

// Removes a folder tree, clearing read-only attributes that block the removal on Windows, and tries again for up to
// 2 s while another process (a child that is ending, an on-access scanner) still holds a file or the folder. Returns
// false when something is left.
inline bool removeTree(const std::filesystem::path& dir) {
    namespace fs = std::filesystem;
    std::error_code ec;
    for (int attempt = 0; attempt < 10; ++attempt) {
        if (dir.empty() || !fs::exists(dir, ec)) return true;
        fs::remove_all(dir, ec);
        if (!fs::exists(dir, ec)) return true;
        for (auto it = fs::recursive_directory_iterator(dir, fs::directory_options::skip_permission_denied, ec);
             !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, ec);
        ec.clear();
        fs::remove_all(dir, ec);
        if (!fs::exists(dir, ec)) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    return !fs::exists(dir, ec);
}

// End-of-test removal of a temporary folder: kept when MG_KEEP_TEMP=1, otherwise removed (read-only files included).
inline void cleanupTemp(const std::filesystem::path& dir) {
    if (dir.empty()) return;
    if (keepTemp()) {
        std::fprintf(stderr, "MG_KEEP_TEMP=1: kept %s\n", dir.string().c_str());
        return;
    }
    if (!removeTree(dir)) std::fprintf(stderr, "warning: could not remove the temporary folder %s\n", dir.string().c_str());
}

// Scope guard for a temporary folder whose path is made elsewhere (chore C49, 2026-12-07): removes it when the scope
// ends, pass or fail, including an early CHECK return (the checks' CHECK macros return 1 and skipped an end-of-test
// remove_all, the main source of the mg<digits>_* leftovers in %TEMP%). MG_KEEP_TEMP=1 keeps it. An end-of-test
// remove_all left in place is harmless: the guard then finds nothing to remove.
class TempGuard {
public:
    explicit TempGuard(std::filesystem::path dir) : dir_(std::move(dir)) {}
    ~TempGuard() { cleanupTemp(dir_); }
    TempGuard(const TempGuard&) = delete;
    TempGuard& operator=(const TempGuard&) = delete;

private:
    std::filesystem::path dir_;
};

class ScopedTempDir {
public:
    // Creates <temp>/<prefix><random>; prefix should start with "mg".
    explicit ScopedTempDir(const std::string& prefix) {
        namespace fs = std::filesystem;
        std::random_device rd;
        std::error_code ec;
        const fs::path base = fs::temp_directory_path(ec);
        for (int attempt = 0; attempt < 100 && path_.empty(); ++attempt) {
            fs::path candidate = base / (prefix + std::to_string(rd()) + std::to_string(rd()));
            if (fs::create_directories(candidate, ec) && !ec) path_ = candidate;
        }
    }
    ~ScopedTempDir() { cleanupTemp(path_); }
    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    const std::filesystem::path& path() const { return path_; }
    bool ok() const { return !path_.empty(); }

private:
    std::filesystem::path path_;
};

}  // namespace mgtest
