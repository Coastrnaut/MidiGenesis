// MG-1196 (research ruling 165 part 2a): the S5a system text and the S5a facts of the prompt kit equal, by sha256,
// those of the full-song runner at commit 3190b5597 on every dev fixture song (tests/fixtures/mgl/genres/*.mgl).
// The runner's helper source at 3190b5597 is kept verbatim in tests/fixtures/orchestration/s5a/reference_3190b5597.inc
// (extracted by specs/1196-mg-1196-offline-s5a-local-qwen-critic-command/evidence/extract-reference.sh); its values
// are committed in reference-3190b5597.tsv beside it (columns item, sha256).
//   s5a_reference_check print <fixtures dir>          the TSV from the 3190b5597 copy (writes nothing)
//   s5a_reference_check check <fixtures dir> <tsv>    core.s5a_reference
// Offline: compiles and measures MGL files; no provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/prompt_kit.h"

namespace fs = std::filesystem;

namespace frozen {
using namespace mg;
namespace orch = mg::orch;
#include "../fixtures/orchestration/s5a/reference_3190b5597.inc"

// The runner's S5a path at 3190b5597 for one plan and seed: compile, measure, S4 facts record, facts text.
std::string factsTextOf(const std::string& plan, std::uint64_t seed, double target) {
    const auto comp = compilePlan(plan, seed);
    if (!comp.score) return {};
    Json s4 = Json::object();
    s4["facts"] = factsJson(measure(*comp.score, target));
    return factsText(factsFromS4(Json::parse(s4.dump()).value()));
}
std::string userTextOf(const std::string& plan, const std::string& facts) { return "Plan:\n" + plan + "\nFacts:\n" + facts; }
}  // namespace frozen

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::vector<fs::path> fixtures(const fs::path& dir) {
    std::vector<fs::path> v;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
        if (it->path().extension() == ".mgl") v.push_back(it->path());
    std::sort(v.begin(), v.end());
    return v;
}

std::vector<std::pair<std::string, std::string>> frozenRows(const fs::path& dir) {
    std::vector<std::pair<std::string, std::string>> rows;
    rows.emplace_back("s5a_system", mg::sha256Hex(std::string(frozen::kS5aSystem)));
    for (const auto& f : fixtures(dir))
        rows.emplace_back("facts:" + f.filename().string(), mg::sha256Hex(frozen::factsTextOf(readFile(f), 1, 200.0)));
    return rows;
}

}  // namespace

MG_TEST_MAIN_ARGS(s5a_reference_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "print" && argc == 3) {
        for (const auto& [item, sha] : frozenRows(argv[2])) std::printf("%s\t%s\n", item.c_str(), sha.c_str());
        return 0;
    }
    if (mode != "check" || argc != 4) {
        std::printf("usage: s5a_reference_check print <fixtures dir> | check <fixtures dir> <tsv>\n");
        return 2;
    }
    const fs::path dir = argv[2];
    std::map<std::string, std::string> tsv;
    {
        std::istringstream in(readFile(argv[3]));
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const auto tab = line.find('\t');
            if (line.empty() || line[0] == '#' || tab == std::string::npos || line.substr(0, tab) == "item") continue;
            tsv[line.substr(0, tab)] = line.substr(tab + 1);
        }
    }
    const auto files = fixtures(dir);
    EXPECT(files.size() == 5, "five dev fixture songs");
    EXPECT(tsv.size() == files.size() + 1, "one TSV row per fixture plus the system text");

    // The 3190b5597 copy still gives the committed values (the reference itself is intact).
    for (const auto& [item, sha] : frozenRows(dir)) EXPECT(tsv[item] == sha, "frozen copy equals the TSV: " + item);

    // The prompt kit equals the reference: system text, facts text, user text (SC-005).
    EXPECT(std::string(mg::orch::kS5aSystem) == std::string(frozen::kS5aSystem), "S5a system text byte-identical");
    EXPECT(mg::sha256Hex(std::string(mg::orch::kS5aSystem)) == tsv["s5a_system"], "S5a system sha256 equals 3190b5597");
    static_assert(mg::orch::kS5aFactBound == frozen::kFactBound && mg::orch::kS5aMaxFacts == frozen::kMaxFacts && mg::orch::kS5aPlanBound == frozen::kPlanBound,
                  "bounds unchanged");  // compile-time check (a runtime EXPECT on constants trips MSVC C4127 in Debug)
    int nonEmpty = 0;
    for (const auto& f : files) {
        const std::string plan = readFile(f);
        const auto facts = mg::orch::s5aFactsOfPlan(plan, 1, mg::orch::kS5aDefaultTargetSeconds);
        const std::string text = mg::orch::criticFactsText(facts);
        const std::string name = f.filename().string();
        nonEmpty += text.empty() ? 0 : 1;
        EXPECT(mg::sha256Hex(text) == tsv["facts:" + name], "facts sha256 equals 3190b5597: " + name);
        EXPECT(text == frozen::factsTextOf(plan, 1, 200.0), "facts text byte-identical: " + name);
        const std::string bounded = mg::orch::boundedText(plan, mg::orch::kS5aPlanBound);
        EXPECT(mg::orch::s5aUserText(bounded, facts) == frozen::userTextOf(frozen::bounded(plan, frozen::kPlanBound), text),
               "S5a user text byte-identical: " + name);
        // Another seed still matches the reference (the rule, not only the pinned seed).
        EXPECT(mg::orch::criticFactsText(mg::orch::s5aFactsOfPlan(plan, 7, 180.0)) == frozen::factsTextOf(plan, 7, 180.0),
               "facts with seed 7 and 180 s: " + name);
    }
    EXPECT(nonEmpty == static_cast<int>(files.size()), "every dev fixture has facts");
    // A plan that does not compile has no facts.
    EXPECT(mg::orch::s5aFactsOfPlan("MGL 1\nnot a statement\n", 1).empty(), "no facts for a plan that does not compile");
    if (g_failures) {
        std::printf("s5a_reference_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("s5a_reference_check: OK\n");
    return 0;
}
