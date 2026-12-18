// MG-3706 (SC-001, FR-017): existing profiles keep their numbers. `dump` prints, for every built-in profile (authored,
// per-preset, extra and industrial-v2) on the funk and industrial chart fixtures of the MG-3683 migration pins, the
// chart-analysis composite as canonical JSON; the golden file was written by `dump` on the build before MG-3706 changed
// src/analysis/analysis.cpp. `check` recomputes and compares the text byte for byte.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/profile_calibration.h"

namespace {

namespace an = mg::analysis;
using mg::Json;
using mg::JsonObject;

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

std::vector<std::string> profileNames() {
    std::vector<std::string> names;
    std::set<std::string> seen;
    auto add = [&](const std::string& n) { if (seen.insert(n).second) names.push_back(n); };
    for (const auto& p : an::genreWeightProfiles()) add(p.name);
    for (const auto& p : an::presetWeightProfiles()) add(p.name);
    for (const auto& p : an::extraWeightProfiles()) add(p.name);
    add(an::kIndustrialV2Profile);
    return names;
}

std::string table(const std::string& funkPath, const std::string& industrialPath) {
    const std::string funk = readFile(funkPath), industrial = readFile(industrialPath);
    if (funk.empty() || industrial.empty()) return {};
    std::string out;
    for (const auto& name : profileNames()) {
        struct Run { const char* fixture; const std::string* text; mg::chart::Dialect dialect; };
        for (const Run& run : {Run{"funk-002", &funk, mg::chart::Dialect::Funk}, Run{"industrial-035", &industrial, mg::chart::Dialect::Industrial}}) {
            JsonObject opts{{"weights", name}};
            if (run.dialect == mg::chart::Dialect::Industrial) opts["lead_title"] = "035";
            auto r = mg::chart::analyzeChart(*run.text, run.dialect, opts);
            out += std::string(run.fixture) + "\t" + name + "\t" + (r.ok() ? r.value()["composite"].dump() : "error " + r.error().code) + "\n";
        }
    }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(range_migration_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (argc < 5) { std::printf("range_migration_check: usage dump|check GOLDEN FUNK INDUSTRIAL\n"); return 2; }
    const std::string now = table(argv[3], argv[4]);
    if (now.empty()) { std::printf("range_migration_check: FAIL fixtures unreadable\n"); return 1; }
    if (mode == "dump") {
        std::ofstream(argv[2], std::ios::binary) << now;
        std::printf("range_migration_check dump: OK\n");
        return 0;
    }
    std::string golden = readFile(argv[2]);
    golden.erase(std::remove(golden.begin(), golden.end(), '\r'), golden.end());  // a CRLF checkout compares as LF
    if (golden != now) {
        std::printf("range_migration_check: FAIL composites differ from %s\n", argv[2]);
        std::fwrite(now.data(), 1, now.size(), stdout);
        return 1;
    }
    std::printf("range_migration_check check: OK\n");
    return 0;
}
