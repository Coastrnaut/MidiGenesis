// MG-4121 (re-check of MG-1710): mgl.lint agrees with mgl.validate on "not ok". Both tools are called through the built-in
// MCP tool registry, as an MCP client calls them. Qt-free and offline.
//   named    (AC-1): an unknown engine, a theme that does not exist and a key with an unknown scale each lint ok false,
//                    with a finding for every validate error (its code, line and column, once).
//   fixtures (AC-2): over tests/fixtures/mgl/invalid/*.json and the inputs of semantic/cases.json, no plan that
//                    validate refuses lints ok.
//   valid    (AC-3): valid plans, and one plan that fails only in the engine stage, answer as the handler did before.
// Planted fault: todaysLint() is a copy of the handler's answer before MG-4121. It must answer ok for the three named
// plans and for at least one refused fixture, so the cases above can see the fault; a planted extra finding must show as
// a difference in `valid`.
// Usage: mgl_lint_validate_check <named|fixtures|valid> <tests/fixtures/mgl>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/diagnostic.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/song_flags.h"

using namespace mg;
namespace fs = std::filesystem;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const std::string kHead = "MGL 1\nCOMPOSITION \"Lint check\"\nPPQ 96\nTEMPO 100\n";
std::string basePlan(const std::string& key = "C_MAJOR", const std::string& theme = "T", const std::string& engine = "bass_octave") {
    return kHead + "KEY " + key + "\nMETER 4/4\nSECTION A 2 BARS\nHARMONY { C | G }\n"
           "THEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
           "TRACK MEL { ROLE lead; THEME " + theme + " }\nTRACK BASS { ENGINE " + engine + "; ROLE bass }\n";
}
// Fails only in the engine stage (MG-1258): a bass register under one octave (tests/mgl/engine_preconditions_check.cpp).
const std::string kEngineOnly =
    "MGL 1\nCOMPOSITION \"Register study\"\nKEY A_MINOR\nTEMPO 96\nMETER 4/4\n"
    "SECTION A 8 BARS { TYPE VERSE; ENERGY 0.4 }\nSECTION B 8 BARS { TYPE CHORUS; ENERGY 0.7 }\nHARMONY main { Am | F | C | G }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..G2 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";

Json call(const mcp::ToolRegistry& r, const char* tool, const std::string& source) {
    Json args = Json::object();
    args["source"] = Json(source);
    mcp::ToolContext ctx;
    const auto out = r.call(tool, args, ctx);
    if (!out || out->isError) return Json();
    return out->structured;
}

// The handler's structured answer before MG-4121 (src/mcp/tools/mgl_tools.cpp runLint at main ddf6e82066), for a plan
// that parses: the lint report, plus the engine stage only when the generator-free stages pass within the limits.
Json todaysLint(const std::string& source) {
    auto parsed = mgl::parseAny(source);
    if (!parsed.ok()) return Json();
    mgl::LintOptions lintOptions;
    lintOptions.engineCells = true;
    const auto report = mgl::lintPlan(*parsed.document, lintOptions);
    const Json j = mgl::lintReportJson(report);
    std::vector<mgl::Diagnostic> engine;
    std::vector<mgl::SongFlag> flags;
    if (const auto preview = mgl::previewCompile(*parsed.document); preview.ok && preview.estimate.withinLimits) {
        auto stage = mgl::runEngineStage(*parsed.document);
        engine = std::move(stage.errors);
        flags = std::move(stage.flags);
    }
    mgl::boundDiagnostics(engine, 100);
    Json findings = j["findings"];
    for (const auto& d : engine) {
        Json e = Json::object();
        e["rule"] = Json(d.code);
        e["severity"] = Json(mgl::severityName(d.severity));
        e["line"] = Json(d.location.line);
        e["column"] = Json(d.location.column);
        e["path"] = Json(d.path);
        e["message"] = Json(d.message);
        e["hint"] = Json(d.hint);
        e["track"] = Json(std::string());
        e["section"] = Json(std::string());
        e["theme"] = Json(std::string());
        findings.push(std::move(e));
    }
    const auto engineErrors = static_cast<std::int64_t>(engine.size());
    Json o = Json::object();
    o["ok"] = Json(j["ok"].asBool(false) && engineErrors == 0);
    o["parseOk"] = Json(true);
    o["errors"] = Json(j["errors"].asInt() + engineErrors);
    o["warnings"] = j["warnings"];
    o["findings"] = findings;
    o["rulesSkipped"] = j["rulesSkipped"];
    if (!flags.empty()) o["flags"] = mgl::songFlagsJson(flags);
    return o;
}

