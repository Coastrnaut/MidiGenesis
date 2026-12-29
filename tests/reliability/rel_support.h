// MG-1092 (Round 8 F40-A): shared helpers of the reliability cases (tests/reliability/reliability_check.cpp).
// Every case works only under <TEMP>/work (TEMP is the case's own folder under <build>/test-temp, set by
// mg_param_tests) and removes that folder when it passes. Qt-free: mg_core and the standard library only.
#pragma once

#include <chrono>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <system_error>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/score.h"

namespace mgrel {

namespace fs = std::filesystem;

struct State {
    int failures = 0;
    bool skipped = false;
    std::string skipReason;
};
State& state();

inline void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++state().failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}
inline void skip(const std::string& reason) {
    state().skipped = true;
    state().skipReason = reason;
    std::cout << "SKIPPED: " << reason << "\n";
}
inline void count(const std::string& name, long long value) { std::cout << name << "=" << value << "\n"; }
inline void note(const std::string& name, const std::string& value) { std::cout << name << "=" << value << "\n"; }

// <TEMP>/work, emptied first. TEMP is the per-test folder; the fallback is only for a manual run.
inline fs::path workRoot(const std::string& caseName) {
    std::error_code ec;
    fs::path d = fs::temp_directory_path(ec) / "work" / caseName;
    fs::remove_all(d, ec);
    fs::create_directories(d, ec);
    return fs::absolute(d, ec);
}
inline void cleanupOnSuccess(const fs::path& work) {
    if (state().failures == 0 && !state().skipped) {
        std::error_code ec;
        fs::remove_all(work, ec);
    }
}

inline void writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}
inline std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// Temporary files of `target` left in its folder by the shared atomic writer (".<name>.<mark>.<pid>-<n>.tmp", MG-4970; the prefix match covers both forms).
inline std::vector<fs::path> leftovers(const fs::path& target) {
    std::vector<fs::path> out;
    const std::string prefix = "." + mg::pathToUtf8(target.filename()) + ".";
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(target.parent_path(), ec)) {
        const std::string n = mg::pathToUtf8(e.path().filename());
        if (n.rfind(prefix, 0) == 0 && n.size() > 4 && n.compare(n.size() - 4, 4, ".tmp") == 0) out.push_back(e.path());
    }
    return out;
}

// Sorted names of the files directly in `dir`.
inline std::vector<std::string> listing(const fs::path& dir) {
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) out.push_back(mg::pathToUtf8(e.path().filename()));
    std::sort(out.begin(), out.end());
    return out;
}

inline double msSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

// A one-track song whose content encodes revision k (pitch, velocity and note count change with k).
inline mg::Composition revisionSong(int k) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 4 + (k % 5); ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 48 + (k + i) % 36;
        n.velocity = 20 + (k * 7 + i) % 100;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// Case entry points (one file per story).
void crashLoop(const std::string& launcher);
void crashPaused(const std::string& launcher);
int crashChild(int argc, char** argv);
void raceService();
void raceQueue();
void writeFaults();
void writeReal();
void malformedSmf();
void malformedMgl();
void malformedJson();
void processTree(const std::string& launcher);
void processTemp(const std::string& launcher);
int spawnTree(int argc, char** argv);
int holdLock(int argc, char** argv);
void faultMap(int argc, char** argv);
void faultMapPlanted(int argc, char** argv);
// MG-1093 (tests/reliability/paths/rel_paths.cpp).
void pathsContain();
void pathsLinks();
void pathsRoot();
void pathsDeviceNames();
void pathsUnicode();
void pathsUnicodeCut();
void pathsRoundTrip();  // MG-1093b

}  // namespace mgrel
