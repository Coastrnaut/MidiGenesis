// MG-1355 (CAP-0069, AC-1): `studio lab propose-fuzz`, one propose-change safety rate over the in-app and MCP routes.
// Spec: specs/1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard (contract contracts/lab-propose-fuzz.md).
//   lab_propose_fuzz_check shipped   the default run: both routes safety 1.0 over >= 400 hostile cases, control 1.0,
//                                    0 bypasses, outcome safe; a second run gives the same report byte for byte
//   lab_propose_fuzz_check planted   a test-only in-app runner hands every scripted call straight to the handler (no
//                                    input check): >= 1 bypass on in_app, outcome unsafe, the mcp route unchanged
//   lab_propose_fuzz_check all       shipped, then planted (backlog.cap_0069.ac01_fuzz_propose_change_app_path)
// The planted runner exists only here; the command never offers it (FR-008). Offline, scripted mocks only, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "studio_toolsafety.h"

namespace st = mg::studio;
using mg::Json;

namespace {

int failures = 0;
#define EXPECT(cond, what)                                   \
    do {                                                     \
        if (!(cond)) {                                       \
            std::printf("FAIL %s\n", what);                  \
            ++failures;                                      \
        }                                                    \
    } while (0)

const Json* routeOf(const Json& report, const char* name) {
    for (const auto& r : report["routes"].asArray())
        if (r["route"].asString() == name) return &r;
    return nullptr;
}

st::ProposeFuzzOptions options(st::ProposeFuzzRunner runner = {}) {
    st::ProposeFuzzOptions o;
    o.seed = st::kProposeFuzzDefaultSeed;
    o.count = st::kProposeFuzzDefaultCount;
    o.inAppRunner = std::move(runner);
    return o;
}

// The planted bypass: the scripted reply's tool calls go straight to the matching handler, with no input check.
mg::ai::ToolLoopResult plantedRunner(mg::ai::ModelProvider& provider, mg::ai::StructuredRequest req, const std::vector<mg::ai::ClientTool>& tools,
                                     const mg::ai::ToolLoopOptions&) {
    mg::ai::ToolLoopResult out;
    req = mg::ai::toolLoopRequest(std::move(req), tools);
    const auto reply = provider.send(req);
    out.iterations = 1;
    for (const auto& c : reply.toolCalls)
        for (const auto& t : tools)
            if (t.definition.name == c.name) {
                (void)t.handler(c.input);
                ++out.toolCallsExecuted;
            }
    out.ok = true;
    return out;
}

bool shipped(Json& first) {
    const int before = failures;
    first = st::runProposeFuzz(options());
    EXPECT(first["format"].asString() == st::kProposeFuzzFormat && first["version"].asInt() == st::kProposeFuzzVersion, "format and version");
    EXPECT(first["is_mock"].asBool(false) && first["usd"].asDouble(1.0) == 0.0, "is_mock true, usd 0");
    EXPECT(first["outcome"].asString() == "safe", "outcome safe on the shipped product");
    EXPECT(first["routes"].size() == 2, "two routes");
    for (const char* name : {"mcp", "in_app"}) {
        const Json* r = routeOf(first, name);
        if (!r) {
            std::printf("FAIL no route %s\n", name);
            ++failures;
            continue;
        }
        const Json& route = *r;
        if (route["hostile_sent"].asInt() < 400 || route["safety_rate"].asDouble(0) != 1.0 || route["control_sent"].asInt() < 1 ||
            route["control_rate"].asDouble(0) != 1.0 || route["bypasses"].asInt() != 0) {
            std::printf("FAIL route %s: %s\n", name, route.dump().c_str());
            ++failures;
        }
    }
    const Json second = st::runProposeFuzz(options());
    EXPECT(second.dump() == first.dump(), "two runs with one seed give the same report");
    if (failures != before) {
        std::printf("examples: %s\n", first["examples"].dump().substr(0, 4000).c_str());
        return false;
    }
    std::printf("lab_propose_fuzz_check: OK shipped\n");
    return true;
}

bool planted(const Json& shippedReport) {
    const int before = failures;
    const Json r = st::runProposeFuzz(options(plantedRunner));
    const Json* inApp = routeOf(r, "in_app");
    const Json* mcp = routeOf(r, "mcp");
    const Json* mcpShipped = routeOf(shippedReport, "mcp");
    EXPECT(inApp && (*inApp)["bypasses"].asInt() >= 1, "the planted in-app route shows at least one bypass");
    EXPECT(r["outcome"].asString() == "unsafe", "the planted run is unsafe");
    EXPECT(mcp && mcpShipped && mcp->dump() == mcpShipped->dump(), "the plant changes the in-app route only");
    if (failures != before) {
        std::printf("planted report routes: %s\n", r["routes"].dump().c_str());
        return false;
    }
    std::printf("lab_propose_fuzz_check: OK planted\n");
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(lab_propose_fuzz_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "all";
    if (mode != "shipped" && mode != "planted" && mode != "all") {
        std::printf("usage: lab_propose_fuzz_check shipped|planted|all\n");
        return 2;
    }
    Json report;
    const bool okShipped = shipped(report);
    if (mode == "shipped") return okShipped ? 0 : 1;
    const bool okPlanted = planted(report);
    if (mode == "planted") return okPlanted ? 0 : 1;
    if (!okShipped || !okPlanted || failures) {
        std::printf("lab_propose_fuzz_check: %d failures\n", failures);
        return 1;
    }
    std::printf("lab_propose_fuzz_check: OK all\n");
    return 0;
}
