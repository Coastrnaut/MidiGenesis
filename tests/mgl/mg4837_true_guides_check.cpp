// MG-4837: the example plans in README.md and docs/ do what they show: every CADENCE is realised, the last chord of every HARMONY
// sounds and no section is without chords; `lint` names a CADENCE that no track realises; the texts state the real repeat limit,
// what GENRE does and what VOICING does. Cases: guides | lint | texts, then the repository root. Made-up plans only.
// examples/morning_canon.mgl belongs to MG-4569 and is not read here.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "example_report.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/directives.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/grammar_export.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/semantic.h"

using namespace mg;
namespace fs = std::filesystem;

#define TG_CHECK(x) do { if (!(x)) { std::printf("mg4837_true_guides_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr const char* kRule = "lint.harmony.cadence_not_realised";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    std::string text = s.str();
    std::erase(text, '\r');
    return text;
}

// What an example shows and does not do; empty when it is true.
std::vector<std::string> untrue(const std::string& text) {
    const auto parsed = mgl::parseText(text);
    if (!parsed.document) return {"does not parse"};
    const mgl::Document& doc = *parsed.document;
    std::vector<std::string> out;
    std::set<std::string> played;  // harmonies of which some section plays the last bar
    for (const auto& s : doc.sections) {
        const std::string name = s.harmony.value_or("main");
        const auto h = std::find_if(doc.harmonies.begin(), doc.harmonies.end(), [&](const auto& x) { return x.name == name; });
        if (h == doc.harmonies.end()) {
            if (!doc.harmonies.empty()) out.push_back("section " + s.name + " has no chords");
        } else if (s.bars >= static_cast<int>(mgl::expandHarmonyBars(*h).size())) {
            played.insert(name);
        }
    }
    for (const auto& h : doc.harmonies)
        if (!played.count(h.name)) out.push_back("harmony " + h.name + ": its last chord never sounds");
    for (const auto& d : mgl::compile(doc).diagnostics)
        if (d.message.rfind("CADENCE ", 0) == 0 && d.message.find(mgl::kCadenceNotRealised) != std::string::npos) out.push_back(d.message);
    return out;
}

std::vector<fs::path> guideFiles(const fs::path& root) {
    std::vector<fs::path> out = {root / "README.md"};
    for (auto it = fs::recursive_directory_iterator(root / "docs"); it != fs::recursive_directory_iterator(); ++it) {
        if (it->is_directory() && it->path() == root / "docs" / "lab") it.disable_recursion_pending();
        else if (it->is_regular_file() && it->path().extension() == ".md") out.push_back(it->path());
    }
    return out;
}

int guides(const fs::path& root) {
    std::size_t examples = 0, wrong = 0;
    for (const auto& file : guideFiles(root))
        for (const auto& block : example_report::mglBlocks(readFile(file))) {
            ++examples;
            for (const auto& problem : untrue(block)) {
                ++wrong;
                std::printf("%s, example %zu of all: %s\n", fs::relative(file, root).generic_string().c_str(), examples, problem.c_str());
            }
        }
    std::printf("guide examples=%zu untrue=%zu\n", examples, wrong);
    TG_CHECK(examples >= 10 && wrong == 0);

    // The reference that models and MCP clients get today keeps its bytes until the owner accepts the new text: exactly two untrue things.
    std::vector<std::string> served;
    for (const auto& e : mgl::modelExamplesLintClean())
        for (const auto& problem : untrue(e.text)) served.push_back(e.id + ": " + problem);
    for (const auto& s : served) std::printf("served today: %s\n", s.c_str());
    TG_CHECK(served.size() == 2 && served[0].rfind("roman_harmony: CADENCE AUTHENTIC at score bar 8", 0) == 0 &&
             served[1] == "meter_and_tempo: harmony main: its last chord never sounds");
    return 0;
}

std::string cadencePlan(const std::string& top) {
    return "MGL 1\nKEY G_MAJOR\nTEMPO 84\nSECTION A 8 BARS { HARMONY walk }\n"
           "HARMONY walk { I | vi | ii | V7 | I | IV | V7 | I; CADENCE AUTHENTIC }\n"
           "TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3.." + top + " }\n";
}

std::vector<mgl::LintFinding> cadenceFindings(const std::string& text, bool engineCells, bool* listed = nullptr) {
    mgl::LintOptions o;
    o.engineCells = engineCells;
    const auto report = mgl::lintPlan(*mgl::parseText(text).document, o);
    if (listed) *listed = std::count(report.rulesRun.begin(), report.rulesRun.end(), std::string(kRule)) == 1;
    std::vector<mgl::LintFinding> out;
    for (const auto& f : report.findings)
        if (f.rule == kRule) out.push_back(f);
    return out;
}

int lint() {
    bool listed = false;
    const auto narrow = cadenceFindings(cadencePlan("F4"), true, &listed);
    for (const auto& f : narrow) std::printf("%s\n", mgl::formatLintFinding(f).c_str());
    TG_CHECK(narrow.size() == 1 && listed);
    TG_CHECK(narrow[0].severity == mgl::Severity::Warning && narrow[0].location.line == 5 && narrow[0].path == "/harmonies/0/cadences");
    TG_CHECK(narrow[0].message.find("CADENCE AUTHENTIC at score bar 8 is declared but not realised: track PAD misses") == 0);
    TG_CHECK(narrow[0].hint.find("register") != std::string::npos);
    TG_CHECK(cadenceFindings(cadencePlan("G4"), true, &listed).empty() && !listed);   // realised: silent
    TG_CHECK(cadenceFindings(cadencePlan("F4"), false, &listed).empty() && !listed);  // the default lint is unchanged
    return 0;
}

int texts(const fs::path& root) {
    const std::string page = readFile(root / "docs/mgl/grammar.md");
    TG_CHECK(page.find("`VOICING` is recorded") == std::string::npos);
    std::size_t shapes = 0, limits = 0;
    for (std::size_t at = 0; (at = page.find("- `VOICING` shapes the chords", at)) != std::string::npos; ++at) ++shapes;
    for (std::size_t at = 0; (at = page.find("(`x1` to `x64`;", at)) != std::string::npos; ++at) ++limits;
    TG_CHECK(shapes == 2 && limits == 2);

    auto repeat = [](const std::string& n) {
        const auto p = mgl::parseText("MGL 1\nSECTION A 4 BARS\nHARMONY { [ C | G ] x" + n + " }\n");
        std::string found;
        for (const auto& d : p.diagnostics) found += d.code + ": " + d.hint + "\n";
        if (p.document)
            for (const auto& d : mgl::validateSemantics(*p.document).diagnostics)
                if (d.severity == mgl::Severity::Error) found += d.message + "\n";
        return found;
    };
    TG_CHECK(repeat("64").empty() && !repeat("65").empty());
    TG_CHECK(repeat("0").find("repeat counts are x1..x64") != std::string::npos);

    std::string genre, count;
    for (const auto& p : mgl::grammarProductions()) {
        if (p.name == "genre") genre = p.note;
        if (p.name == "repeat_count") count = p.note;
    }
    TG_CHECK(count.find("x1..x64 ") == 0);
    TG_CHECK(genre.find("changes no note") == std::string::npos && genre.find("takes the preset's engine") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4837_true_guides_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    const int rc = name == "lint" ? lint() : argc < 3 ? 2 : name == "guides" ? guides(argv[2]) : name == "texts" ? texts(argv[2]) : 2;
    if (rc == 0) std::printf("mg4837_true_guides_check %s: OK\n", name.c_str());
    return rc;
}
