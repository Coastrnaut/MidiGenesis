# Contract: rendering backend selection

```cpp
namespace mg::roll {
enum class RenderPreference : std::uint8_t { Off, Auto, On };
RenderPreference parseRenderPreference(std::string_view s);  // off/auto/on (any case); else Off
enum class RenderPath : std::uint8_t { Software, Accelerated };
struct RenderProbe { bool moduleAvailable = false; bool remoteSession = false; bool contextCreated = false;
                     int glMajor = 0, glMinor = 0; std::string renderer, vendor; bool contextLostBefore = false; };
bool isSoftwareRenderer(std::string_view renderer, std::string_view vendor);
struct BackendDecision { RenderPath path = RenderPath::Software; std::string reason; std::string text; };
BackendDecision decideBackend(RenderPreference pref, const RenderProbe& probe);
struct FrameStats { std::size_t n = 0; double median = 0, p95 = 0, max = 0, mean = 0; };
FrameStats summarize(std::vector<double> samplesMs);
}
namespace mg::gui {
mg::roll::RenderProbe probeRendering();  // real probe (module_unavailable build: moduleAvailable = false)
// LayeredRollWidget: setRenderPreference(RenderPreference, const RenderProbe* injected = nullptr),
// renderDecision(), renderPathText(), isAccelerated(), simulateContextLossForTest(); signal renderPathChanged().
}
```
