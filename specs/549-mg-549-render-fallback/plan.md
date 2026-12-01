# Implementation Plan: MG-549 Render fallback

**Branch**: `549-mg-549-render-fallback` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Builds on MG-429 (`decideBackend`, `RollGlSurface`, context-loss fallback). Adds a Qt-free `describeFallback(before,
after)` sentence and `kRemoteRecheckMs = 2000`; a 2 s remote-session watch in `LayeredRollWidget` while the accelerated
path is active (reader injectable for tests); a `renderFallback(QString)` signal emitted once per accelerated -> software
transition; the roll's accessible description carries the path text; `MainWindow` posts the fallback as a polite alert
(`AlertKind::Rendering`). Tests prove that a drag spanning a simulated context loss commits the same edit as a raster
control and that selection, viewport and the accessible note list are unchanged, plus the remote-session watch and the
one-alert rule.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: mg_core pianoroll (backend_select), mg_gui (LayeredRollWidget, MainWindow, AlertCenter)
**Testing**: `core.pianoroll_render_fallback` (Qt-free wording/decision table), `test_render_fallback` (GUI, offscreen;
GL surface creation disabled by a test hook so the decision logic is exercised without a real context - labelled
simulated)
**Constraints**: no real GPU reset or RDP on this host; owner validation pending

## Constitution Check

| Principle | Status |
|---|---|
| II Core Qt-free | Pass (decision and wording in mg_core) |
| V Test-first | Pass |
| VI Honest | Pass (simulated loss/remote labelled; no GPU claim) |
| Accessibility | Pass (alert + accessible description) |

## Design

```cpp
// include/midigenesis/pianoroll/backend_select.h (MG-549 additions)
inline constexpr int kRemoteRecheckMs = 2000;
std::string fallbackReasonText(std::string_view reason);  // "the graphics context was lost", "a remote desktop session started", ...
// Empty unless `before` was accelerated and `after` is software.
std::string describeFallback(const BackendDecision& before, const BackendDecision& after);
```

LayeredRollWidget: `setRemoteSessionReaderForTest(std::function<bool()>)`, `setGlSurfaceEnabledForTest(bool)`,
`recheckRenderEnvironment()` (public; the 2 s timer calls it while accelerated), signal `renderFallback(QString)`;
`applyRenderDecision()` emits it when `describeFallback(old, new)` is not empty; accessible description includes
`decision_.text`. MainWindow: on the shell's layered roll `renderFallback` -> `alerts_->post(AlertKind::Rendering,
AlertLevel::Polite, text)`.

Remote-session detection (`pianoroll_accel.cpp`): `isRemoteSessionNow()` = SM_REMOTESESSION, else process session id
differs from `Terminal Server\GlassSessionId` (RemoteFX vGPU sessions report local through SM_REMOTESESSION, S817); used
by `probeRendering()` and the 2 s watch.

## Project Structure

```text
include/midigenesis/pianoroll/backend_select.h, src/pianoroll/backend_select.cpp
src/gui/pianoroll_raster.h/.cpp, src/gui/accessible_alerts.h/.cpp, src/gui/mainwindow.cpp
tests/core_standalone/pianoroll_render_fallback_check.cpp, tests/gui/test_render_fallback.cpp
docs/round3/research/render-fallback.md, .autonomy/evidence/MG-549/
```
