// MG-2380 (R8-107, extends MG-220). Mode "headroom" (backlog.r8_107.ac01): the output headroom statement for the request
// preview gives the tokens left after the estimated input, the fit and the shortfall, says "unknown" without a stated
// window (never a guessed number) and labels the input an estimate; planted fault: the MG-220 preview (input estimate
// only) is refused by the same assertions. Mode "schema" (backlog.r8_107.ac02): a compressed summary carries schema
// "midigenesis.context" version 1, and making a headroom statement leaves the summary byte-identical (nothing dropped).
// Registered in tests/privacy_provider.cmake. No network. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/orchestration/context_compression.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {
// The statement the feature requires for a stated window; returns a reason when it does not meet it.
const char* headroomProblem(const OutputHeadroom& h, std::int64_t left, bool fits, std::int64_t shortfall, const std::string& line) {
    if (!h.left || *h.left != left) return "tokens left missing or wrong";
    if (!h.fits || *h.fits != fits) return "fit missing or wrong";
    if (h.shortfall != shortfall) return "shortfall wrong";
    if (h.line != line) return "preview line wrong";
    if (h.line.find("estimated input") == std::string::npos) return "input not labelled an estimate";
    return nullptr;
}

int headroom() {
    const char* p = nullptr;
    p = headroomProblem(outputHeadroom(8000, 3000, 4000), 5000, true, 0,
                        "output headroom: 5000 of 8000 tokens left after an estimated input of 3000; the requested 4000 fit");
    if (p) { std::fprintf(stderr, "fit: %s\n", p); return 1; }
    p = headroomProblem(outputHeadroom(8000, 3000, 6000), 5000, false, 1000,
                        "output headroom: 5000 of 8000 tokens left after an estimated input of 3000; the requested 6000 do not fit (short by 1000)");
    if (p) { std::fprintf(stderr, "short: %s\n", p); return 1; }
    p = headroomProblem(outputHeadroom(8000, 9000, 500), 0, false, 500,
                        "output headroom: 0 of 8000 tokens left after an estimated input of 9000; the requested 500 do not fit (short by 500)");
    if (p) { std::fprintf(stderr, "over: %s\n", p); return 1; }
    // Unknown window: nothing guessed.
    for (std::optional<std::int64_t> w : {std::optional<std::int64_t>{}, std::optional<std::int64_t>{0}, std::optional<std::int64_t>{-5}}) {
        const auto u = outputHeadroom(w, 3000, 4000);
        CHECK(!u.window && !u.left && !u.fits && u.shortfall == 0);
        CHECK(u.line == "output headroom: unknown (no context window stated); estimated input 3000 tokens, requested 4000");
    }
    // No output limit: left known, fit unknown.
    const auto n = outputHeadroom(8000, 3000, 0);
    CHECK(n.left && *n.left == 5000 && !n.fits && n.shortfall == 0);
    CHECK(n.line == "output headroom: 5000 of 8000 tokens left after an estimated input of 3000; no output limit stated");
    // Planted fault: the MG-220 preview had only the input estimate, no headroom, even with a stated window.
    OutputHeadroom planted;
    planted.window = 8000;
    planted.estimatedInput = 3000;
    planted.requestedOutput = 4000;
    planted.line = "estimated input 3000 tokens";
    p = headroomProblem(planted, 5000, true, 0,
                        "output headroom: 5000 of 8000 tokens left after an estimated input of 3000; the requested 4000 fit");
    CHECK(p != nullptr);
    std::printf("mg2380_output_headroom_check: OK (headroom; planted MG-220 preview caught: %s)\n", p);
    return 0;
}

int schema() {
    Snapshot s;
    s.timeline.totalBars = 8;
    const ContextSummary before = compressContext(s, {});
    CHECK(before.ok());
    CHECK(before.context["schema"].asString() == "midigenesis.context");
    CHECK(before.context["version"].asInt() == 1);
    CHECK(before.text.find("\"schema\":\"midigenesis.context\"") != std::string::npos);
    const auto h = outputHeadroom(8000, static_cast<std::int64_t>(before.estimatedTokens), 1024);
    CHECK(h.left && h.fits && *h.fits);
    const ContextSummary after = compressContext(s, {});
    CHECK(after.text == before.text && after.omitted == before.omitted);
    std::printf("mg2380_output_headroom_check: OK (schema midigenesis.context v1)\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2380_output_headroom_check, int argc, char** argv) {
    const std::string mode = argc >= 2 ? argv[1] : "";
    if (mode == "headroom") return headroom();
    if (mode == "schema") return schema();
    std::fprintf(stderr, "usage: mg2380_output_headroom_check headroom|schema\n");
    return 2;
}
