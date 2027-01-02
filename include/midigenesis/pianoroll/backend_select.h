#pragma once
// Layered piano roll: render path selection and frame statistics (MG-429). Qt-free, part of mg_core.
// The roll always has the software (raster QPainter) path. An accelerated (QOpenGLWidget) presentation of the same
// draw list is optional: decideBackend() turns a preference (Off by default) and a probe of the running system into a
// path and a stated reason. Remote sessions, missing modules or contexts, old GL, software-only renderers (for Auto)
// and an earlier context loss all keep the software path. Hit testing never depends on the path.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mg::roll {

enum class RenderPreference : std::uint8_t { Off, Auto, On };
RenderPreference parseRenderPreference(std::string_view s);  // "off" / "auto" / "on" in any case; anything else -> Off
const char* renderPreferenceName(RenderPreference p);        // "off", "auto", "on"

enum class RenderPath : std::uint8_t { Software, Accelerated };

struct RenderProbe {
    bool moduleAvailable = false;  // built with the Qt OpenGL widgets module
    bool remoteSession = false;    // Windows remote session (SM_REMOTESESSION)
    bool contextCreated = false;   // an OpenGL context could be created and made current
    int glMajor = 0, glMinor = 0;
    std::string renderer, vendor;  // GL_RENDERER / GL_VENDOR
    bool contextLostBefore = false;  // an accelerated surface lost its context earlier in this session
    bool glTurnedOff = false;        // MG-2329: OpenGL is turned off for the whole start (--no-gl)
};

inline constexpr int kMinGlMajor = 2;

// GDI Generic, Microsoft Basic Render Driver, llvmpipe, softpipe, SwiftShader, Mesa software rasterizers.
bool isSoftwareRenderer(std::string_view renderer, std::string_view vendor);

struct BackendDecision {
    RenderPath path = RenderPath::Software;
    // gl_turned_off, preference_off, module_unavailable, remote_session, no_context, gl_too_old, software_renderer, context_lost,
    // or "accelerated" when the accelerated path is chosen.
    std::string reason = "preference_off";
    std::string text;  // "Software rendering (remote session)" / "Accelerated rendering (OpenGL 4.6, <renderer>)"
    bool operator==(const BackendDecision&) const = default;
};

// Reason precedence: gl_turned_off, preference_off, module_unavailable, remote_session, context_lost, no_context, gl_too_old,
// software_renderer (Auto only: On accepts a software GL renderer as an explicit choice).
BackendDecision decideBackend(RenderPreference pref, const RenderProbe& probe);

// MG-549 render fallback. While the accelerated path is in use the roll re-reads the remote-session state every
// kRemoteRecheckMs. A transition from the accelerated to the software path (not a deliberate switch to Off) is told to
// the person once: "Piano roll drawing switched to software rendering: <reason text>. Editing is unchanged."
inline constexpr int kRemoteRecheckMs = 2000;
// Plain text of a decision reason ("the graphics context was lost", ...); unknown reasons are returned unchanged.
std::string fallbackReasonText(std::string_view reason);
// The sentence for an accelerated -> software transition; empty for every other pair and for reason preference_off.
std::string describeFallback(const BackendDecision& before, const BackendDecision& after);

struct FrameStats {
    std::size_t n = 0;
    double median = 0, p95 = 0, max = 0, mean = 0;  // milliseconds; p95 by nearest rank
};
FrameStats summarize(std::vector<double> samplesMs);

}  // namespace mg::roll
