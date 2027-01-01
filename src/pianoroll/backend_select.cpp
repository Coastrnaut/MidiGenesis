// Layered piano roll render path selection and frame statistics (MG-429). Qt-free.
#include "midigenesis/pianoroll/backend_select.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <numeric>

namespace mg::roll {

namespace {
std::string lower(std::string_view s) {
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return char(std::tolower(c)); });
    return out;
}

BackendDecision software(const char* reason, const char* why) {
    BackendDecision d;
    d.path = RenderPath::Software;
    d.reason = reason;
    d.text = std::string("Software rendering (") + why + ")";
    return d;
}
}  // namespace

RenderPreference parseRenderPreference(std::string_view s) {
    const std::string v = lower(s);
    if (v == "auto") return RenderPreference::Auto;
    if (v == "on") return RenderPreference::On;
    return RenderPreference::Off;
}

const char* renderPreferenceName(RenderPreference p) {
    switch (p) {
        case RenderPreference::Auto: return "auto";
        case RenderPreference::On: return "on";
        case RenderPreference::Off: break;
    }
    return "off";
}

bool isSoftwareRenderer(std::string_view renderer, std::string_view vendor) {
    const std::string r = lower(renderer), v = lower(vendor);
    for (const char* k : {"gdi generic", "basic render driver", "llvmpipe", "softpipe", "swiftshader", "software rasterizer"})
        if (r.find(k) != std::string::npos) return true;
    return v.find("mesa") != std::string::npos && r.find("software") != std::string::npos;
}

BackendDecision decideBackend(RenderPreference pref, const RenderProbe& p) {
    if (p.glTurnedOff) return software("gl_turned_off", "OpenGL turned off at start");
    if (pref == RenderPreference::Off) return software("preference_off", "acceleration off");
    if (!p.moduleAvailable) return software("module_unavailable", "built without OpenGL widgets");
    if (p.remoteSession) return software("remote_session", "remote session");
    if (p.contextLostBefore) return software("context_lost", "the accelerated surface lost its context earlier");
    if (!p.contextCreated) return software("no_context", "no OpenGL context could be created");
    if (p.glMajor < kMinGlMajor)
        return software("gl_too_old", ("OpenGL " + std::to_string(p.glMajor) + "." + std::to_string(p.glMinor) + " is too old").c_str());
    if (pref == RenderPreference::Auto && isSoftwareRenderer(p.renderer, p.vendor))
        return software("software_renderer", ("OpenGL is a software renderer: " + p.renderer).c_str());
    BackendDecision d;
    d.path = RenderPath::Accelerated;
    d.reason = "accelerated";
    d.text = "Accelerated rendering (OpenGL " + std::to_string(p.glMajor) + "." + std::to_string(p.glMinor) + ", " + p.renderer + ")";
    return d;
}

std::string fallbackReasonText(std::string_view reason) {
    if (reason == "gl_turned_off") return "OpenGL was turned off at start";
    if (reason == "context_lost") return "the graphics context was lost";
    if (reason == "remote_session") return "a remote desktop session is active";
    if (reason == "no_context") return "no OpenGL context could be created";
    if (reason == "module_unavailable") return "OpenGL support is not built in";
    if (reason == "gl_too_old") return "the OpenGL version is too old";
    if (reason == "software_renderer") return "only a software OpenGL renderer is available";
    return std::string(reason);
}

std::string describeFallback(const BackendDecision& before, const BackendDecision& after) {
    if (before.path != RenderPath::Accelerated || after.path != RenderPath::Software || after.reason == "preference_off") return {};
    return "Piano roll drawing switched to software rendering: " + fallbackReasonText(after.reason) + ". Editing is unchanged.";
}

FrameStats summarize(std::vector<double> v) {
    FrameStats f;
    f.n = v.size();
    if (v.empty()) return f;
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    f.median = n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
    const std::size_t rank = std::size_t(std::ceil(0.95 * double(n)));
    f.p95 = v[std::max<std::size_t>(rank, 1) - 1];
    f.max = v.back();
    f.mean = std::accumulate(v.begin(), v.end(), 0.0) / double(n);
    return f;
}

}  // namespace mg::roll
