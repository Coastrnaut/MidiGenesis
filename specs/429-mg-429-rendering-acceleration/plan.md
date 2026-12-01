# Implementation Plan: MG-429 Rendering acceleration

**Branch**: `worktree-agent-a63a7935fad8c7b7e` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free core (`include/midigenesis/pianoroll/backend_select.h`, `src/pianoroll/backend_select.cpp`):
`RenderPreference {Off, Auto, On}`, `parseRenderPreference(string)`, `RenderProbe {moduleAvailable, remoteSession,
contextCreated, glMajor, glMinor, renderer, vendor, contextLostBefore}`, `isSoftwareRenderer(renderer, vendor)`
("GDI Generic", "Microsoft Basic Render Driver", "llvmpipe", "softpipe", "SwiftShader", "Mesa ... software"),
`BackendDecision {RenderPath path; std::string reason; std::string text;}` and `decideBackend(pref, probe)` with the
fixed reason order: preference_off, module_unavailable, remote_session, no_context, gl_too_old (< 2.0),
software_renderer, context_lost; `On` skips only the software_renderer rule (explicit opt-in may use a software GL).
Benchmark helpers: `FrameStats summarize(std::vector<double>)` (median, p95 nearest-rank, max, mean, n).
Qt (`src/gui/pianoroll_accel.h/.cpp`, compiled only when Qt6::OpenGLWidgets is found, `MG_HAVE_QT_OPENGL`):
`probeRendering()` (GetSystemMetrics(SM_REMOTESESSION); QOpenGLContext + QOffscreenSurface create, version, GL_RENDERER
/ GL_VENDOR), `RollGlSurface : QOpenGLWidget` (WA_TransparentForMouseEvents, no focus; paintGL opens a QPainter and
calls `paintDrawList(p, roll->currentDrawList())`; `aboutToBeDestroyed`/context invalid -> notifies the roll).
`LayeredRollWidget`: `setRenderPreference()`, `renderDecision()`, `renderPathText()`, `simulateContextLossForTest()`;
paintEvent paints raster only when no GL surface is active; on loss the surface is deleted (deferred) and the roll
repaints raster with the reason context_lost. Without OpenGL modules: probe reports module_unavailable.
Benchmark tool `tools/roll_render_bench.cpp` (`roll_render_bench`): builds 10k/50k/100k note fixture scenes at two zoom
levels, times buildDrawList + raster QImage paint (software) and, when a context exists, GL paint into a
QOpenGLFramebufferObject via QOpenGLPaintDevice with glFinish (accelerated); prints host description, per path
median/p95/max/mean over N frames. CTest `perf.roll_render_bench_smoke` runs it with a small N (smoke only).

## Technical Context

**Language/Version**: C++20 MSVC /W4 /WX; Qt 6.5+ (kit 6.11.1 local); Qt6::OpenGL + OpenGLWidgets optional.
**Testing**: `core.pianoroll_backend` (decision table for every reason and precedence, parse, software renderer
names, stats); `test_layered_roll_accel` (offscreen: forced decisions via injected probes; command log equality
between the raster paint and the GL surface's tee; hit tests identical at 10,000 points whatever the path; simulated
context loss keeps viewport/selection/gesture/proposal state and switches to raster; image comparison only on a real
platform with a context, otherwise reported "not available"). Native evidence: one run of `roll_render_bench` on this
host with the real platform plugin, logged with the probe.
**Constraints**: default Off; no network; the software path unchanged.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (Qt OpenGL modules of the same kit; optional) |
| II Qt-free core | Pass (decision + stats in mg_core) |
| VI Honest claims | Pass: only measured numbers of this host; remote desktop owner-pending |

## Project Structure

```text
include/midigenesis/pianoroll/backend_select.h, src/pianoroll/backend_select.cpp
src/gui/pianoroll_accel.h/.cpp, src/gui/pianoroll_raster.h/.cpp, src/gui/CMakeLists.txt (optional OpenGL link)
tools/roll_render_bench.cpp (tests/CMakeLists or pianoroll.cmake target), tests/core_standalone/pianoroll_backend_check.cpp
tests/gui/test_layered_roll_accel.cpp, docs/round3/research/rendering-acceleration.md; sources S666, S667
```

Artifacts: [research.md](research.md), [data-model.md](data-model.md), [contracts/backend-contract.md](contracts/backend-contract.md), [quickstart.md](quickstart.md).

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Child GL surface instead of subclassing the roll from QOpenGLWidget | Keeps one input/hit path and lets the roll switch paths at run time | Subclassing would duplicate the widget or force GL always |
