// MG-735 (R6-169) core.r6_mgl_diag_quality: the diagnostic-quality census. Every seeded code is reached at least 25 times;
// Q1..Q4 rates with Wilson 95% intervals exist per code and per stage; no malformed seed, no registry disagreement and no
// unregistered code is observed; two runs give the same table; the committed table equals the generated one. Negatives
// (small in-memory seed sets): a seed with no span is reported malformed and its Q2 is not scored; a seed whose code is
// never produced is reported unreached.
//   mg_core_tests r6_mgl_diag_quality ROOT [--write | --probe CODE]
// mg_core only (Qt-free), offline; writes only with --write.
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

#include "midigenesis/mgl/diagnostic_registry.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kPath = "tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md";
std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_diag_quality, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_diag_quality ROOT [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const bool write = argc > 2 && std::strcmp(argv[2], "--write") == 0;
    if (argc > 3 && std::strcmp(argv[2], "--probe") == 0) {  // print what the first variants of one seeded code produce
        for (const auto& seed : diagnosticSeeds()) {
            if (seed.code != argv[3]) continue;
            for (int v = 0; v < 3; ++v) {
                const SeedInstance in = seedInstance(seed, v);
                std::printf("--- %s #%d kind %s span %d:%d-%d pointer '%s'\n%s\n", seed.code.c_str(), v, in.kind.c_str(), in.line,
                            in.colFrom, in.colTo, in.pointer.c_str(), in.text.c_str());
                for (const auto& d : runSeedInstance(in))
                    std::printf("  %s @%d:%d path '%s': %s | hint: %s\n", d.code.c_str(), d.location.line, d.location.column,
                                d.path.c_str(), d.message.c_str(), d.hint.c_str());
            }
        }
        return 0;
    }
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    const CensusReport rep = runDiagnosticCensus();
    const std::string md = rep.markdown();
    if (write) {
        std::ofstream(root / kPath, std::ios::binary) << md;
        std::printf("r6_mgl_diag_quality: wrote %s (%zu bytes)\n", kPath, md.size());
    }
    for (const auto& u : rep.unreached) fail("seeded code reached fewer than 25 times: " + u);
    for (const auto& m : rep.malformed) fail("malformed seed: " + m);
    for (const auto& d : rep.disagreements) fail("registry disagreement: " + d);
    for (const auto& u : rep.unregistered) fail("unregistered code observed: " + u);
    if (rep.stages.empty() || rep.codes.empty()) fail("no error rows");
    for (const auto& r : rep.codes)
        if (r.reached > 0 && r.scored[0] == 0) fail("no Q1 score for " + r.key);
    for (const auto& r : rep.stages) {
        const auto w = wilsonInterval(r.hits[3], r.scored[3]);
        if (r.scored[3] > 0 && !(w.low <= w.rate && w.rate <= w.high)) fail("bad interval for stage " + r.key);
    }
    // Determinism.
    if (runDiagnosticCensus().markdown() != md) fail("census table differs between two runs");
    // Freshness of the committed table.
    if (!write) {
        const auto committed = readFile(root / kPath);
        if (!committed) fail(std::string("missing ") + kPath + ": regenerate with mg_core_tests r6_mgl_diag_quality <repo> --write");
        else if (*committed != md) fail(std::string("stale ") + kPath + ": regenerate with mg_core_tests r6_mgl_diag_quality <repo> --write");
    }
    // Negatives.
    int planted = 0, detected = 0;
    {
        ++planted;
        const std::vector<DiagnosticSeed> seeds = {{"mgl.sem.range", "plan", "TEMPO {v}", {"10"}, {}, {}}};
        CensusOptions o;
        o.variants = 2;
        o.fuzzPerClass = 0;
        o.seeds = &seeds;
        const auto r = runDiagnosticCensus(o);
        const bool malformed = !r.malformed.empty() && r.malformed[0].find("mgl.sem.range") != std::string::npos;
        const bool q2NotScored = !r.codes.empty() && r.codes[0].reached == 2 && r.codes[0].scored[1] == 0;
        if (malformed && q2NotScored) ++detected;
        else fail("seed without span: not reported malformed or Q2 scored");
    }
    {
        ++planted;
        const std::vector<DiagnosticSeed> seeds = {{"mgl.sem.unknown_role", "plan", "TEMPO <<{v}>>", {"100"}, {}, {}}};
        CensusOptions o;
        o.variants = 3;
        o.fuzzPerClass = 0;
        o.seeds = &seeds;
        const auto r = runDiagnosticCensus(o);
        const bool unreached = r.unreached.size() == 1 && r.unreached[0] == "mgl.sem.unknown_role 0";
        bool scoredNothing = true;
        for (const auto& row : r.codes) scoredNothing = scoredNothing && row.reached == 0 && row.scored[0] == 0;
        if (unreached && scoredNothing) ++detected;
        else fail("seed whose code is never produced: not reported unreached");
    }
    std::size_t reachedCodes = 0;
    for (const auto& r : rep.codes) reachedCodes += r.reached >= 25 ? 1 : 0;
    std::printf("instances %zu (+%zu fuzz); error codes %zu (reached >= 25: %zu), stages %zu, warning/note codes %zu\n", rep.instances,
                rep.fuzzInstances, rep.codes.size(), reachedCodes, rep.stages.size(), rep.warnings.size());
    for (int k = 0; k < 4; ++k) {
        const auto w = wilsonInterval(rep.totalHits[k], rep.totalScored[k]);
        std::printf("Q%d %.3f [%.3f, %.3f] (%zu/%zu)\n", k + 1, w.rate, w.low, w.high, rep.totalHits[k], rep.totalScored[k]);
    }
    if (failures) {
        std::fprintf(stderr, "r6_mgl_diag_quality: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_diag_quality: OK planted %d/%d\n", detected, planted);
    return 0;
}
