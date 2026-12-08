#pragma once
// Chore C48-2: per-runtime pins (lead decision 2026-12-07). A math runtime other than the machine of record's
// (ucrtbase on Windows) may have its own pin set, tests/fixtures/runtime-pins/<label>/, recorded from a real run on that
// runtime and listed by <label>/runtime.json "math_runtimes" (the strings mg::platform::mathRuntime() prints). On a
// listed runtime the numeric tests compare exactly against that set; the Windows pins and expected files are never
// changed, the 4 ULP bound is not loosened, and a runtime with no set keeps the rule of
// docs/lab/paper/v2/reproduction-rules.md section 2a. core.r7_stats_runtime_pins checks that every decision under each
// set equals the Windows pins.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::testfx {

// The repository root above `start` (the first folder that holds tests/fixtures), or empty.
inline std::filesystem::path repoRootAbove(const std::filesystem::path& start) {
    std::error_code ec;
    for (auto p = std::filesystem::absolute(start, ec); !p.empty(); p = p.parent_path()) {
        if (std::filesystem::is_directory(p / "tests" / "fixtures", ec)) return p;
        if (p == p.parent_path()) break;
    }
    return {};
}

inline std::filesystem::path runtimePinsRoot(const std::filesystem::path& repoRoot) { return repoRoot / "tests" / "fixtures" / "runtime-pins"; }

inline bool readJsonFile(const std::filesystem::path& path, mg::Json& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    auto p = mg::Json::parse(ss.str());
    if (!p) return false;
    out = p.value();
    return true;
}

// The runtime pin set folders, sorted by label.
inline std::vector<std::filesystem::path> runtimePinSets(const std::filesystem::path& repoRoot) {
    std::vector<std::filesystem::path> sets;
    std::error_code ec;
    const auto root = runtimePinsRoot(repoRoot);
    if (!std::filesystem::is_directory(root, ec)) return sets;
    for (const auto& e : std::filesystem::directory_iterator(root, ec))
        if (e.is_directory() && std::filesystem::is_regular_file(e.path() / "runtime.json")) sets.push_back(e.path());
    std::sort(sets.begin(), sets.end());
    return sets;
}

// The math runtimes a set lists (runtime.json "math_runtimes").
inline std::vector<std::string> runtimePinSetRuntimes(const std::filesystem::path& set) {
    std::vector<std::string> out;
    mg::Json doc;
    if (!readJsonFile(set / "runtime.json", doc)) return out;
    for (const auto& r : doc["math_runtimes"].asArray())
        if (r.isString()) out.push_back(r.asString());
    return out;
}

// The set whose runtime.json lists `runtime`, or empty.
inline std::filesystem::path runtimePinSetFor(const std::filesystem::path& repoRoot, const std::string& runtime) {
    for (const auto& set : runtimePinSets(repoRoot))
        for (const auto& r : runtimePinSetRuntimes(set))
            if (r == runtime) return set;
    return {};
}

}  // namespace mg::testfx
