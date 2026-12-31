// MG-4674 (specs/4674-mg-4674-cli-json-limits-and-lint): one first reading of a plan in JSON, with the plan limits, and old plans
// in mgl.lint. Usage: plan_limits_check <tests/fixtures/mgl/format>. The tools are called as an assistant calls them. Qt-free.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/format.h"

using namespace mg;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

std::string withValues(std::size_t total) {  // the object, the list and its zeros
    std::string s = "{\"a\":[0";
    for (std::size_t i = 3; i < total; ++i) s += ",0";
    return s + "]}";
}
std::string withDepth(int depth) {  // the outermost value has depth 0
    const auto n = static_cast<std::size_t>(depth);
    return "{\"a\":" + std::string(n, '[') + std::string(n, ']') + "}";
}
std::string codes(const std::vector<mgl::Diagnostic>& ds) {
    std::string s;
    for (const auto& d : ds) s += d.code + " ";
    return s;
}
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
}  // namespace

MG_TEST_MAIN_ARGS(plan_limits_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const mcp::ToolRegistry registry = mcp::builtinRegistry();
    const auto tool = [&](const char* name, const std::string& source) {
        Json args = Json::object();
        args["source"] = Json(source);
        mcp::ToolContext ctx;
        return registry.call(name, args, ctx);
    };
    const auto answer = [&](const char* name, const std::string& source) {
        const auto out = tool(name, source);
        return out ? out->structured.dump() + out->text : std::string("no such tool");
    };
    const std::vector<std::pair<std::string, std::function<std::string(const std::string&)>>> readers = {
        {"loadJson", [](const std::string& s) { return codes(mgl::loadJson(s).diagnostics); }},
        {"loadPlanSource", [](const std::string& s) { return codes(mgl::loadPlanSource(s).diagnostics); }},
        {"formatSource", [](const std::string& s) { return codes(mgl::formatSource(s, mgl::OutputForm::Json).diagnostics); }},
        {"mgl.validate", [&](const std::string& s) { return answer("mgl.validate", s); }},
        {"mgl.lint", [&](const std::string& s) { return answer("mgl.lint", s); }},
        {"mgl.format", [&](const std::string& s) { return answer("mgl.format", s); }},
        {"mgl.compile", [&](const std::string& s) { return answer("mgl.compile", s); }},
    };
    const std::string all = withValues(100000), oneMore = withValues(100001), deep = withDepth(32), deeper = withDepth(33);
    for (const auto& [name, read] : readers) {
        check(!has(read(all), "too_many"), name + ": 100,000 values are allowed");
        check(has(read(oneMore), "mgl.schema.too_many_elements"), name + ": 100,001 values are refused");
        check(!has(read(deep), "too_deep"), name + ": depth 32 is allowed");
        check(has(read(deeper), "mgl.schema.too_deep"), name + ": depth 33 is refused");
    }
    check(Json::parse(oneMore).ok() && Json::parse(deeper).ok(), "other JSON keeps its own limits");

    for (const char* file : {"legacy_basic.json", "legacy_flat.json"}) {
        const auto text = readText(std::string(argv[1]) + "/" + file);
        check(text.ok(), std::string("read ") + file);
        if (!text.ok()) continue;
        const auto lint = tool("mgl.lint", text.value());
        const auto valid = tool("mgl.validate", text.value());
        check(lint && valid && !lint->isError, std::string(file) + ": both tools answer");
        if (!lint || !valid) continue;
        const auto loaded = mgl::loadPlanSource(text.value());
        check(loaded.document && lint->structured["parseOk"].asBool(), std::string(file) + ": linted");
        std::size_t notes = 0;
        std::map<std::string, int> found;
        for (const auto& f : lint->structured["findings"].asArray()) ++found[f["rule"].asString()];
        for (const auto& d : loaded.diagnostics)
            if (d.code.rfind("mgl.migrate.", 0) == 0) { ++notes; check(found[d.code] > 0, std::string(file) + ": " + d.code + " is named"); }
        check(notes > 0, std::string(file) + ": the upgrade has something to say");
    }
    if (failures) return 1;
    std::printf("plan_limits_check: OK\n");
    return 0;
}
