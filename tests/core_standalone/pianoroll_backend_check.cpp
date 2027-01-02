// Qt-free layered piano roll render-path selection check (MG-429): links only mg_core; runs in every preset.
// Acceptance: same hit testing and output semantics; GPU failure/remote desktop fallback tested.
// - decideBackend: every refusal reason with its precedence over all 2^k combinations of failure flags, preference
//   parsing, Auto vs On for software renderers, texts;
// - isSoftwareRenderer: known software renderer identifications and hardware examples;
// - summarize: median / nearest-rank p95 / max / mean against a sorted-vector oracle.
#include "mg_test_main.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/backend_select.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::roll;

static_assert(kMinGlMajor == 2);

namespace {

RenderProbe good() {
    RenderProbe p;
    p.moduleAvailable = true;
    p.contextCreated = true;
    p.glMajor = 4;
    p.glMinor = 6;
    p.renderer = "NVIDIA GeForce RTX 4070/PCIe/SSE2";
    p.vendor = "NVIDIA Corporation";
    return p;
}

std::string expected(RenderPreference pref, const RenderProbe& p) {
    if (pref == RenderPreference::Off) return "preference_off";
    if (!p.moduleAvailable) return "module_unavailable";
    if (p.remoteSession) return "remote_session";
    if (p.contextLostBefore) return "context_lost";
    if (!p.contextCreated) return "no_context";
    if (p.glMajor < kMinGlMajor) return "gl_too_old";
    if (pref == RenderPreference::Auto && isSoftwareRenderer(p.renderer, p.vendor)) return "software_renderer";
    return "accelerated";
}

int decisions() {
    int cases = 0;
    std::vector<std::string> reasons;
    for (RenderPreference pref : {RenderPreference::Off, RenderPreference::Auto, RenderPreference::On}) {
        for (int mask = 0; mask < 64; ++mask) {
            RenderProbe p = good();
            if (mask & 1) p.moduleAvailable = false;
            if (mask & 2) p.remoteSession = true;
            if (mask & 4) p.contextCreated = false;
            if (mask & 8) { p.glMajor = 1; p.glMinor = 1; }
            if (mask & 16) { p.renderer = "GDI Generic"; p.vendor = "Microsoft Corporation"; }
            if (mask & 32) p.contextLostBefore = true;
            const BackendDecision d = decideBackend(pref, p);
            const std::string want = expected(pref, p);
            CHECK(d.reason == want);
            CHECK((d.path == RenderPath::Accelerated) == (want == "accelerated"));
            CHECK(!d.text.empty());
            if (d.path == RenderPath::Software) CHECK(d.text.rfind("Software rendering (", 0) == 0);
            // MG-2329: with OpenGL turned off for the start, that reason comes before every other one.
            RenderProbe off = p;
            off.glTurnedOff = true;
            const BackendDecision turnedOff = decideBackend(pref, off);
            CHECK(turnedOff.path == RenderPath::Software && turnedOff.reason == "gl_turned_off");
            CHECK(turnedOff.text == "Software rendering (OpenGL turned off at start)");
            reasons.push_back(d.reason);
            ++cases;
        }
    }
    std::sort(reasons.begin(), reasons.end());
    reasons.erase(std::unique(reasons.begin(), reasons.end()), reasons.end());
    CHECK(reasons.size() == 8);  // 7 refusal reasons + accelerated: every condition is reachable
    // Fixed texts.
    RenderProbe remote = good();
    remote.remoteSession = true;
    CHECK(decideBackend(RenderPreference::Auto, remote).text == "Software rendering (remote session)");
    CHECK(decideBackend(RenderPreference::Off, good()).text == "Software rendering (acceleration off)");
    CHECK(decideBackend(RenderPreference::On, good()).text == "Accelerated rendering (OpenGL 4.6, NVIDIA GeForce RTX 4070/PCIe/SSE2)");
    RenderProbe sw = good();
    sw.renderer = "llvmpipe (LLVM 15.0.7, 256 bits)";
    sw.vendor = "Mesa";
    CHECK(decideBackend(RenderPreference::Auto, sw).reason == "software_renderer");
    CHECK(decideBackend(RenderPreference::On, sw).path == RenderPath::Accelerated);  // explicit opt-in
    CHECK(fallbackReasonText("gl_turned_off") == "OpenGL was turned off at start");
    // Parsing.
    CHECK(parseRenderPreference("off") == RenderPreference::Off);
    CHECK(parseRenderPreference("AUTO") == RenderPreference::Auto);
    CHECK(parseRenderPreference("On") == RenderPreference::On);
    CHECK(parseRenderPreference("") == RenderPreference::Off);
    CHECK(parseRenderPreference("gpu") == RenderPreference::Off);
    CHECK(std::string(renderPreferenceName(RenderPreference::Auto)) == "auto");
    std::printf("decisions: %d cases, %zu distinct outcomes\n", cases, reasons.size());
    return 0;
}

int softwareRenderers() {
    CHECK(isSoftwareRenderer("GDI Generic", "Microsoft Corporation"));
    CHECK(isSoftwareRenderer("Microsoft Basic Render Driver", "Microsoft Corporation"));
    CHECK(isSoftwareRenderer("llvmpipe (LLVM 12.0.0, 256 bits)", "Mesa/X.org"));
    CHECK(isSoftwareRenderer("softpipe", "VMware, Inc."));
    CHECK(isSoftwareRenderer("Google SwiftShader", "Google Inc."));
    CHECK(!isSoftwareRenderer("NVIDIA GeForce RTX 4070/PCIe/SSE2", "NVIDIA Corporation"));
    CHECK(!isSoftwareRenderer("AMD Radeon(TM) Graphics", "ATI Technologies Inc."));
    CHECK(!isSoftwareRenderer("Intel(R) UHD Graphics 770", "Intel"));
    CHECK(!isSoftwareRenderer("", ""));
    return 0;
}

int stats() {
    CHECK(summarize({}).n == 0);
    std::uint64_t s = 42;
    for (int k = 1; k <= 200; ++k) {
        std::vector<double> v;
        for (int i = 0; i < k; ++i) {
            s = s * 6364136223846793005ULL + 1442695040888963407ULL;
            v.push_back(double(s >> 40) / 1000.0);
        }
        const FrameStats f = summarize(v);
        std::vector<double> o = v;
        std::sort(o.begin(), o.end());
        const double median = o.size() % 2 ? o[o.size() / 2] : (o[o.size() / 2 - 1] + o[o.size() / 2]) / 2.0;
        const std::size_t rank = std::size_t(std::ceil(0.95 * double(o.size())));
        double mean = 0;
        for (double x : o) mean += x;
        mean /= double(o.size());
        CHECK(f.n == o.size());
        CHECK(f.median == median);
        CHECK(f.p95 == o[rank - 1]);
        CHECK(f.max == o.back());
        CHECK(std::fabs(f.mean - mean) < 1e-9 * std::max(1.0, mean));
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(pianoroll_backend_check) {
    if (decisions() != 0) return 1;
    if (softwareRenderers() != 0) return 1;
    if (stats() != 0) return 1;
    std::printf("pianoroll_backend_check: OK\n");
    return 0;
}
