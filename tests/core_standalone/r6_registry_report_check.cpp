// MG-667 (R6-005) core.r6_registry_report: Qt-free check of the one registry-wide metric report engine.
//  - every metric reference fixture song and an empty song: entry count == registry size == metricCount(), ids, order,
//    family and kind equal the registry, known values identical to computeAllMetrics, unknown entries rendered as null
//    (never 0) by registryReportToJson;
//  - single path: no source under src/cli, src/cli_ws or src/mcp calls computeAllMetrics( / computeExtendedMetrics(
//    (only the engine may); a planted file proves the scan detects a hit.
// Usage: r6_registry_report_check <source dir> <work dir>; prints "registry_report: count=<n> registry=<n>" and
// "r6_registry_report_check: OK" on success.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "metric_reference_fixtures.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/core/json.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

bool sameDouble(double a, double b) { return (std::isnan(a) && std::isnan(b)) || a == b; }

int checkSong(const std::string& name, const Composition& c, std::size_t& unknownSeen) {
    const auto& reg = metricRegistry();
    const RegistryReport r = registryReport(c);
    CHECK_MSG(r.registrySize == metricCount(), name);
    CHECK_MSG(r.count() == metricCount(), name + ": count " + std::to_string(r.count()) + " registry " + std::to_string(metricCount()));
    CHECK_MSG(r.entries.size() == r.count(), name);
    CHECK_MSG(reg.size() == r.count(), name);
    const auto direct = computeAllMetrics(c);
    CHECK_MSG(direct.size() == r.count(), name);
    for (std::size_t i = 0; i < r.count(); ++i) {
        const auto& v = r.values[i];
        CHECK_MSG(v.id == reg[i].id, name + ": order at " + std::to_string(i));
        CHECK_MSG(r.entries[i].id == reg[i].id, name);
        CHECK_MSG(r.entries[i].family == reg[i].family, name + " " + v.id);
        CHECK_MSG(r.entries[i].kind == kindName(reg[i].kind), name + " " + v.id);
        CHECK_MSG(direct[i].id == v.id && direct[i].unknown == v.unknown, name + " " + v.id);
        if (!v.unknown) CHECK_MSG(sameDouble(direct[i].value, v.value) && sameDouble(direct[i].raw, v.raw), name + " " + v.id);
    }
    const Json j = registryReportToJson(r);
    CHECK_MSG(j["schema"].asString() == kRegistryReportSchema, name);
    CHECK_MSG(j["interpretation"].asString() == kMetricInterpretation, name);
    CHECK_MSG(static_cast<std::size_t>(j["count"].asInt()) == metricCount(), name);
    CHECK_MSG(static_cast<std::size_t>(j["registry_size"].asInt()) == metricCount(), name);
    const Json& ms = j["metrics"];
    CHECK_MSG(ms.isArray() && ms.size() == metricCount(), name);
    for (std::size_t i = 0; i < ms.size(); ++i) {
        const Json& e = ms.asArray()[i];
        CHECK_MSG(e["id"].asString() == reg[i].id, name);
        CHECK_MSG(e["family"].asString() == reg[i].family, name);
        CHECK_MSG(e["kind"].asString() == kindName(reg[i].kind), name);
        CHECK_MSG(e["unknown"].isBool() && e["unknown"].asBool() == r.values[i].unknown, name + " " + reg[i].id);
        if (r.values[i].unknown) {
            ++unknownSeen;
            CHECK_MSG(e["value"].isNull() && e["raw"].isNull(), name + ": unknown " + reg[i].id + " must be null, never 0");
        } else {
            CHECK_MSG(e["value"].isNumber() && e["raw"].isNumber(), name + " " + reg[i].id);
        }
    }
    // Deterministic rendering.
    CHECK_MSG(registryReportToJson(registryReport(c)).dump() == j.dump(), name);
    return 0;
}

// Host sources that may not evaluate the whole registry themselves.
std::vector<std::string> scanHits(const std::vector<fs::path>& roots) {
    std::vector<std::string> hits;
    for (const auto& root : roots) {
        std::error_code ec;
        if (!fs::is_directory(root, ec)) continue;
        for (const auto& it : fs::recursive_directory_iterator(root, ec)) {
            if (!it.is_regular_file()) continue;
            const auto ext = it.path().extension().string();
            if (ext != ".cpp" && ext != ".h" && ext != ".hpp") continue;
            std::ifstream in(it.path(), std::ios::binary);
            std::stringstream ss;
            ss << in.rdbuf();
            const std::string text = ss.str();
            for (const char* needle : {"computeAllMetrics(", "computeExtendedMetrics("})
                if (text.find(needle) != std::string::npos)
                    hits.push_back(it.path().filename().string() + ": " + needle);
        }
    }
    return hits;
}

int singlePath(const fs::path& src, const fs::path& work) {
    const std::vector<fs::path> roots = {src / "src" / "cli", src / "src" / "cli_ws", src / "src" / "mcp"};
    CHECK_MSG(fs::is_directory(roots[0]) && fs::is_directory(roots[2]), "source dir " + src.generic_string());
    const auto hits = scanHits(roots);
    for (const auto& h : hits) std::fprintf(stderr, "second registry-wide evaluation path: %s\n", h.c_str());
    CHECK(hits.empty());
    // Negative self-check: a planted host source with a direct call is detected.
    const fs::path planted = work / "planted_host";
    std::error_code ec;
    fs::remove_all(planted, ec);
    fs::create_directories(planted, ec);
    {
        std::ofstream out(planted / "planted_analyze_all.cpp", std::ios::binary);
        out << "auto v = mg::analysis::computeAllMetrics(c);\n";
    }
    CHECK(scanHits({planted}).size() == 1);
    fs::remove_all(planted, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_registry_report_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_registry_report_check <source dir> <work dir>\n");
        return 2;
    }
    const fs::path src = fs::path(argv[1]);
    const fs::path work = fs::path(argv[2]);
    std::error_code ec;
    fs::create_directories(work, ec);
    std::size_t songs = 0, unknownSeen = 0;
    for (const auto& [name, c] : testfx::metricReferenceFixtures()) {
        if (int r = checkSong(name, c, unknownSeen)) return r;
        ++songs;
    }
    const std::size_t before = unknownSeen;
    if (int r = checkSong("empty", Composition{}, unknownSeen)) return r;
    ++songs;
    CHECK(unknownSeen > before);  // the empty song has unknown metrics, all rendered null
    if (int r = singlePath(src, work)) return r;
    std::printf("registry_report: count=%zu registry=%zu songs=%zu unknown_entries=%zu\n", registryReport(Composition{}).count(), metricCount(),
                songs, unknownSeen);
    std::printf("r6_registry_report_check: OK\n");
    return 0;
}
