// MG-658: unit.mcp_mgl_registers_bounds, direct test of MG-638 FR-009 (the `mgl.registers` MCP tool has
// bounded input: MGL source of 1 to 262144 characters, 1 to 3 seeds, each 0..2147483647). Each bound is exercised at
// both edges through the built-in registry: one past the limit is refused with the registry's documented
// `mcp.tool.invalid_arguments` error naming the field (the planner never runs); the limit itself is accepted and the
// output conforms to the declared output schema. Qt-free (links mg_mcp, which is Qt-free), offline.
// Usage: r6_mcp_registers_bounds_check <tests/fixtures>
#include "mg_test_main.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "known_answer_fixture.h"
#include "midigenesis/mcp/schema_validator.h"
#include "midigenesis/mcp/tool_registry.h"

using namespace mg;

#define RB_CHECK(what, x) do { if (!(x)) { std::printf("r6_mcp_registers_bounds_check: FAIL [%s] %s (line %d)\n", what, #x, __LINE__); return 1; } } while (0)

namespace {

constexpr std::size_t kMaxSource = 262144;

Json seedsOf(const std::vector<std::int64_t>& v) {
    Json a = Json::array();
    for (auto s : v) a.push(Json(s));
    return a;
}

Json args(const std::string& source, const std::vector<std::int64_t>& seeds, bool withSeeds = true) {
    Json a = Json::object();
    a["source"] = Json(source);
    if (withSeeds) a["seeds"] = seedsOf(seeds);
    return a;
}

// "" when refused as documented (invalid arguments naming `field`), otherwise what happened.
std::string refusal(const mcp::ToolRegistry& reg, const Json& a, const std::string& field) {
    mcp::ToolContext ctx;
    auto r = reg.call("mgl.registers", a, ctx);
    if (!r) return "tool not found";
    if (!r->isError) return "accepted";
    if (r->text.rfind("mcp.tool.invalid_arguments", 0) != 0) return "error is not mcp.tool.invalid_arguments: " + r->text.substr(0, 120);
    for (const auto& e : r->structured["errors"].asArray())
        if (e["path"].asString().find(field) != std::string::npos) return {};
    return "no error names " + field + ": " + r->text.substr(0, 200);
}

// "" when accepted with schema-conforming output, otherwise what happened.
std::string accepted(const mcp::ToolRegistry& reg, const mcp::ToolSpec& spec, const Json& a) {
    mcp::ToolContext ctx;
    ctx.deadline = std::chrono::steady_clock::now() + std::chrono::minutes(5);
    auto r = reg.call("mgl.registers", a, ctx);
    if (!r) return "tool not found";
    if (r->isError) return "refused: " + r->text.substr(0, 200);
    if (!mcp::validate(spec.outputSchema, r->structured).empty()) return "output does not conform to the output schema";
    if (!r->structured["parseOk"].asBool(false)) return "plan did not parse";
    return {};
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_mcp_registers_bounds_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: r6_mcp_registers_bounds_check <tests/fixtures>\n");
        return 2;
    }
    const auto reg = mcp::builtinRegistry();
    const mcp::ToolSpec* spec = reg.find("mgl.registers");
    RB_CHECK("tool", spec != nullptr);
    RB_CHECK("tool", spec->sideEffect == mcp::SideEffect::ReadOnly);
    const std::string plan = r6ka::readFile(std::string(argv[1]) + "/mgl/register_planner/crowded.mgl");
    RB_CHECK("fixture", !plan.empty() && plan.size() < kMaxSource - 64);

    // the plan padded with a trailing line comment to exactly the limit, and one character past it
    std::string atLimit = plan;
    if (atLimit.back() != '\n') atLimit += '\n';
    atLimit += "// ";
    atLimit += std::string(kMaxSource - atLimit.size(), 'x');
    RB_CHECK("fixture", atLimit.size() == kMaxSource);
    const std::string overLimit = atLimit + "x";

    // MG-2591: the per-section arrays hold every section of a legal plan (no section count limit exists in MGL; the source
    // bound is the only one), so a plan with many sections still returns schema-conforming output, one row per section.
    {
        std::string many = "MGL 1\nKEY D_MINOR\nTEMPO 120\nMETER 4/4\n";
        for (int i = 0; i < 300; ++i) many += "SECTION S" + std::to_string(i) + " 1 BARS\n";
        many += "HARMONY main { Dm | Bb | F | C }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER E1..E2 }\n";
        const std::string ws = accepted(reg, *spec, args(many, {1}));
        RB_CHECK("300 sections", ws.empty() || (std::printf("  %s\n", ws.c_str()), false));
        mcp::ToolContext ctx;
        const auto r = reg.call("mgl.registers", args(many, {1}), ctx);
        RB_CHECK("300 sections", r && r->structured["sectionsBefore"].asArray().size() == 300 && r->structured["sectionsAfter"].asArray().size() == 300);
    }

    // refused one past each bound (source length 0 and 262145; 0 and 4 seeds; seed -1 and 2147483648)
    std::string why;
    RB_CHECK("source empty", (why = refusal(reg, args("", {1}), "source")).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("source 262145", (why = refusal(reg, args(overLimit, {1}), "source")).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seeds []", (why = refusal(reg, args(plan, {}), "seeds")).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seeds x4", (why = refusal(reg, args(plan, {1, 2, 3, 4}), "seeds")).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seed -1", (why = refusal(reg, args(plan, {-1}), "seeds")).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seed 2147483648", (why = refusal(reg, args(plan, {2147483648LL}), "seeds")).empty() || (std::printf("  %s\n", why.c_str()), false));

    // accepted at each bound (source of exactly 262144 characters; seed 0; seed 2147483647; 1 and 3 seeds)
    RB_CHECK("source 262144", (why = accepted(reg, *spec, args(atLimit, {0}))).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seed 2147483647", (why = accepted(reg, *spec, args(plan, {2147483647LL}))).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("seeds x3", (why = accepted(reg, *spec, args(plan, {1, 2, 3}))).empty() || (std::printf("  %s\n", why.c_str()), false));
    RB_CHECK("source 1 char", [&] {  // one character is inside the bound: not an invalid-arguments refusal
        mcp::ToolContext ctx;
        auto r = reg.call("mgl.registers", args("x", {1}), ctx);
        return r && !r->isError && !r->structured["parseOk"].asBool(true);
    }());

    std::printf("r6_mcp_registers_bounds_check: OK refused=6 accepted=4 (source 1..262144 chars, 1..3 seeds, 0..2147483647; "
                "mcp.tool.invalid_arguments; MG-638 FR-009)\n");
    return 0;
}
