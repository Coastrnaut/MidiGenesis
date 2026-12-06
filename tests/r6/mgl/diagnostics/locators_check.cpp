// MG-881 core.r6_mgl_diag_locators: diagnostics of the harmony, time, patch, arrangement, motif and semantic stages on MGL
// text point at the offending token. Runs the MG-735 census and requires: overall error Q2 >= 0.90; each of the six stages
// >= 0.80; every code (errors, warnings and notes) and every stage at least its pre-change hits Q1..Q4 from
// tests/r6/mgl/diagnostics/locator-baseline.json; every seeded error code of the six stages except mgl.motif.too_deep
// located at least once. For every text seed of those stages, the same plan as JSON gives the same code, path and message
// from validateSemantics (only text locations change); relocation is idempotent and a JSON document is unchanged.
//   mg_core_tests r6_mgl_diag_locators ROOT [--write-baseline]
// mg_core only (Qt-free), offline; writes only with --write-baseline.
#include "mg_test_main.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kBaseline = "tests/r6/mgl/diagnostics/locator-baseline.json";
const std::set<std::string> kStages = {"harmony", "time", "patch", "arrangement", "motif", "semantic"};
const std::set<std::string> kExempt = {"mgl.motif.too_deep"};  // reported at the overflowing phrase; seeded at the use site

mg::Json rowsJson(const std::vector<mg::mgl::CensusRow>& rows) {
    mg::Json o = mg::Json::object();
    for (const auto& r : rows) {
        mg::Json a = mg::Json::array();
        for (int k = 0; k < 4; ++k) a.push(mg::Json(static_cast<std::int64_t>(r.hits[k])));
        o[r.key] = a;
    }
    return o;
}

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

using Key = std::tuple<std::string, std::string, std::string>;  // code, path, message (a text hint may cite a line)
std::vector<Key> keys(const std::vector<mg::mgl::Diagnostic>& ds) {
    std::vector<Key> out;
    for (const auto& d : ds) out.emplace_back(d.code, d.path, d.message);
    return out;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_diag_locators, int argc, char** argv) {
    using namespace mg::mgl;
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_diag_locators ROOT [--write-baseline]\n");
        return 2;
    }
    const fs::path root = argv[1];
    int failures = 0;
    auto fail = [&](const std::string& s) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", s.c_str());
    };
    const CensusReport rep = runDiagnosticCensus();
    if (argc > 2 && std::strcmp(argv[2], "--write-baseline") == 0) {
        mg::Json b = mg::Json::object();
        b["schema"] = "midigenesis.mgl.locator_baseline.v1";
        b["note"] = "MG-735 census hits Q1..Q4 before MG-881 (errors per code and stage, warnings and notes per code)";
        b["codes"] = rowsJson(rep.codes);
        b["stages"] = rowsJson(rep.stages);
        b["warnings"] = rowsJson(rep.warnings);
        std::ofstream(root / kBaseline, std::ios::binary) << b.dump(2) << "\n";
        std::printf("r6_mgl_diag_locators: wrote %s\n", kBaseline);
        return 0;
    }

    // Targets.
    const double overall = rep.totalScored[1] ? static_cast<double>(rep.totalHits[1]) / static_cast<double>(rep.totalScored[1]) : 0.0;
    std::printf("overall error Q2 %.3f (%zu/%zu)\n", overall, rep.totalHits[1], rep.totalScored[1]);
    if (overall < 0.90) fail("overall error Q2 below 0.90");
    for (const auto& r : rep.stages) {
        if (!kStages.count(r.key)) continue;
        const double q2 = r.scored[1] ? static_cast<double>(r.hits[1]) / static_cast<double>(r.scored[1]) : 0.0;
        std::printf("stage %-12s Q2 %.3f (%zu/%zu)\n", r.key.c_str(), q2, r.hits[1], r.scored[1]);
        if (q2 < 0.80) fail("stage " + r.key + " Q2 below 0.80");
    }
    for (const auto& r : rep.codes) {
        if (!kStages.count(r.stage) || kExempt.count(r.key) || r.scored[1] == 0) continue;
        if (r.hits[1] == 0) fail("code " + r.key + " is never located at its token");
    }

    // No regression against the pre-change baseline.
    auto parsed = mg::Json::parse(readFile(root / kBaseline));
    if (!parsed.ok()) {
        fail(std::string("missing or invalid ") + kBaseline);
    } else {
        const mg::Json& b = parsed.value();
        auto compare = [&](const char* table, const std::vector<CensusRow>& rows) {
            std::map<std::string, const CensusRow*> now;
            for (const auto& r : rows) now[r.key] = &r;
            for (const auto& [key, hits] : b[table].asObject()) {
                auto it = now.find(key);
                for (int k = 0; k < 4; ++k) {
                    const auto was = static_cast<std::size_t>(hits.asArray()[static_cast<std::size_t>(k)].asInt());
                    const std::size_t is = it == now.end() ? 0 : it->second->hits[k];
                    if (is < was) fail(std::string(table) + " " + key + " Q" + std::to_string(k + 1) + " hits " + std::to_string(is) + " < baseline " + std::to_string(was));
                }
            }
        };
        compare("codes", rep.codes);
        compare("stages", rep.stages);
        compare("warnings", rep.warnings);
    }

    // JSON form keeps code, path, message and hint; relocation is idempotent; JSON documents are not relocated.
    std::map<std::string, std::string> stageOf;
    for (const auto& c : diagnosticRegistry()) stageOf[c.code] = c.stage;
    std::size_t compared = 0;
    for (const auto& seed : diagnosticSeeds()) {
        if (!kStages.count(stageOf[seed.code])) continue;
        for (int v = 0; v < 3; ++v) {
            const SeedInstance in = seedInstance(seed, v);
            if (in.kind != "plan" || in.text.empty() || in.text[0] == '{') continue;
            const ParseResult pr = parseText(in.text);
            if (!pr.document) continue;
            const Document& text = *pr.document;
            const auto fromText = validateSemantics(text).diagnostics;
            const LoadResult lj = loadJson(dumpCanonical(text));
            if (!lj.document) { fail(seed.code + ": canonical JSON does not load"); continue; }
            if (!lj.document->spans.empty() || !lj.document->nameSpans.empty()) fail(seed.code + ": a JSON document carries token spans");
            const auto fromJson = validateSemantics(*lj.document).diagnostics;
            if (keys(fromText) != keys(fromJson)) fail(seed.code + " #" + std::to_string(v) + ": text and JSON forms give different code/path/message");
            auto again = fromText;
            locateAtTokens(text, again);
            for (std::size_t i = 0; i < again.size(); ++i)
                if (!(again[i].location == fromText[i].location)) { fail(seed.code + ": relocation is not idempotent"); break; }
            auto json = fromJson;
            locateAtTokens(*lj.document, json);
            for (std::size_t i = 0; i < json.size(); ++i)
                if (!(json[i].location == fromJson[i].location)) { fail(seed.code + ": a JSON document was relocated"); break; }
            ++compared;
        }
    }
    if (compared < 50) fail("too few text seeds compared with their JSON form: " + std::to_string(compared));
    if (failures) {
        std::fprintf(stderr, "r6_mgl_diag_locators: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_diag_locators: OK overall Q2 %zu/%zu, %zu text seeds matched their JSON form\n", rep.totalHits[1], rep.totalScored[1], compared);
    return 0;
}
