// MG-1485, MG-2051, MG-2063, MG-2074 (group feat/w1-metrics-research) core.metrics_identity_w1: every metric value
// registered before the group stays byte-identical. The expected file was recorded at the group's base revision
// (main 30478fb939, before any src/ edit) with `record`; `check` recomputes every registered metric on the same
// fixtures and requires each recorded line to appear unchanged (raw, value, confidence and unknown flag printed with
// %.17g, and the explanation); rows of ids that were not registered at the base are allowed (new ids only).
// Planted failure: `check` on an edited copy of one recorded line must fail (run inside `check`).
// Fixtures: the five MGL genre plans (seed 1) and the six chart fixtures (MG-3716 gate-matching v1, repitch, add,
// thin; funk-002; industrial-035), plus two inline songs (empty, drums only). Qt-free, offline.
//   mg_core_tests metrics_identity_w1_check record|check <repo root> <expected file>
#include "mg_test_main.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/v4_target.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace {

using namespace mg;

std::string readAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

std::string g17(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

std::string oneLine(std::string s) {
    for (char& c : s)
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return s;
}

// fixture name -> composition; empty optional members are reported as a load failure.
bool loadFixtures(const std::string& root, std::vector<std::pair<std::string, Composition>>& out) {
    for (const char* g : {"lofi_hiphop", "pop", "rnb", "rock", "trap"}) {
        auto parsed = mgl::parseText(readAll(root + "/tests/fixtures/mgl/genres/" + g + ".mgl"));
        if (!parsed.ok()) { std::printf("fixture %s does not parse\n", g); return false; }
        mgl::CompileOptions o;
        o.seed = 1;
        auto compiled = mgl::compile(*parsed.document, o);
        if (!compiled.ok()) { std::printf("fixture %s does not compile\n", g); return false; }
        out.emplace_back(std::string("mgl/") + g, *compiled.composition);
    }
    const std::vector<std::pair<std::string, std::pair<std::string, chart::Dialect>>> charts = {
        {"gate-matching/v1", {"tests/fixtures/target/gate-matching/v1.mgchart", chart::Dialect::Funk}},
        {"gate-matching/repitch", {"tests/fixtures/target/gate-matching/repitch.mgchart", chart::Dialect::Funk}},
        {"gate-matching/add", {"tests/fixtures/target/gate-matching/add.mgchart", chart::Dialect::Funk}},
        {"gate-matching/thin", {"tests/fixtures/target/gate-matching/thin.mgchart", chart::Dialect::Funk}},
        {"chart/funk-002", {"tests/fixtures/chart/funk-002.mgchart", chart::Dialect::Funk}},
        {"chart/industrial-035", {"tests/fixtures/chart/industrial-035.mgchart", chart::Dialect::Industrial}},
    };
    for (const auto& [name, src] : charts) {
        auto in = analysis::target::loadChartInput(readAll(root + "/" + src.first), src.second);
        if (!in.ok()) { std::printf("chart %s refused: %s\n", name.c_str(), in.error().message.c_str()); return false; }
        out.emplace_back(name, in.value().song);
    }
    out.emplace_back("inline/empty", Composition{});
    Composition drums;
    Track d;
    d.id = 1;
    d.name = "Drums";
    d.role = TrackRole::Drums;
    d.channel = kPercussionChannel;
    for (int i = 0; i < 32; ++i) {
        Note n;
        n.start = static_cast<Tick>(i) * 240;
        n.duration = 60;
        n.pitch = i % 2 ? 38 : 36;
        n.velocity = 80 + (i % 4) * 10;
        d.notes.push_back(n);
    }
    drums.tracks.push_back(d);
    out.emplace_back("inline/drums", drums);
    return true;
}

std::vector<std::string> rows(const std::vector<std::pair<std::string, Composition>>& fixtures) {
    std::vector<std::string> out;
    for (const auto& [name, c] : fixtures)
        for (const auto& v : analysis::computeAllMetrics(c))
            out.push_back(name + "\t" + v.id + "\t" + g17(v.raw) + "\t" + g17(v.value) + "\t" + g17(v.confidence) + "\t" +
                          (v.unknown ? "unknown" : "known") + "\t" + oneLine(v.explanation));
    return out;
}

// Every expected row must appear in `actual`; returns the number of missing or changed rows.
std::size_t missingRows(const std::vector<std::string>& expected, const std::vector<std::string>& actual) {
    const std::set<std::string> have(actual.begin(), actual.end());
    std::size_t bad = 0;
    for (const auto& e : expected)
        if (!have.count(e)) {
            if (bad < 10) std::printf("changed or missing: %s\n", e.c_str());
            ++bad;
        }
    return bad;
}

}  // namespace

MG_TEST_MAIN_ARGS(metrics_identity_w1_check, int argc, char** argv) {
    if (argc < 4) { std::printf("usage: metrics_identity_w1_check record|check <repo root> <expected file>\n"); return 2; }
    const std::string mode = argv[1], root = argv[2], expectedPath = argv[3];
    std::vector<std::pair<std::string, Composition>> fixtures;
    if (!loadFixtures(root, fixtures)) return 1;
    const auto actual = rows(fixtures);
    if (mode == "record") {
        std::ofstream f(expectedPath, std::ios::binary);
        for (const auto& r : actual) f << r << '\n';
        std::printf("metrics_identity_w1_check: recorded %zu rows\n", actual.size());
        return 0;
    }
    std::vector<std::string> expected;
    {
        std::istringstream in(readAll(expectedPath));
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (!line.empty()) expected.push_back(line);
        }
    }
    if (expected.size() < 100) { std::printf("expected file has only %zu rows\n", expected.size()); return 1; }
    const std::size_t bad = missingRows(expected, actual);
    // Planted failure: one recorded line with its raw value edited must be caught.
    std::vector<std::string> planted = expected;
    planted.front() += "x";
    if (missingRows(planted, actual) == 0) { std::printf("planted edit not caught\n"); return 1; }
    if (bad) { std::printf("%zu recorded rows changed\n", bad); return 1; }
    std::printf("metrics_identity_w1_check: OK (%zu recorded rows unchanged, %zu rows now)\n", expected.size(), actual.size());
    return 0;
}