// The answer without the places that MG-4024 added to each finding (mgl.validate.place_same_in_cli_and_mcp checks those).
Json withoutPlaces(const Json& answer) {
    Json o = answer;
    Json findings = Json::array();
    for (const auto& f : answer["findings"].asArray()) {
        Json e = Json::object();
        for (const auto& [key, value] : f.asObject())
            if (key != "place") e[key] = value;
        findings.push(std::move(e));
    }
    o["findings"] = std::move(findings);
    return o;
}

bool isOk(const Json& j) { return j["ok"].isBool() && j["ok"].asBool(); }

// Every validate error has one lint finding with its code, line and column, severity "error".
std::string missingFindings(const Json& validate, const Json& lint) {
    std::string out;
    for (const auto& d : validate["diagnostics"].asArray()) {
        if (d["severity"].asString() != "error") continue;
        int n = 0;
        for (const auto& f : lint["findings"].asArray())
            n += f["rule"].asString() == d["code"].asString() && f["line"].asInt() == d["line"].asInt() &&
                 f["column"].asInt() == d["column"].asInt() && f["severity"].asString() == "error";
        if (n != 1) out += " " + d["code"].asString() + "@" + std::to_string(d["line"].asInt()) + " (" + std::to_string(n) + "x)";
    }
    return out;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

int named(const mcp::ToolRegistry& r) {
    struct Case { const char* name; std::string plan; };
    const std::vector<Case> cases = {{"unknown engine", basePlan("C_MAJOR", "T", "no_such_engine")},
                                     {"unknown theme", basePlan("C_MAJOR", "NOPE")},
                                     {"unknown scale", basePlan("D_LYDIAN_SHARP9")}};
    for (const auto& c : cases) {
        check(mgl::parseAny(c.plan).ok(), std::string(c.name) + ": the plan parses");
        const Json v = call(r, "mgl.validate", c.plan);
        const Json l = call(r, "mgl.lint", c.plan);
        check(v.isObject() && !isOk(v) && !v["diagnostics"].asArray().empty(), std::string(c.name) + ": validate refuses it");
        check(l.isObject() && !isOk(l) && l["errors"].asInt() >= 1,
              std::string(c.name) + ": lint ok false with errors (got " + l.dump().substr(0, 240) + ")");
        const std::string missing = missingFindings(v, l);
        check(missing.empty(), std::string(c.name) + ": validate errors without exactly one lint finding:" + missing);
        // Planted: today's handler passes this plan, so the case above sees the fault.
        check(isOk(todaysLint(c.plan)), std::string(c.name) + ": planted (today's handler) is not ok, so the fault is not shown");
    }
    if (failures) return 1;
    std::printf("mgl_lint_validate_check named: OK (3 of 3 refused plans lint not ok with validate's code and line; "
                "today's handler passed 3 of 3)\n");
    return 0;
}

int fixtures(const mcp::ToolRegistry& r, const fs::path& root) {
    std::vector<std::pair<std::string, std::string>> plans;
    for (const auto& e : fs::directory_iterator(root / "invalid")) {
        if (e.path().extension() != ".json" || e.path().filename() == "expected.json") continue;
        plans.emplace_back("invalid/" + e.path().filename().string(), readFile(e.path()));
    }
    auto manifest = Json::parse(readFile(root / "semantic" / "cases.json"));
    check(manifest.ok(), "semantic/cases.json reads");
    if (manifest.ok())
        for (const auto& c : manifest.value().asArray()) plans.emplace_back("semantic/" + c["name"].asString(), "MGL 1\n" + c["input"].asString());  // the cases leave the header out
    check(plans.size() >= 50, "at least 50 fixture plans (got " + std::to_string(plans.size()) + ")");
    int refused = 0, plantedOk = 0;
    for (const auto& [name, plan] : plans) {
        const Json v = call(r, "mgl.validate", plan);
        if (!v.isObject() || isOk(v)) continue;
        ++refused;
        const Json l = call(r, "mgl.lint", plan);
        check(l.isObject() && !isOk(l), name + ": validate refuses it but lint is ok");
        const Json t = todaysLint(plan);
        plantedOk += t.isObject() && isOk(t);
    }
    check(refused >= 30, "at least 30 fixtures refused by validate (got " + std::to_string(refused) + ")");
    check(plantedOk >= 1, "planted (today's handler): no refused fixture lints ok, so the set does not catch the fault");
    if (failures) return 1;
    std::printf("mgl_lint_validate_check fixtures: OK (0 of %d refused fixtures lint ok; today's handler: %d)\n", refused, plantedOk);
    return 0;
}

int valid(const mcp::ToolRegistry& r, const fs::path& root) {
    std::vector<std::pair<std::string, std::string>> plans = {{"base", basePlan()}};
    for (const char* dir : {"valid", "text"})
        for (const auto& e : fs::directory_iterator(root / dir))
            if (e.path().extension() == ".json" || e.path().extension() == ".mgl")
                plans.emplace_back(std::string(dir) + "/" + e.path().filename().string(), readFile(e.path()));
    check(plans.size() >= 6, "at least 6 valid plans (got " + std::to_string(plans.size()) + ")");
    int same = 0;
    for (const auto& [name, plan] : plans) {
        const Json v = call(r, "mgl.validate", plan);
        check(isOk(v), name + ": validate accepts it");
        const Json l = withoutPlaces(call(r, "mgl.lint", plan));
        const Json t = todaysLint(plan);
        const bool equal = l.isObject() && l.dump() == t.dump();
        check(equal, name + ": lint answer changed:\n  now " + l.dump().substr(0, 300) + "\n  was " + t.dump().substr(0, 300));
        same += equal;
    }
    // The plan that fails only in the engine stage answers as before (ok, errors, findings).
    const Json l = withoutPlaces(call(r, "mgl.lint", kEngineOnly));
    const Json t = todaysLint(kEngineOnly);
    check(!isOk(l) && l["errors"].asInt() == t["errors"].asInt() && l["findings"].dump() == t["findings"].dump(),
          "engine-stage plan: lint answer changed:\n  now " + l.dump().substr(0, 300) + "\n  was " + t.dump().substr(0, 300));
    // Planted: one extra finding on a valid plan's answer shows as a difference.
    Json planted = withoutPlaces(call(r, "mgl.lint", basePlan()));
    Json extra = Json::object();
    extra["rule"] = Json(std::string("planted"));
    planted["findings"].push(std::move(extra));
    check(planted.dump() != todaysLint(basePlan()).dump(), "planted: an extra finding was not seen as a difference");
    if (failures) return 1;
    std::printf("mgl_lint_validate_check valid: OK (%d of %zu valid plans and the engine-stage plan answer as before)\n", same,
                plans.size());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_validate_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: mgl_lint_validate_check <named|fixtures|valid> <tests/fixtures/mgl>\n");
        return 2;
    }
    const std::string which = argv[1];
    const fs::path root = argv[2];
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    if (which == "named") return named(registry);
    if (which == "fixtures") return fixtures(registry, root);
    if (which == "valid") return valid(registry, root);
    std::printf("unknown case '%s'\n", which.c_str());
    return 2;
}
