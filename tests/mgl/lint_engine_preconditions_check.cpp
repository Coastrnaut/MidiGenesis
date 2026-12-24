// MG-3793: core.mgl_lint_engine_preconditions. Asked for engine cells, the plan lint reports every engine cell (track x
// section) whose engine refuses its input as an error lint.engine.precondition with the track, the section and the
// engine's measured limits, before compile; the default lint is unchanged; a register refusal already reported as
// lint.register.engine_minimum is not repeated; MCP mgl.lint carries the findings next to MG-1258's
// engine-stage error (the first refusing cell). Planted development plans only; offline.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace fs = std::filesystem;

#define LE_CHECK(x) do { if (!(x)) { std::printf("mgl_lint_engine_preconditions_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr const char* kRule = "lint.engine.precondition";

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

mgl::Document load(const std::string& text) { return *mgl::loadPlanSource(text).document; }

std::vector<const mgl::LintFinding*> cells(const mgl::LintReport& r) {
    std::vector<const mgl::LintFinding*> out;
    for (const auto& f : r.findings)
        if (f.rule == kRule) out.push_back(&f);
    return out;
}

bool hasCell(const mgl::LintReport& r, const std::string& track, const std::string& section) {
    for (const auto* f : cells(r))
        if (f->track == track && f->section == section) return true;
    return false;
}

bool listed(const std::vector<std::string>& v, const std::string& x) {
    for (const auto& s : v)
        if (s == x) return true;
    return false;
}

Json mcpLint(const std::string& text) {
    static const mcp::ToolRegistry r = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = text;
    const auto out = r.call("mgl.lint", args, ctx);
    return out ? out->structured : Json();
}

}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_engine_preconditions_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mgl_lint_engine_preconditions_check FIXTURE_DIR\n");
        return 2;
    }
    const std::string planted = readFile(fs::path(argv[1]) / "engine_cells" / "planted.mgl");
    LE_CHECK(!planted.empty());
    const mgl::Document doc = load(planted);
    mgl::LintOptions on;
    on.engineCells = true;

    // Default options: unchanged (no finding of the rule, the rule not listed).
    const auto def = mgl::lintPlan(doc);
    LE_CHECK(cells(def).empty() && !listed(def.rulesRun, kRule));
    LE_CHECK(!listed(mgl::lintRules(), kRule));

    // US1-1/US1-2: both refusing cells of the 2-bar INTRO are reported (two tracks, two engines); the 8-bar VERSE is not.
    const auto t0 = std::chrono::steady_clock::now();
    const auto rep = mgl::lintPlan(doc, on);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    for (const auto* f : cells(rep)) std::printf("  %s\n", mgl::formatLintFinding(*f).c_str());
    LE_CHECK(hasCell(rep, "PIANO", "INTRO") && hasCell(rep, "LEAD", "INTRO"));
    LE_CHECK(!hasCell(rep, "PIANO", "VERSE") && !hasCell(rep, "LEAD", "VERSE") && !hasCell(rep, "BASS", "INTRO"));
    LE_CHECK(listed(rep.rulesRun, kRule));
    for (const auto* f : cells(rep)) {
        LE_CHECK(f->severity == mgl::Severity::Error && f->location.known());
        LE_CHECK(f->message.find("before compile: ") == 0 && f->message.find(f->track) != std::string::npos);
        LE_CHECK(f->hint.find("bars") != std::string::npos);  // the engine's measured limits next to the section's bars
    }
    const auto* piano = cells(rep).front();
    for (const auto* f : cells(rep))
        if (f->track == "PIANO") piano = f;
    LE_CHECK(piano->message.find("vl_contrary_outer") != std::string::npos && piano->hint.find("to 3 bars") != std::string::npos);
    // The strict validation names only the first failing cell (MG-1258).
    std::size_t strictFailed = 0;
    for (const auto& d : mgl::engineStageErrors(doc))
        strictFailed += d.code == "mgl.compile.engine_failed";
    LE_CHECK(strictFailed == 1 && cells(rep).size() >= 2);
    std::printf("mgl_lint_engine_preconditions_check: cells reported=%zu strict=%zu lint seconds=%.2f\n", cells(rep).size(), strictFailed, secs);

    // SC-005: a pilot-size plan (8 sections, 9 tracks) lints with the rule on in under 10 seconds.
    {
        const mgl::Document pilot = load(readFile(fs::path(argv[1]) / "lint" / "p0" / "final_01_ignition.mgl"));
        LE_CHECK(pilot.sections.size() == 8 && pilot.tracks.size() == 9);
        LE_CHECK(mgl::previewCompile(pilot).ok);  // so the engine-cell compile runs
        const auto p0 = std::chrono::steady_clock::now();
        (void)mgl::lintPlan(pilot, on);
        const double ps = std::chrono::duration<double>(std::chrono::steady_clock::now() - p0).count();
        std::printf("mgl_lint_engine_preconditions_check: pilot lint seconds=%.2f\n", ps);
        LE_CHECK(ps < 10.0);
    }

    // US1-3: a register refusal already reported as lint.register.engine_minimum (the diagnostic census's plant) is not
    // repeated as an engine cell.
    {
        std::string withKeys = planted + "TRACK KEYS { ENGINE gv_ghost_variation; ROLE PIANO; REGISTER F1..C3; PROGRAM 4 }\n";
        const auto narrow = mgl::lintPlan(load(withKeys), on);
        bool minimum = false;
        for (const auto& f : narrow.findings) minimum |= f.rule == "lint.register.engine_minimum" && f.track == "KEYS";
        LE_CHECK(minimum);
        for (const auto* f : cells(narrow)) LE_CHECK(f->track != "KEYS");
    }

    // US1-4: a plan without a refusing cell reports exactly what the default lint reports.
    {
        const std::string clean = "MGL 1\nKEY D_MINOR\nTEMPO 128\nMETER 4/4\nSECTION A 8 BARS { TYPE VERSE }\nHARMONY main { Dm | Bb | F | C }\n"
                                  "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER D2..D3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..C5 }\n";
        const mgl::Document d = load(clean);
        LE_CHECK(mgl::lintReportJson(mgl::lintPlan(d, on)).dump() == mgl::lintReportJson(mgl::lintPlan(d)).dump());
    }

    // FR-006: MCP mgl.lint carries the cell findings (track and section filled) and keeps MG-1258's engine-stage error
    // (the first refusing cell) unchanged.
    {
        const Json j = mcpLint(planted);
        LE_CHECK(!j["ok"].asBool(true));
        std::size_t found = 0, failed = 0;
        for (const auto& f : j["findings"].asArray()) {
            if (f["rule"].asString() == kRule) {
                ++found;
                LE_CHECK(!f["track"].asString().empty() && !f["section"].asString().empty());
            }
            failed += f["rule"].asString() == "mgl.compile.engine_failed";
        }
        LE_CHECK(found == cells(rep).size() && failed == 1);
        std::printf("mgl_lint_engine_preconditions_check: mcp findings=%zu engine_failed=%zu\n", found, failed);
    }

    std::printf("mgl_lint_engine_preconditions_check: OK\n");
    return 0;
}
