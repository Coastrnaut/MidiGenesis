// MG-287 metric validity tool (links mg_core only, no Qt, no network). Never reads or writes human ratings except
// through `human` (owner-run data) and never invents any.
//   validity_tool run REPO [--out FILE]   run the no-human validity study (uses tests/regression/benchmarks/round2-comparative-tuning.json)
//   validity_tool check REPO              regenerate and compare with tests/regression/benchmarks/validity-study.json
//   validity_tool extended REPO [--out FILE]   MG-2420: the extension block (directions, stratified ranking, per-track
//                                         rhythm readings); `run` and `check` are unchanged
//   validity_tool human RATINGS.json METRICS.json [OUT]
//                                         owner-run: metric-versus-human correlations and reliability
//   validity_tool stats corr X1,X2,... Y1,Y2,...      Spearman rho and Kendall tau-b (oracle hook)
//   validity_tool stats alpha interval|ordinal "1,2,na;1,3,4"   Krippendorff alpha (rows = raters, na = missing)
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_validity.h"

namespace {
namespace fs = std::filesystem;
bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss; ss << in.rdbuf();
    out = ss.str();
    return true;
}
bool writeFile(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary);
    out << s;
    return static_cast<bool>(out);
}
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> v;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, sep)) v.push_back(item);
    return v;
}
std::string num(std::optional<double> v) {
    if (!v) return "null";
    char b[64];
    std::snprintf(b, sizeof b, "%.17g", *v);
    return b;
}
int usage() {
    std::fprintf(stderr, "usage: validity_tool run REPO [--out F] | check REPO | extended REPO [--out F] | human RATINGS METRICS [OUT] | stats corr X Y | stats alpha LEVEL MATRIX\n");
    return 2;
}
std::string generate(const fs::path& repo, bool extended = false) {
    std::string bench;
    mg::Json benchJson;
    const mg::Json* bp = nullptr;
    if (readFile(repo / "tests" / "regression" / "benchmarks" / "round2-comparative-tuning.json", bench)) {
        auto j = mg::Json::parse(bench);
        if (j) { benchJson = j.value(); bp = &benchJson; }
    }
    auto rep = mg::validity::runValidityStudy({}, bp);
    if (!rep) return {};
    if (extended)  // MG-2420
        return mg::validity::extensionToJson(mg::validity::validityExtension(rep.value(), bp, mg::analysis::syntheticCalibrationSet())).dump(1) + "\n";
    return mg::validity::reportToJson(rep.value()).dump(1) + "\n";
}
}  // namespace

MG_TEST_MAIN_ARGS(validity_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "stats" && argc >= 5 && std::string(argv[2]) == "corr") {
        std::vector<double> x, y;
        for (const auto& s : split(argv[3], ',')) x.push_back(std::strtod(s.c_str(), nullptr));
        for (const auto& s : split(argv[4], ',')) y.push_back(std::strtod(s.c_str(), nullptr));
        std::printf("{\"rho\": %s, \"tau_b\": %s}\n", num(mg::validity::spearman(x, y)).c_str(), num(mg::validity::kendallTauB(x, y)).c_str());
        return 0;
    }
    if (cmd == "stats" && argc >= 5 && std::string(argv[2]) == "alpha") {
        const std::string level = argv[3];
        std::vector<std::vector<std::optional<double>>> m;
        for (const auto& row : split(argv[4], ';')) {
            std::vector<std::optional<double>> r;
            for (const auto& c : split(row, ',')) r.push_back(c == "na" ? std::nullopt : std::optional<double>(std::strtod(c.c_str(), nullptr)));
            m.push_back(r);
        }
        auto a = mg::validity::krippendorffAlpha(m, level == "ordinal" ? mg::validity::Level::Ordinal : mg::validity::Level::Interval);
        std::printf("{\"alpha\": %s}\n", num(a).c_str());
        return 0;
    }
    if (cmd == "run" && argc >= 3) {
        fs::path out;
        for (int i = 3; i + 1 < argc; i += 2) if (std::string(argv[i]) == "--out") out = argv[i + 1];
        const auto text = generate(argv[2]);
        if (text.empty()) return 1;
        if (!out.empty()) return writeFile(out, text) ? 0 : 2;
        std::printf("%s", text.c_str());
        return 0;
    }
    if (cmd == "extended" && argc >= 3) {  // MG-2420
        fs::path out;
        for (int i = 3; i + 1 < argc; i += 2) if (std::string(argv[i]) == "--out") out = argv[i + 1];
        const auto text = generate(argv[2], true);
        if (text.empty()) return 1;
        if (!out.empty()) return writeFile(out, text) ? 0 : 2;
        std::printf("%s", text.c_str());
        return 0;
    }
    if (cmd == "check" && argc >= 3) {
        std::string committed;
        if (!readFile(fs::path(argv[2]) / "tests" / "regression" / "benchmarks" / "validity-study.json", committed)) { std::fprintf(stderr, "cannot read report\n"); return 2; }
        auto a = mg::Json::parse(committed);
        const auto text = generate(argv[2]);
        auto b = mg::Json::parse(text);
        if (!a || !b || a.value().dump() != b.value().dump()) {
            std::fprintf(stderr, "MISMATCH: tests/regression/benchmarks/validity-study.json differs from a fresh run\n");
            return 1;
        }
        std::printf("validity report reproduced exactly\n");
        return 0;
    }
    if (cmd == "human" && argc >= 4) {
        std::string rt, mt;
        if (!readFile(argv[2], rt) || !readFile(argv[3], mt)) return 2;
        auto rj = mg::Json::parse(rt);
        auto mj = mg::Json::parse(mt);
        if (!rj || !mj) return 2;
        auto data = mg::study::ratingDataFromJson(rj.value());
        if (!data) { std::fprintf(stderr, "%s: %s\n", data.error().code.c_str(), data.error().message.c_str()); return 1; }
        mg::validity::MetricTable table;   // {"arm|prompt|seed": {"metric": value|null}}
        for (const auto& [k, row] : mj.value().asObject())
            for (const auto& [m, v] : row.asObject()) table[k][m] = v.isNull() ? std::nullopt : std::optional<double>(v.asDouble());
        auto h = mg::validity::metricHumanValidity(data.value(), table);
        if (!h) { std::fprintf(stderr, "%s: %s\n", h.error().code.c_str(), h.error().message.c_str()); return 1; }
        const std::string text = mg::validity::humanValidityToJson(h.value()).dump(1) + "\n";
        if (argc >= 5) return writeFile(argv[4], text) ? 0 : 2;
        std::printf("%s", text.c_str());
        return 0;
    }
    return usage();
}
