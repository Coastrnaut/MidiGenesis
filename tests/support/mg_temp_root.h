// One temporary folder for each run of a test program (MG-4426). The runner's main() makes a RunTemp before the program
// starts:
//   - <temp>/mgt-<6 hex of runner and program>-<process number, base 36>[-<n>] becomes TEMP, TMP and TMPDIR, so every
//     temporary file of the test and of the programs it starts lies in it;
//   - it goes when the program returns or calls std::exit, whatever the result (cleanupTemp);
//   - after a kill or crash it stays, and the next run of the same program of the same runner removes it.
// The note mg-run in the folder says whose it is (first line "<runner> <program>") and is held open while the run, or a
// test program started by it, is running; the operating system lets go of it at every kind of end. A folder goes only
// when its name and its note fit this program and nobody holds the note. A file or folder whose name contains "holdout"
// in another run's folder is never opened or removed.
// MG_KEEP_TEMP=1: nothing is removed, and the folder is printed at the end. When no folder can be made, the program runs
// as before. docs/guides/build.md#tests-under-load; test: core.test_temp_root (tests/governance/temp_root_test.cmake).
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "mg_temp_dir.h"

namespace mgtest {

// The note file of a run folder, open or not. Never inherited by programs that the test starts.
class RunNote {
public:
    RunNote() = default;
    ~RunNote() { close(); }
    RunNote(const RunNote&) = delete;
    RunNote& operator=(const RunNote&) = delete;

#ifdef _WIN32
    // Makes the note, writes <text> and holds it.
    bool make(const std::filesystem::path& file, const std::string& text) {
        file_ = CreateFileW(file.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
        DWORD n = 0;
        return isOpen() && WriteFile(file_, text.data(), static_cast<DWORD>(text.size()), &n, nullptr) != 0 &&
               n == text.size();
    }
    // Holds the note of another run together with it.
    bool join(const std::filesystem::path& file) {
        file_ = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
        return isOpen();
    }
    // Opens the note only when nobody else has it open.
    bool openAlone(const std::filesystem::path& file) {
        file_ = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        return isOpen();
    }
    std::string read() const {
        char buffer[1024];
        DWORD n = 0;
        if (!isOpen() || SetFilePointer(file_, 0, nullptr, FILE_BEGIN) != 0 ||
            ReadFile(file_, buffer, static_cast<DWORD>(sizeof buffer), &n, nullptr) == 0)
            return {};
        return std::string(buffer, n);
    }
    void close() {
        if (isOpen()) CloseHandle(file_);
        file_ = INVALID_HANDLE_VALUE;
    }
    bool isOpen() const { return file_ != INVALID_HANDLE_VALUE; }

private:
    HANDLE file_ = INVALID_HANDLE_VALUE;
#else
    bool make(const std::filesystem::path& file, const std::string& text) {
        file_ = ::open(file.c_str(), O_RDWR | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
        // Lock first, then write: until the note names this program, no other run counts the folder as a left-over.
        return isOpen() && ::flock(file_, LOCK_SH) == 0 &&
               ::write(file_, text.data(), text.size()) == static_cast<ssize_t>(text.size());
    }
    bool join(const std::filesystem::path& file) {
        file_ = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
        struct stat info {};
        // A note without a name left was removed between the two calls.
        return isOpen() && ::flock(file_, LOCK_SH | LOCK_NB) == 0 && ::fstat(file_, &info) == 0 && info.st_nlink > 0;
    }
    bool openAlone(const std::filesystem::path& file) {
        file_ = ::open(file.c_str(), O_RDONLY | O_CLOEXEC);
        return isOpen() && ::flock(file_, LOCK_EX | LOCK_NB) == 0;
    }
    std::string read() const {
        char buffer[1024];
        const ssize_t n = isOpen() ? ::pread(file_, buffer, sizeof buffer, 0) : -1;
        return n > 0 ? std::string(buffer, static_cast<std::size_t>(n)) : std::string();
    }
    void close() {
        if (isOpen()) ::close(file_);
        file_ = -1;
    }
    bool isOpen() const { return file_ >= 0; }

private:
    int file_ = -1;
#endif
};

inline std::filesystem::path environmentPath(const char* name) {
#ifdef _WIN32
    const std::wstring wide(name, name + std::char_traits<char>::length(name));
    std::wstring value(32768, L'\0');
    value.resize(GetEnvironmentVariableW(wide.c_str(), value.data(), static_cast<DWORD>(value.size())));
    return value;
#else
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): before the program starts
    return v ? v : "";
#endif
}

inline void setEnvironmentPath(const char* name, const std::filesystem::path& value) {
#ifdef _WIN32
    const std::wstring wide(name, name + std::char_traits<char>::length(name));
    _wputenv_s(wide.c_str(), value.c_str());  // for this program and for those it starts
#else
    ::setenv(name, value.c_str(), 1);  // NOLINT(concurrency-mt-unsafe): before the program starts
#endif
}

inline bool hasProtectedName(const std::filesystem::path& entry) {
    // Compared letter by letter in the system's own form: a name with other letters must not fail to convert.
    const auto name = entry.filename().native();
    const std::string word = "holdout";
    return std::search(name.begin(), name.end(), word.begin(), word.end(), [](auto a, char b) {
               return a == static_cast<decltype(a)>(b) || a == static_cast<decltype(a)>(b - 'a' + 'A');
           }) != name.end();
}

// Removes <dir> with everything in it except entries with a protected name and the folders above them. Links go as links.
// Returns the number of entries that stay because of their name. <last>, a file at the top, goes at the end, and only
// when nothing else is left to try again: a removal that is broken off must not leave a folder without its note.
inline int removeLeftOver(const std::filesystem::path& dir, const std::filesystem::path& last = {}) {
    namespace fs = std::filesystem;
    std::error_code ec;
    int kept = 0;
    bool failed = false;
    std::vector<fs::path> entries;
    for (auto it = fs::directory_iterator(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        entries.push_back(it->path());
    for (const fs::path& e : entries) {
        if (e == last) continue;
        if (hasProtectedName(e)) {
            ++kept;
        } else if (fs::symlink_status(e, ec).type() == fs::file_type::directory) {
            const int below = removeLeftOver(e);
            kept += below;
            failed = failed || (below == 0 && fs::exists(e, ec));
        } else if (!fs::remove(e, ec)) {
            fs::permissions(e, fs::perms::owner_write, fs::perm_options::add, ec);
            failed = !fs::remove(e, ec) || failed;
        }
    }
    if (!failed && !last.empty()) fs::remove(last, ec);
    if (!failed && kept == 0) fs::remove(dir, ec);
    return kept;
}

class RunTemp {
public:
    RunTemp(const std::string& runner, const std::string& program) {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path parent = environmentPath("MG_TEST_TEMP_ROOT");
        if (!parent.empty() && note_.join(parent / kNote)) return;  // started by a test program: its folder is used
        note_.close();
        const fs::path base = fs::temp_directory_path(ec);
        if (ec) return;
        // Started by a test program through an environment allow-list that keeps TEMP, TMP and TMPDIR but not
        // MG_TEST_TEMP_ROOT (the Claude Code runner): its folder is used too. A folder of its own below it would move
        // the temporary folder, and with it the local socket names of Qt off Windows, away from the parent's.
        if (note_.join(base / kNote)) return;
        note_.close();
        owner_ = runner + " " + program;
        const std::string prefix = "mgt-" + shortHash(owner_) + "-";
        if (!keepTemp()) sweep(base, prefix);
        const std::string name = prefix + base36(processNumber());
        for (int n = 1; n <= 100 && dir_.empty(); ++n) {
            const fs::path candidate = base / (n == 1 ? name : name + "-" + std::to_string(n));
            if (fs::create_directory(candidate, ec) && !ec) dir_ = candidate;
        }
        if (dir_.empty()) return;
        if (!note_.make(dir_ / kNote, owner_ + "\n" + std::to_string(processNumber()) + "\n")) {
            note_.close();
            fs::remove_all(dir_, ec);
            dir_.clear();
            return;
        }
        before_ = base;
        for (const char* v : {"TEMP", "TMP", "TMPDIR", "MG_TEST_TEMP_ROOT"}) setEnvironmentPath(v, dir_);
    }
    ~RunTemp() {
        if (dir_.empty()) return;
        std::error_code ec;
        const std::filesystem::path here = std::filesystem::current_path(ec);
        const std::filesystem::path inside = here.lexically_relative(dir_);
        // A program can't remove the folder it stands in.
        if (!ec && !inside.empty() && *inside.begin() != "..") std::filesystem::current_path(before_, ec);
        note_.close();
        if (!keepTemp()) {
            // The note goes last: after a kill during this removal the next run still knows whose folder it is.
            std::vector<std::filesystem::path> entries;
            for (auto it = std::filesystem::directory_iterator(dir_, ec); !ec && it != std::filesystem::directory_iterator();
                 it.increment(ec))
                if (it->path().filename() != kNote) entries.push_back(it->path());
            for (const auto& e : entries) std::filesystem::remove_all(e, ec);
        }
        cleanupTemp(dir_);
    }
    RunTemp(const RunTemp&) = delete;
    RunTemp& operator=(const RunTemp&) = delete;

    // The unique names (mg-qtest-<random>) of the Qt tests whose left-overs were removed; QtTestIsolation removes their
    // folders in the user's data, which lie outside the temporary folder.
    const std::vector<std::string>& sweptQtNames() const { return sweptQtNames_; }

private:
    static constexpr const char* kNote = "mg-run";

    void sweep(const std::filesystem::path& base, const std::string& prefix) {
        namespace fs = std::filesystem;
        std::error_code ec;
        std::vector<fs::path> found;
        for (auto it = fs::directory_iterator(base, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
            if (it->path().filename().native().rfind(fs::path(prefix).native(), 0) == 0) found.push_back(it->path());
        for (const fs::path& dir : found) {
            std::vector<std::string> qtNames;
            {
                RunNote note;
                if (!note.openAlone(dir / kNote)) continue;  // in use, or no note
                const std::string text = note.read();
                if (text.substr(0, text.find('\n')) != owner_) continue;
                for (auto it = fs::directory_iterator(dir, ec); !ec && it != fs::directory_iterator(); it.increment(ec)) {
                    const fs::path name = it->path().filename();
                    if (name.native().rfind(fs::path("mg-qtest-").native(), 0) == 0) qtNames.push_back(name.string());
                }
            }  // Windows can't remove an open file
            sweptQtNames_.insert(sweptQtNames_.end(), qtNames.begin(), qtNames.end());
            const int kept = removeLeftOver(dir, dir / kNote);
            if (kept > 0)
                std::fprintf(stderr, "note: %d entries with a protected name stay in %s\n", kept, dir.string().c_str());
            else if (fs::exists(dir, ec))
                std::fprintf(stderr, "warning: could not remove the left-over %s\n", dir.string().c_str());
        }
    }

    static std::string shortHash(const std::string& text) {
        std::uint32_t h = 2166136261u;  // FNV-1a
        for (const char c : text) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
        char out[16];
        std::snprintf(out, sizeof out, "%06x", static_cast<unsigned>((h ^ (h >> 24)) & 0xffffffu));
        return out;
    }
    static std::string base36(unsigned long n) {
        std::string out;
        do {
            out.insert(out.begin(), "0123456789abcdefghijklmnopqrstuvwxyz"[n % 36]);
            n /= 36;
        } while (n > 0);
        return out;
    }
    static unsigned long processNumber() {
#ifdef _WIN32
        return GetCurrentProcessId();
#else
        return static_cast<unsigned long>(::getpid());
#endif
    }

    std::string owner_;
    std::filesystem::path dir_;     // empty: no folder of its own
    std::filesystem::path before_;  // the temporary folder the program was started with
    RunNote note_;
    std::vector<std::string> sweptQtNames_;
};

}  // namespace mgtest
