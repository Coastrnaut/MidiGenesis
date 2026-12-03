// MG-285 human study tool (links mg_core only, no Qt). Developer and owner tool; never writes the protocol's
// human-evidence record.
//   study_tool analyze RATINGS.json [OUT.json]   preregistered analysis of a midigenesis.study-ratings file
//   study_tool synthetic-demo                    analysis of labelled synthetic data (not human evidence)
//   study_tool power [--raters N] [--pairs N] [--shift X] [--alpha A] [--replications N]
//                                                Monte Carlo power under stated planning assumptions (not data)
//   study_tool signed-rank D1 D2 ...             Wilcoxon signed-rank and rank-biserial of the given differences
//   study_tool holm ALPHA P1 P2 ...              Holm step-down (use "na" for a cell that was not run)
#include "mg_test_main.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/human_study.h"

namespace {
std::string num(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.17g", v);
    return b;
}
std::string num6(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}
int usage() {
    std::fprintf(stderr, "usage: study_tool analyze RATINGS.json [OUT.json] | synthetic-demo | power [...] | signed-rank D... | holm ALPHA P...\n");
    return 2;
}
}  // namespace

MG_TEST_MAIN_ARGS(study_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "signed-rank") {
        std::vector<double> d;
        for (int i = 2; i < argc; ++i) d.push_back(std::strtod(argv[i], nullptr));
        auto s = mg::stats::wilcoxonSignedRank(d);
        std::printf("{\"pairs\": %d, \"zeros\": %d, \"n\": %d, \"w_plus\": %s, \"w_minus\": %s, \"p\": %s, \"exact\": %s, \"r\": %s}\n", s.pairs,
                    s.zeros, s.n, num(s.wPlus).c_str(), num(s.wMinus).c_str(), num(s.pTwoSided).c_str(), s.exact ? "true" : "false",
                    num(mg::stats::rankBiserial(s)).c_str());
        return 0;
    }
    if (cmd == "holm") {
        if (argc < 3) return usage();
        const double alpha = std::strtod(argv[2], nullptr);
        std::vector<mg::stats::FamilyCell> cells;
        for (int i = 3; i < argc; ++i) {
            mg::stats::FamilyCell c;
            c.id = "c" + std::to_string(i - 2);
            if (std::string(argv[i]) != "na") c.p = std::strtod(argv[i], nullptr);
            cells.push_back(c);
        }
        std::printf("[");
        auto h = mg::stats::holm(cells, alpha);
        for (std::size_t i = 0; i < h.size(); ++i)
            std::printf("%s{\"adjusted\": %s, \"rejected\": %s}", i ? ", " : "", num(h[i].adjustedP).c_str(), h[i].rejected ? "true" : "false");
        std::printf("]\n");
        return 0;
    }
    if (cmd == "power") {
        mg::study::PowerAssumptions a;
        for (int i = 2; i + 1 < argc; i += 2) {
            const std::string k = argv[i];
            const double v = std::strtod(argv[i + 1], nullptr);
            if (k == "--raters") a.raters = static_cast<int>(v);
            else if (k == "--pairs") a.pairs = static_cast<int>(v);
            else if (k == "--shift") a.shift = v;
            else if (k == "--alpha") a.alpha = v;
            else if (k == "--replications") a.replications = static_cast<int>(v);
            else return usage();
        }
        auto p = mg::study::simulatePower(a);
        std::printf("{\"pairs\": %d, \"raters\": %d, \"shift\": %s, \"alpha\": %s, \"pair_sd\": %s, \"stimulus_sd\": %s, \"rater_bias_sd\": %s, "
                    "\"noise_sd\": %s, \"replications\": %d, \"power\": %.4f, \"mcse\": %.4f, \"label\": \"%s\"}\n",
                    a.pairs, a.raters, num6(a.shift).c_str(), num6(a.alpha).c_str(), num6(a.pairSd).c_str(), num6(a.stimulusSd).c_str(),
                    num6(a.raterBiasSd).c_str(), num6(a.noiseSd).c_str(), p.replications, p.power, p.mcse, p.label.c_str());
        return 0;
    }
    if (cmd == "synthetic-demo") {
        mg::study::SyntheticSpec s;
        s.arms = {"A0", "A1", "A2", "A3"};
        s.armShift = {{"A1", 0.75}, {"A2", 0.5}, {"A3", 0.75}};
        s.usability = true;
        auto rep = mg::study::analyze(mg::study::synthesize(s));
        if (!rep) { std::fprintf(stderr, "%s\n", rep.error().message.c_str()); return 1; }
        std::printf("%s\n", mg::study::reportToJson(rep.value()).dump(1).c_str());
        return 0;
    }
    if (cmd == "analyze") {
        if (argc < 3) return usage();
        std::ifstream in(std::filesystem::path(argv[2]), std::ios::binary);
        if (!in) { std::fprintf(stderr, "cannot read %s\n", argv[2]); return 2; }
        std::stringstream ss; ss << in.rdbuf();
        auto j = mg::Json::parse(ss.str());
        if (!j) { std::fprintf(stderr, "invalid JSON\n"); return 2; }
        auto data = mg::study::ratingDataFromJson(j.value());
        if (!data) { std::fprintf(stderr, "%s: %s\n", data.error().code.c_str(), data.error().message.c_str()); return 1; }
        auto rep = mg::study::analyze(data.value());
        if (!rep) { std::fprintf(stderr, "%s: %s\n", rep.error().code.c_str(), rep.error().message.c_str()); return 1; }
        const std::string text = mg::study::reportToJson(rep.value()).dump(1) + "\n";
        if (argc >= 4) {
            std::ofstream out(std::filesystem::path(argv[3]), std::ios::binary);
            out << text;
            if (!out) return 2;
        } else {
            std::printf("%s", text.c_str());
        }
        return 0;
    }
    return usage();
}
