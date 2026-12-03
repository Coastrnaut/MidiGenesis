// MG-549 Qt-free check of the render-fallback wording: a sentence exactly for accelerated -> software transitions, one
// plain reason text per decision reason, and the remote-session re-check interval.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/pianoroll/backend_select.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::roll;

namespace {
static_assert(kRemoteRecheckMs == 2000);

RenderProbe good() {
    RenderProbe p;
    p.moduleAvailable = true;
    p.contextCreated = true;
    p.glMajor = 4;
    p.glMinor = 6;
    p.renderer = "Test GPU";
    p.vendor = "Test";
    return p;
}
}  // namespace

MG_TEST_MAIN(pianoroll_render_fallback_check) {
    const BackendDecision accel = decideBackend(RenderPreference::On, good());
    CHECK(accel.path == RenderPath::Accelerated);
    RenderProbe lost = good();
    lost.contextLostBefore = true;
    RenderProbe remote = good();
    remote.remoteSession = true;
    const BackendDecision afterLoss = decideBackend(RenderPreference::On, lost);
    const BackendDecision afterRemote = decideBackend(RenderPreference::On, remote);
    const BackendDecision off = decideBackend(RenderPreference::Off, good());
    const std::string s1 = describeFallback(accel, afterLoss);
    const std::string s2 = describeFallback(accel, afterRemote);
    CHECK(s1 == "Piano roll drawing switched to software rendering: the graphics context was lost. Editing is unchanged.");
    CHECK(s2 == "Piano roll drawing switched to software rendering: a remote desktop session is active. Editing is unchanged.");
    // No sentence for anything else.
    CHECK(describeFallback(afterLoss, afterLoss).empty());   // software -> software
    CHECK(describeFallback(off, accel).empty());             // software -> accelerated
    CHECK(describeFallback(accel, accel).empty());           // unchanged
    // Turning acceleration off on purpose is not a fallback.
    CHECK(describeFallback(accel, off).empty());
    for (const char* r : {"context_lost", "remote_session", "no_context", "module_unavailable", "gl_too_old", "software_renderer"})
        CHECK(!fallbackReasonText(r).empty() && fallbackReasonText(r) != r);
    CHECK(fallbackReasonText("something_new") == "something_new");
    std::puts("pianoroll_render_fallback_check: OK");
    return 0;
}
