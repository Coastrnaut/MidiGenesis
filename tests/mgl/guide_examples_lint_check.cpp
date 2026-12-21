// MG-3792: core.mgl_guide_examples_lint. Every complete MGL example a guide shows has no error and no warning from the plan check or
// the lint (what `midigenesis mgl validate --lint` prints) and no skipped rule. Covered: fenced `mgl` or `text` blocks starting with
// "MGL 1" in README.md and docs/**.md without docs/lab, examples/morning_canon.mgl, and the lint-clean model reference that plan
// prompt version 4 sends. The older reference (prompt versions 1 to 3) is frozen for its prompt bytes: its warnings must equal
// kFrozenReferenceFindings exactly. A planted sustained pad in the band of a guide example's harmony part must be reported
// (lint.band.sustained_overlap naming both tracks). Qt-free (mg_core only); no network.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/format.h"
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

// Complete plans in fenced blocks: a fence line exactly "```mgl" or "```text", text starting with "MGL 1".
std::vector<std::string> mglBlocks(const std::string& md) {
    std::vector<std::string> out;
    std::string cur, line;
    bool in = false, keep = false;
    std::istringstream s(md);
    while (std::getline(s, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!in && line.rfind("```", 0) == 0) { in = true; keep = line == "```mgl" || line == "```text"; cur.clear(); continue; }
        if (in && line == "```") {
            in = false;
            if (keep && cur.rfind("MGL 1", 0) == 0) out.push_back(cur);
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

// The model reference of plan prompt versions 1 to 3 (mgl::modelReference()) cannot change without changing the bytes of every
// planner request built with them. These are all its warnings; a new or a vanished one fails. Do not add rows for new examples.
const std::vector<std::string> kFrozenReferenceFindings = {
    "minimal_form 10 lint.register.missing",
    "roman_harmony 7 lint.register.missing",
    "theme_development 8 mgl.motif.out_of_key",
    "phrase_building 7 lint.theme.bar_sum",
    "arrangement_overrides 9 lint.register.missing",
    "arrangement_overrides 10 lint.register.missing",
    "arrangement_overrides 11 lint.register.missing",
    "meter_and_tempo 12 lint.register.missing",
    "meter_and_tempo 13 lint.register.missing",
    "pickup_melody 10 lint.register.missing",
};

struct Report {
    bool parsed = false;
    mgl::Document doc;
    std::vector<std::string> keys;   // "<line> <code>" of every error and warning
    std::vector<std::string> lines;  // the same, readable
    std::size_t skipped = 0;
};

Report examine(const std::string& text) {
    Report r;
    const auto check = mgl::checkPlan(text);
    for (const auto& d : check.diagnostics) {
        if (d.severity == mgl::Severity::Note) continue;
        const std::string key = std::to_string(d.location.line) + " " + d.code;
        if (std::find(r.keys.begin(), r.keys.end(), key) != r.keys.end()) continue;
        r.keys.push_back(key);
        r.lines.push_back(mgl::formatDiagnostic(d));
    }
    if (!check.document) return r;
    r.parsed = true;
    r.doc = *check.document;
    mgl::LintOptions options;
    options.engineCells = true;  // as `mgl validate --lint`
    const auto lint = mgl::lintPlan(r.doc, options);
    for (const auto& f : lint.findings) {
        r.keys.push_back(std::to_string(f.location.line) + " " + f.rule);
        r.lines.push_back(mgl::formatLintFinding(f));
    }
    r.skipped = lint.rulesSkipped.size();
    for (const auto& [rule, why] : lint.rulesSkipped) r.lines.push_back("skipped " + rule + ": " + why);
    return r;
}

// Guide files: README.md and docs/**.md without docs/lab (research notes), sorted.
std::vector<fs::path> guideFiles(const fs::path& root) {
    std::vector<fs::path> out = {root / "README.md"};
    for (auto it = fs::recursive_directory_iterator(root / "docs"); it != fs::recursive_directory_iterator(); ++it) {
        if (it->is_directory() && it->path() == root / "docs" / "lab") it.disable_recursion_pending();
        else if (it->is_regular_file() && it->path().extension() == ".md") out.push_back(it->path());
    }
    std::sort(out.begin(), out.end());
    return out;
}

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
    std::size_t grammar = 0;
    for (const auto& file : guideFiles(root)) {
        const std::string name = fs::relative(file, root).generic_string();
        const auto blocks = mglBlocks(readFile(file));
        if (name == "docs/mgl/grammar.md") grammar = blocks.size();
        for (std::size_t i = 0; i < blocks.size(); ++i) texts.emplace_back(name + "#" + std::to_string(i + 1), blocks[i]);
    }
    texts.emplace_back("examples/morning_canon.mgl#1", readFile(root / "examples/morning_canon.mgl"));
    int failures = 0;
    if (grammar == 0 || texts.size() < 10) {
        std::printf("mgl_guide_examples_lint_check: FAIL %zu guide examples, %zu in docs/mgl/grammar.md (expected at least 10 and 1)\n", texts.size(), grammar);
        return 1;
    }
    const std::size_t guides = texts.size();
    for (const auto& e : mgl::modelExamplesLintClean()) texts.emplace_back("lint-clean model reference#" + e.id, e.text);

    std::vector<Example> examples;
    for (const auto& [where, text] : texts) {
        const auto r = examine(text);
        std::printf("%s: findings=%zu skipped=%zu\n", where.c_str(), r.keys.size(), r.skipped);
        for (const auto& l : r.lines) std::printf("  %s\n", l.c_str());
        if (!r.parsed || !r.keys.empty() || r.skipped > 0) ++failures;
        if (r.parsed) examples.push_back({where, r.doc});
    }

    // The lint-clean reference keeps every example's id and purpose, is canonical text, and embeds exactly the examples checked above.
    const auto& frozen = mgl::modelExamples();
    const auto& clean = mgl::modelExamplesLintClean();
    const std::string cleanReference = mgl::modelReferenceLintClean();
    if (frozen.size() != clean.size()) ++failures;
    for (std::size_t i = 0; i < frozen.size() && i < clean.size(); ++i) {
        auto parsed = mgl::parseText(clean[i].text);
        if (clean[i].id != frozen[i].id || clean[i].purpose != frozen[i].purpose || !parsed.document || mgl::formatText(*parsed.document).text != clean[i].text ||
            cleanReference.find(clean[i].text) == std::string::npos) {
            std::printf("lint-clean model reference#%s: id, purpose, canonical text or embedding differs\n", clean[i].id.c_str());
            ++failures;
        }
    }
    // The frozen reference: exactly the known warnings.
    std::vector<std::string> known = kFrozenReferenceFindings, found;
    for (const auto& e : frozen)
        for (const auto& k : examine(e.text).keys) found.push_back(e.id + " " + k);
    std::sort(known.begin(), known.end());
    std::sort(found.begin(), found.end());
    std::printf("frozen model reference: findings=%zu known=%zu\n", found.size(), known.size());
    if (found != known) {
        for (const auto& k : found) std::printf("  found %s\n", k.c_str());
        std::printf("frozen model reference: the warnings differ from the known list\n");
        ++failures;
    }
    if (failures) {
        std::printf("mgl_guide_examples_lint_check: FAIL %d problem(s)\n", failures);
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
    std::printf("mgl_guide_examples_lint_check: OK guides=%zu reference=%zu\n", guides, clean.size());
    return 0;
}
