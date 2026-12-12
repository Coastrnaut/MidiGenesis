// MG-1258: core.mgl_validate_engine_preconditions. The shared plan validation (midigenesis mgl validate, MCP
// mgl.validate, the studio checks) and MCP mgl.lint run the engines' own input checks and the patch application, so a
// plan that validates also compiles strictly (engine fallback off, seed 1).
// Planted failures: a bass register under one octave and a patch note over a theme note of the same pitch pass the
// generator-free stages (asserted) and must be refused with the strict compile's code; a widened register and every
// guide example must stay ok and compile strictly (no false positive). Development plans only; offline.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/preview.h"

using namespace mg;
namespace fs = std::filesystem;

#define EP_CHECK(x) do { if (!(x)) { std::printf("mgl_validate_engine_preconditions_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string plan(const std::string& bassRegister) {
    return "MGL 1\nCOMPOSITION \"Register study\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n"
           "SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
           "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER " + bassRegister + " }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";
}

const char* kOverlap =
    "MGL 1\nSECTION S 2 BARS\nTHEME T { MOTIF C4; RHYTHM 1/4 }\nTRACK A { ROLE lead; THEME T }\n"
    "PATCH TRACK A BARS 1..1 { NOTE C4 AT BAR 1 LENGTH 1/4 }\n";

bool hasError(const std::vector<mgl::Diagnostic>& ds, const std::string& code) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error && d.code == code) return true;
    return false;
}

bool generatorFreeOk(const std::string& text) {
    const auto l = mgl::loadPlanSource(text);
    if (!l.document) return false;
    const auto p = mgl::previewCompile(*l.document);
    return p.ok && p.estimate.withinLimits;
}

bool strictCompileOk(const std::string& text, std::vector<mgl::Diagnostic>* diags = nullptr) {
    const auto l = mgl::loadPlanSource(text);
    if (!l.document) return false;
    mgl::CompileOptions o;
    o.engineFallback = false;
    const auto r = mgl::compile(*l.document, o);
    if (diags) *diags = r.diagnostics;
    return r.ok();
}

Json lint(const std::string& text) {
    static const mcp::ToolRegistry r = mcp::builtinRegistry();
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = text;
    const auto out = r.call("mgl.lint", args, ctx);
    return out ? out->structured : Json();
}

bool lintHasRule(const Json& j, const std::string& rule) {
    for (const auto& f : j["findings"].asArray())
        if (f["rule"].asString() == rule && f["severity"].asString() == "error") return true;
    return false;
}

std::vector<std::string> warningsOf(const std::vector<mgl::Diagnostic>& ds) {
    std::vector<std::string> w;
    for (const auto& d : ds)
        if (d.severity != mgl::Severity::Error) w.push_back(d.code + "|" + d.message);
    return w;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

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

}  // namespace

MG_TEST_MAIN_ARGS(mgl_validate_engine_preconditions_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: mgl_validate_engine_preconditions_check REPO_ROOT\n");
        return 2;
    }
    const fs::path root = argv[1];

    // US1: a bass register 7 semitones wide passes the generator-free stages but the bass engine refuses it.
    const std::string narrow = plan("C2..G2");
    EP_CHECK(generatorFreeOk(narrow));
    std::vector<mgl::Diagnostic> strict;
    EP_CHECK(!strictCompileOk(narrow, &strict) && hasError(strict, "mgl.compile.engine_failed"));
    const auto check = mgl::checkPlan(narrow);
    EP_CHECK(!check.ok());
    EP_CHECK(hasError(check.diagnostics, "mgl.compile.engine_failed"));
    EP_CHECK(check.preview && !check.preview->ok && hasError(check.preview->diagnostics, "mgl.compile.engine_failed"));
    // The CLI's `mgl validate` returns the exit class of the preview diagnostics: generation (6), not 0.
    EP_CHECK(mgl::cliExitCode(check.preview->diagnostics) == mgl::CliExit::Generation);
    bool namesReason = false;
    for (const auto& d : check.diagnostics)
        if (d.code == "mgl.compile.engine_failed" && d.message.find("octave") != std::string::npos) namesReason = true;
    EP_CHECK(namesReason);
    const Json narrowLint = lint(narrow);
    EP_CHECK(!narrowLint["ok"].asBool(true) && lintHasRule(narrowLint, "mgl.compile.engine_failed"));
    std::printf("narrow bass register refused: %s\n", check.diagnostics.back().message.c_str());

    // US2: the same plan with a one-octave register validates ok and compiles strictly.
    const std::string wide = plan("C2..C3");
    const auto wideCheck = mgl::checkPlan(wide);
    EP_CHECK(wideCheck.ok() && wideCheck.preview->ok);
    EP_CHECK(strictCompileOk(wide));
    EP_CHECK(!lintHasRule(lint(wide), "mgl.compile.engine_failed"));

    // US2: every guide example that passes the generator-free stages stays ok, keeps its warnings and compiles strictly.
    std::size_t guide = 0;
    std::vector<std::string> texts;
    for (const char* doc : {"docs/mgl/grammar.md", "tests/resources/generated/reference/mgl/model-reference.md"})
        for (auto& b : mglBlocks(readFile(root / doc))) texts.push_back(std::move(b));
    texts.push_back(readFile(root / "docs/samples/morning_canon.mgl"));
    for (const auto& t : texts) {
        if (!generatorFreeOk(t)) continue;
        const auto l = mgl::loadPlanSource(t);
        const auto before = mgl::previewCompile(*l.document);
        const auto after = mgl::checkPlan(t);
        if (!after.ok()) {
            std::printf("guide example refused: %s\n", after.diagnostics.empty() ? "" : after.diagnostics.back().code.c_str());
            EP_CHECK(after.ok());
        }
        EP_CHECK(warningsOf(after.preview->diagnostics) == warningsOf(before.diagnostics));
        EP_CHECK(strictCompileOk(t));
        ++guide;
    }
    EP_CHECK(guide >= 5);

    // US3: a patch note over a theme note of the same pitch: the compile refuses it with mgl.patch.overlap.
    EP_CHECK(generatorFreeOk(kOverlap));
    EP_CHECK(!strictCompileOk(kOverlap, &strict) && hasError(strict, "mgl.patch.overlap"));
    const auto overlap = mgl::checkPlan(kOverlap);
    EP_CHECK(!overlap.ok() && hasError(overlap.diagnostics, "mgl.patch.overlap"));
    EP_CHECK(mgl::cliExitCode(overlap.preview->diagnostics) == mgl::CliExit::Validation);
    const Json overlapLint = lint(kOverlap);
    EP_CHECK(!overlapLint["ok"].asBool(true) && lintHasRule(overlapLint, "mgl.patch.overlap"));

    std::printf("mgl_validate_engine_preconditions_check: OK guide=%zu\n", guide);
    return 0;
}
