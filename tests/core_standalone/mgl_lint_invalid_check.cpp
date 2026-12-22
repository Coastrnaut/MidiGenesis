// MG-1710 (AC-2) backlog.cap_0255.ac02_mgl_lint_invalid_plan_not_ok: mgl.lint, called through the built-in MCP registry
// as an MCP client calls it, answers ok false with error findings (rule and line) for an unreadable plan and for a plan
// that reads but breaks a lint rule (two themes with one name), and ok true with no errors for a valid plan (control). Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/mcp/tool_registry.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
const char* kValid = "MGL 1\nCOMPOSITION \"Lint check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                     "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                     "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
// Reads, but breaks a lint rule: two themes share one name (lint.names.duplicate, an error).
const char* kRuleBreak = "MGL 1\nCOMPOSITION \"Lint check\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                         "SECTION A 2 BARS\nHARMONY { C | G }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                         "THEME T { MOTIF E5 G5 C6 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                         "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";
const char* kUnreadable = "MGL 1\nCOMPOSITION \"Lint check\"\nTRACK {\n";

Json lint(const mcp::ToolRegistry& r, const std::string& source, bool& isError) {
    Json args = Json::object();
    args["source"] = Json(source);
    mcp::ToolContext ctx;
    const auto out = r.call("mgl.lint", args, ctx);
    isError = !out || out->isError;
    return out ? out->structured : Json();
}

bool errorFindingsNamed(const Json& j) {
    if (!j["findings"].isArray() || j["findings"].asArray().empty()) return false;
    bool anyError = false;
    for (const auto& f : j["findings"].asArray()) {
        if (f["rule"].asString().empty() || !f["line"].isNumber()) return false;
        anyError = anyError || f["severity"].asString() == "error";
    }
    return anyError;
}
}  // namespace

MG_TEST_MAIN_ARGS(mgl_lint_invalid_check, int, char**) {
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    bool err = false;
    const Json bad = lint(registry, kUnreadable, err);
    check(!err, "unreadable: the tool answers (not a tool error)");
    check(bad["ok"].isBool() && !bad["ok"].asBool(), "unreadable: ok false");
    check(bad["parseOk"].isBool() && !bad["parseOk"].asBool(), "unreadable: parseOk false");
    check(bad["errors"].asInt() >= 1 && errorFindingsNamed(bad), "unreadable: error findings with rule and line");
    const Json engine = lint(registry, kRuleBreak, err);
    check(!err, "duplicate theme: the tool answers");
    check(engine["ok"].isBool() && !engine["ok"].asBool(), "duplicate theme: ok false (got " + engine.dump().substr(0, 200) + ")");
    check(engine["errors"].asInt() >= 1 && errorFindingsNamed(engine), "duplicate theme: error findings with rule and line");
    const Json good = lint(registry, kValid, err);
    check(!err && good["ok"].isBool() && good["ok"].asBool() && good["errors"].asInt() == 0, "valid plan: ok true, 0 errors");
    if (failures) return 1;
    std::printf("mgl_lint_invalid_check: OK (2 invalid plans not ok, valid plan ok)\n");
    return 0;
}
