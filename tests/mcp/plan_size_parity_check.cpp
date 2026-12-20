// MG-1709 (CAP-0254 AC-2): MCP half of backlog.cap_0254.ac02_plan_size_limit_parity. tests/mcp/plan_size_parity.cmake
// writes the plans and runs `midigenesis mgl validate|format` into WORK; this program sends the same plan bytes to the MCP
// tools mgl.validate and mgl.format through the native registry in process (input schema applied, as by the server) and
// requires: a plan is refused for size on the command line exactly when it is refused over MCP, the refusal text is the
// same on both paths and equals core::planTooLargeMessage(size), and a refused CLI call printed nothing, wrote no file and
// exited 5. Two planted runs (one side's limit moved by one byte) must each be reported as a mismatch, which proves the
// comparison can fail. Offline; no provider, no network.
//   plan_size_parity_check <work dir>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/plan_size.h"
#include "midigenesis/mcp/tool_registry.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + p.string());
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
std::string trimEnd(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

// One call's outcome as far as the size rule goes: refused for size or not, and the refusal text.
struct Outcome {
    bool sizeRefused = false;
    std::string message;
};

const std::string kCliPrefix = "error: ";
const std::string kToolPrefix = std::string(core::kPlanTooLargeCode) + ": ";

// CLI: refused for size when stderr is `error: <message>` naming the plan size limit.
Outcome cliOutcome(const fs::path& work, const std::string& name, std::vector<std::string>& problems) {
    const std::string err = trimEnd(slurp(work / (name + ".err")));
    Outcome o;
    if (err.rfind(kCliPrefix + "the MGL plan is ", 0) == 0) {
        o.sizeRefused = true;
        o.message = err.substr(kCliPrefix.size());
        const std::string rc = trimEnd(slurp(work / (name + ".rc")));
        if (rc != "5") problems.push_back(name + ": a size refusal exited " + rc + ", not 5");
        if (!slurp(work / (name + ".out")).empty()) problems.push_back(name + ": a size refusal printed on standard output");
    }
    return o;
}

// MCP: refused for size when the tool error's first line starts with the shared code.
Outcome mcpOutcome(const mcp::ToolRegistry& reg, const std::string& tool, const std::string& source) {
    mcp::ToolContext ctx;
    Json args = Json::object();
    args["source"] = Json(source);
    auto r = reg.call(tool, args, ctx);
    if (!r) throw std::runtime_error("unknown tool " + tool);
    Outcome o;
    const std::string first = r->text.substr(0, r->text.find('\n'));
    if (r->isError && first.rfind(kToolPrefix, 0) == 0) {
        o.sizeRefused = true;
        o.message = first.substr(kToolPrefix.size());
    }
    return o;
}

struct Call {
    std::string label;    // case and command, e.g. "over-limit validate"
    std::uintmax_t size;  // plan bytes
    Outcome cli, mcp;
};

// Mismatches between the two paths and against the shared rule; empty when they agree.
std::vector<std::string> compare(const std::vector<Call>& calls) {
    std::vector<std::string> bad;
    for (const auto& c : calls) {
        const bool expected = c.size > core::kMaxPlanBytes;
        if (c.cli.sizeRefused != c.mcp.sizeRefused)
            bad.push_back(c.label + ": the CLI " + (c.cli.sizeRefused ? "refused" : "accepted") + " what MCP " +
                          (c.mcp.sizeRefused ? "refused" : "accepted"));
        else if (c.cli.sizeRefused != expected)
            bad.push_back(c.label + ": both paths " + (expected ? "accepted" : "refused") + " a plan of " + std::to_string(c.size) + " bytes");
        else if (c.cli.sizeRefused && c.cli.message != c.mcp.message)
            bad.push_back(c.label + ": the messages differ:\n  CLI: " + c.cli.message + "\n  MCP: " + c.mcp.message);
        else if (c.cli.sizeRefused && c.cli.message != core::planTooLargeMessage(c.size))
            bad.push_back(c.label + ": the message is not the shared text: " + c.cli.message);
    }
    return bad;
}

// The outcome one side would give if its limit were `limit` instead of the shared one (planted mismatch).
Outcome shifted(std::uintmax_t size, std::uintmax_t limit) {
    Outcome o;
    if (size > limit) {
        o.sizeRefused = true;
        o.message = core::planTooLargeMessage(size);
    }
    return o;
}

int run(const fs::path& work) {
    const mcp::ToolRegistry reg = mcp::builtinRegistry();
    std::vector<std::string> problems;
    std::vector<Call> calls;
    for (const std::string c : {"at-limit", "over-limit", "multibyte"}) {
        const std::string plan = slurp(work / (c + ".mgl"));
        for (const std::string cmd : {"validate", "format"}) {
            Call call{c + " " + cmd, plan.size(), cliOutcome(work, c + "-" + cmd, problems), mcpOutcome(reg, "mgl." + cmd, plan)};
            calls.push_back(std::move(call));
        }
    }
    if (calls[0].size != core::kMaxPlanBytes || calls[2].size != core::kMaxPlanBytes + 1)
        problems.push_back("the at-limit and over-limit plans are not 262144 and 262145 bytes");
    // The --out form: refused like the others, and no file written.
    const Outcome out = cliOutcome(work, "over-limit-format-out", problems);
    if (!out.sizeRefused) problems.push_back("over-limit format --out was not refused for size");
    if (fs::exists(work / "over-limit-formatted.mgl")) problems.push_back("over-limit format --out wrote its output file");

    for (const auto& m : compare(calls)) problems.push_back(m);

    // Planted mismatches: the CLI's limit one byte lower, then MCP's one byte higher. Each must be caught.
    int caught = 0;
    {
        auto planted = calls;
        for (auto& c : planted) c.cli = shifted(c.size, core::kMaxPlanBytes - 1);
        caught += compare(planted).empty() ? 0 : 1;
    }
    {
        auto planted = calls;
        for (auto& c : planted) c.mcp = shifted(c.size, core::kMaxPlanBytes + 1);
        caught += compare(planted).empty() ? 0 : 1;
    }
    if (caught != 2) problems.push_back("a planted one-byte limit change was not reported (" + std::to_string(caught) + "/2 caught)");

    for (const auto& p : problems) std::printf("PARITY FAIL %s\n", p.c_str());
    if (!problems.empty()) {
        std::printf("plan_size_parity_check: %zu failure(s)\n", problems.size());
        return 1;
    }
    std::printf("plan_size_parity_check: OK (3 cases, %zu calls, planted mismatches caught %d/2)\n", calls.size() * 2, caught);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(plan_size_parity_check, int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: plan_size_parity_check <work dir>\n");
        return 2;
    }
    try {
        return run(argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
