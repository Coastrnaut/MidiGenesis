# Implementation Plan: MG-2329 Packaged piano roll draws without OpenGL

**Branch**: `feat/spec-ahead-6` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A `--no-gl` start switch marks OpenGL as turned off for the process: the probe makes no context and the render decision is software with the new reason `gl_turned_off`, ahead of every other reason. A `--smoke-roll` start shows the window, puts a small built-in song in the Edit workspace's layered roll, waits up to 5 s for a painted frame and prints one line. The package check's launch plan adds `midigenesis_studio.exe --smoke-roll --no-gl` (GUI, expected 0).

## Technical Context

**Language/Version**: C++20; Qt-free decision (mg_core pianoroll), Qt Widgets studio, C++ repo tool (`mg_repo_check`)
**Primary Dependencies**: `roll::RenderProbe` / `decideBackend` (include/midigenesis/pianoroll/backend_select.h; src/pianoroll/backend_select.cpp:50-62 reason order, 66-74 reason texts), `gui::probeRendering` (src/gui/pianoroll_accel.cpp:44-68), `LayeredRollWidget::applyRenderDecision` (src/gui/pianoroll_raster.cpp:252-262; the constructor's default at 245-248), `main.cpp` smoke modes (src/gui/main.cpp:24-80), `StudioShell::switchTo(shell::Workspace::Edit)` and `layeredRoll()` (studio_shell.h:103, 188), `StudioDocument::setComposition` (document.h:75), package launch plan `kLaunch`/`kGui` (tools/repo_check/checks/check_package.cpp:74-87, 247-252)
**Testing**: tests/gui/test_layered_roll_accel.cpp (new slot), tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake (launch plan and start log now list the new start), tests/core_standalone/pianoroll_backend_check.cpp (core.pianoroll_backend, tests/pianoroll.cmake:224-228)
**Constraints**: no change without the switch (FR-005); mg_core stays Qt-free
**Scale/Scope**: about 3 h; no split

## Design

1. **Decision (Qt-free)**: `RenderProbe::glTurnedOff = false` (new, last field). `decideBackend` checks it first: `software("gl_turned_off", "OpenGL turned off at start")`, so it outranks `preference_off`. Reason text (backend_select.cpp:66-74): "OpenGL was turned off at start". The decision text reads "Software rendering (OpenGL turned off at start)". Every probe with the field false decides exactly as today.
2. **Process switch (src/gui/pianoroll_accel.h/.cpp)**: `void setOpenGlTurnedOff(bool)`, `bool openGlTurnedOff()`, and `int probeContextAttempts()` (incremented each time `probeRendering` tries `ctx.create()`; tests and the smoke line read it). With the switch, `probeRendering` returns `{glTurnedOff = true, remoteSession = isRemoteSession()}` and never creates a `QOpenGLContext` or `QOffscreenSurface`.
3. **Roll (src/gui/pianoroll_raster.cpp:252-262)**: `applyRenderDecision` sets `probe.glTurnedOff |= gui::openGlTurnedOff()` also for the Off preference (which today uses `RenderProbe{}`) and for injected probes, so the reason is stated whatever the preference. No GL surface is made, because the decision is software.
4. **Start (src/gui/main.cpp)**: `--no-gl` calls `setOpenGlTurnedOff(true)` before `MainWindow::launch`. `--smoke-roll` counts as a smoke start (no prompts, no journal offer). After the window shows it calls `studio->switchTo(Workspace::Edit)` and `document()->setComposition(smokeRollSong(), "smoke roll")`. The check lives in `runRollSmoke(StudioShell&, int)` in a new src/gui/roll_smoke.h/.cpp (in mg_gui by the glob at src/gui/CMakeLists.txt:1-2, so the GUI test calls it). main.cpp only parses the switches and calls it. Its built-in song has 2 tracks, 8 notes, 120 BPM and 4/4. It polls the roll's painted frame count every 100 ms for up to 5 s, then prints `piano roll: <software|accelerated> (<reason text>), frames <n>, contexts <k>` and exits 0 only when the path is software and n >= 1. Nothing is saved. No workspace folder is opened, so the start writes no song file.
5. **Frame count**: `LayeredRollWidget::paintedFrames()` (new; incremented at the end of `paintEvent`). The existing `roll::FrameStats` (backend_select.h:57-61) summarise timing samples and are not a per-widget counter, so they are not reused.
6. **Package check (tools/repo_check/checks/check_package.cpp)**: `kLaunch` gains `{"midigenesis_studio.exe", "--smoke-roll", "--no-gl"}`. `kGui` is keyed by program name, so `--no-gui` already leaves it out (line 252). Expected exit 0. The cap0270 driver's expected launch plan (line 55), its start log (line 131) and its planted-failure line stay valid. The new start is added to the first two.

## Song kinds and edit path

The start draws an in-memory song through `StudioDocument::setComposition` (the classic document path; no workspace is attached in the smoke start). No edit is made. Drawing is the same for song workspaces. Edits in a software-drawn roll keep their path (gesture -> `LayeredRollEditor::submit` -> `StudioDocument::apply` -> `roll::applyEdit`; in a song workspace the workspace service commit).

## Constitution Check

- Qt-free core: only a field and a reason are added to mg_core. PASS
- Offline: no network, no provider, no spend. PASS
- Stored songs replay unchanged; a start without the switch takes the old route. PASS
- Windows outputs: the package gains no file; the launch plan gains one start. PASS
- No metric rows. PASS

## Project Structure

```text
include/midigenesis/pianoroll/backend_select.h, src/pianoroll/backend_select.cpp
src/gui/pianoroll_accel.h/.cpp, src/gui/pianoroll_raster.h/.cpp, src/gui/main.cpp, src/gui/roll_smoke.h/.cpp (new)
docs/lab/engineering/release/packaging.md
tools/repo_check/checks/check_package.cpp
tests/gui/test_layered_roll_accel.cpp, tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake, tests/qt/CMakeLists.txt
```

## Complexity Tracking

None.
