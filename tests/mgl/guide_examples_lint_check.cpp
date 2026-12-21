// MG-3792: core.mgl_guide_examples_lint. Every complete MGL example the guides show (fenced `mgl` blocks starting with
// "MGL 1" in docs/mgl/README.md, docs/mgl/grammar.md and the generated model reference, which every planner prompt embeds,
// plus examples/morning_canon.mgl) lints with no finding and no skipped rule, so copying an example never starts a plan
// with a problem the lint exists to catch. A planted copy of a guide example with one added sustained pad in the band of
// an existing sustained harmony part must be reported (lint.band.sustained_overlap naming both tracks).
// Qt-free (mg_core only); the documents are read first, then everything is linted in memory; no network.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// The extraction of core.mgl_validate_engine_preconditions: a fence line exactly "```mgl", text starting with "MGL 1".
std::vector<std::string> mglBlocks(const std::string& md) {
    std::vector<std::string> out;
    std::string cur, line;
    bool in = false;
    std::istringstream s(md);
    while (std::getline(s, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!in && line == "```mgl") { in = true; cur.clear(); continue; }
        if (in && line == "```") {
            in = false;
            if (cur.rfind("MGL 1", 0) == 0) out.push_back(cur);
            continue;
        }
        if (in) cur += line + "\n";
    }
    return out;
}

struct Example {
    std::string where;  // <doc>#<n>
    mgl::Document doc;
};

bool harmonyRole(const std::string& role) {
    for (const char* r : {"PAD", "STRINGS", "CHORDS", "PIANO", "GUITAR", "OTHER", "pad", "strings", "chords", "piano", "guitar", "other"})
        if (role == r) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_guide_examples_lint_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mgl_guide_examples_lint_check REPO_ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];
    std::vector<std::pair<std::string, std::string>> texts;  // where, text
    for (const char* doc : {"docs/mgl/README.md", "docs/mgl/grammar.md", "tests/resources/generated/reference/mgl/model-reference.md"}) {
        const auto blocks = mglBlocks(readFile(root / doc));
        for (std::size_t i = 0; i < blocks.size(); ++i) texts.emplace_back(std::string(doc) + "#" + std::to_string(i + 1), blocks[i]);
    }
    texts.emplace_back("examples/morning_canon.mgl#1", readFile(root / "examples/morning_canon.mgl"));

    std::vector<Example> examples;
    int failures = 0;
    for (const auto& [where, text] : texts) {
        auto parsed = mgl::parseAny(text);
        if (!parsed.ok()) {
            std::printf("%s: does not parse\n", where.c_str());
            ++failures;
            continue;
        }
        const auto report = mgl::lintPlan(*parsed.document);
        std::printf("%s: findings=%zu skipped=%zu\n", where.c_str(), report.findings.size(), report.rulesSkipped.size());
        for (const auto& f : report.findings) std::printf("  %s\n", mgl::formatLintFinding(f).c_str());
        for (const auto& [rule, why] : report.rulesSkipped) std::printf("  skipped %s: %s\n", rule.c_str(), why.c_str());
        if (!report.findings.empty() || !report.rulesSkipped.empty()) ++failures;
        examples.push_back({where, *parsed.document});
    }
    if (examples.size() < 10) {
        std::printf("mgl_guide_examples_lint_check: FAIL only %zu complete examples (expected at least 10)\n", examples.size());
        return 1;
    }
    if (failures) {
        std::printf("mgl_guide_examples_lint_check: FAIL %d example(s) not lint clean\n", failures);
        return 1;
    }

    // Planted collision: a guide example plus a sustained pad in the band (same REGISTER, same SECTIONS) of one of its
    // harmony parts. The first example where the lint names both tracks is the planted one.
    bool planted = false;
    for (const auto& ex : examples) {
        for (const auto& t : ex.doc.tracks) {
            if (!t.engine || !t.role || !t.registerLow || !t.registerHigh || !harmonyRole(*t.role)) continue;
            mgl::Document d = ex.doc;
            mgl::TrackStmt pad;
            pad.name = "PLANTED_PAD";
            pad.engine = "pad_voice_led";
            pad.role = "PAD";
            pad.registerLow = t.registerLow;
            pad.registerHigh = t.registerHigh;
            pad.sections = t.sections;
            d.tracks.push_back(pad);
            const auto r = mgl::lintPlan(d);
            for (const auto& f : r.findings) {
                if (f.rule != "lint.band.sustained_overlap") continue;
                if (f.message.find("PLANTED_PAD") == std::string::npos || f.message.find("'" + t.name + "'") == std::string::npos) continue;
                std::printf("planted: %s %s/PLANTED_PAD in %s: %s\n", f.rule.c_str(), t.name.c_str(), ex.where.c_str(), mgl::formatLintFinding(f).c_str());
                planted = true;
                break;
            }
            if (planted) break;
        }
        if (planted) break;
    }
    if (!planted) {
        std::printf("mgl_guide_examples_lint_check: FAIL the planted collision was not reported\n");
        return 1;
    }
    std::printf("mgl_guide_examples_lint_check: OK examples=%zu\n", examples.size());
    return 0;
}
