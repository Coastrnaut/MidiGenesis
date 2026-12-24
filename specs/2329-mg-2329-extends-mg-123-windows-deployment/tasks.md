# Tasks: MG-2329 Packaged piano roll draws without OpenGL

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/start-switches.md
**Tests**: required (backlog.r8_056.ac01 and the planted faults below).

**CTest regex** (cycle-time rule 2, after the final `git merge main`):
`^(backlog\.r8_056\.ac01|backlog\.cap_0270\.ac05_packaged_start_smoke|test_layered_roll_accel|test_render_fallback|core\.pianoroll_backend)$`
The change touches tests/ and CMake files, so `ctest --preset agent-ninja-product` also runs.

**Planted faults** (each one must make the named test fail; revert after checking):
- PF-1 (MG-123 as passed): remove the `--smoke-roll --no-gl` entry from `kLaunch` in tools/repo_check/checks/check_package.cpp. backlog.cap_0270.ac05_packaged_start_smoke fails on the launch plan and the start log. At MG-123 as passed, backlog.r8_056.ac01 fails too, because `--no-gl` and `runRollSmoke` do not exist there.
- PF-2: `applyRenderDecision` drops `probe.glTurnedOff |= gui::openGlTurnedOff()`. backlog.r8_056.ac01 fails, because with the preference On and a GL-capable injected probe the reason is not `gl_turned_off`.
- PF-3: `probeRendering` ignores the switch and still calls `ctx.create()`. backlog.r8_056.ac01 fails, because `probeContextAttempts()` is not 0.
- PF-4: `--smoke-roll` exits 0 without waiting for a frame. backlog.r8_056.ac01 fails, because the smoke helper with a roll that never paints must return 1.
- PF-5: `decideBackend` checks `glTurnedOff` after `preference_off`. core.pianoroll_backend fails on the new precedence case.
- PF-6: the switch defaults to on. test_layered_roll_accel `softwareIsDefault` fails, because it asserts reason `preference_off` (test_layered_roll_accel.cpp:89; FR-005).

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/pianoroll/backend_select.h, src/pianoroll/backend_select.cpp:48-75, src/gui/pianoroll_accel.cpp:44-68, src/gui/pianoroll_raster.cpp:240-262, src/gui/main.cpp:24-80, tools/repo_check/checks/check_package.cpp:74-87 and 240-260, tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake:50-135 and tests/repo_check/drivers/package_standin.cpp:34-48 (the stand-in logs any arguments and returns 0 for the studio, so it needs no change). Record any line drift in the commit message.

## Phase 2: Foundational (Qt-free decision)

- [ ] T002 Add `bool glTurnedOff = false;` as the last field of `RenderProbe` in include/midigenesis/pianoroll/backend_select.h. In src/pianoroll/backend_select.cpp make `decideBackend` return `software("gl_turned_off", "OpenGL turned off at start")` before the `preference_off` check (data-model.md: "It comes first in the precedence"). Add the reason text "OpenGL was turned off at start" to the reason-text function at lines 66-74.
- [ ] T003 [P] In tests/core_standalone/pianoroll_backend_check.cpp add cases: glTurnedOff with each of Off, Auto and On, and with a fully capable probe, gives software with reason `gl_turned_off`. The same probes with glTurnedOff false give exactly the decisions they gave before the change (compare with the existing expectations). This covers PF-5.

## Phase 3: User Story 1 - The installed piano roll draws without OpenGL (P1)

**Goal**: FR-001..FR-005. **Independent test**: `midigenesis_studio --smoke-roll --no-gl` prints the software line and exits 0.

- [ ] T004 [US1] src/gui/pianoroll_accel.h/.cpp: add `void setOpenGlTurnedOff(bool)`, `bool openGlTurnedOff()` and `int probeContextAttempts()` (and a test-only reset). When the switch is on, `probeRendering` returns `RenderProbe p; p.remoteSession = isRemoteSession(); p.glTurnedOff = true;` before any `QOpenGLContext` or `QOffscreenSurface` is made. Otherwise it increments the counter before `ctx.create()`. A build without MG_HAVE_QT_OPENGL accepts the switch the same way.
- [ ] T005 [US1] src/gui/pianoroll_raster.h/.cpp: in `applyRenderDecision` (lines 252-262) set `probe.glTurnedOff |= gui::openGlTurnedOff()` for every preference, including the Off branch that today passes `RenderProbe{}`, and for injected probes. Add `int paintedFrames() const` and increment it at the end of `LayeredRollWidget::paintEvent`.
- [ ] T006 [US1] src/gui/main.cpp: parse `--no-gl` (call `setOpenGlTurnedOff(true)` before `MainWindow::launch`) and `--smoke-roll` (a smoke start: no prompts and no journal offer, like `--smoke-test`). Put the check itself in a function `int runRollSmoke(StudioShell&, int timeoutMs)` in a small new file src/gui/roll_smoke.h/.cpp. It lands in mg_gui through the glob at src/gui/CMakeLists.txt:1, while main.cpp is excluded at line 2, so the GUI test can call it. It does `switchTo(shell::Workspace::Edit)`, then `document()->setComposition(<built-in 2-track, 8-note, 120 BPM, 4/4 song>, "smoke roll")`. It polls `layeredRoll()->paintedFrames()` every 100 ms for up to 5000 ms and prints `piano roll: <software|accelerated> (<reason text>), frames <n>, contexts <k>`. It returns 0 only when the path is software and n >= 1, and 1 otherwise (a missing window or roll gives 1 with the reason). It saves nothing and opens no workspace folder.
- [ ] T007 [US1] tools/repo_check/checks/check_package.cpp: append `{"midigenesis_studio.exe", "--smoke-roll", "--no-gl"}` to `kLaunch` with expected exit 0. `kGui` already leaves it out with `--no-gui` (line 252); keep it that way.
- [ ] T008 [US1] tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake: add `"0\tmidigenesis_studio.exe\t--smoke-roll --no-gl"` to the expected launch plan (line 55), the matching report command (around line 99) and `"midigenesis_studio\t--smoke-roll --no-gl"` to the start-log list (line 131), with the same PATH check. With `--no-gui` the new start must be absent, like `--smoke-test`. Update the header comment (lines 4-10).
- [ ] T009 [US1] tests/gui/test_layered_roll_accel.cpp: new slot `glTurnedOffDrawsSoftware`. It sets the switch on, resets the counter, builds a StudioShell offscreen with the roll preference On and an injected GL-capable probe, and calls `runRollSmoke(shell, 5000)`. It asserts: return 0, path software, reason `gl_turned_off`, no GL surface child, `paintedFrames() >= 1` and `probeContextAttempts() == 0`. A second case hides the roll so it never paints and asserts return 1 (PF-4). The launch plan is checked only in T008, because mg_studio_tests does not link mg_repo_check. This slot covers PF-2..PF-4. The slot switches the setting off in `cleanup()`. Register it in tests/qt/CMakeLists.txt beside gui.roll_additions (line 841): `add_test(NAME backlog.r8_056.ac01 COMMAND mg_studio_tests test_layered_roll_accel glTurnedOffDrawsSoftware)`, with RESOURCE_LOCK qt-offscreen, TIMEOUT 300 and the offscreen ENVIRONMENT line.
- [ ] T010 [US1] Run the regex above through the test token. Plant PF-1..PF-6 one at a time, confirm each named test fails, then revert.

## Phase 4: Polish

- [ ] T011 [P] docs/lab/engineering/release/packaging.md: add `midigenesis_studio.exe --smoke-roll --no-gl` exit 0 to the packaged-start list at line 60 and to the manual check at line 150, with one sentence that `--no-gl` turns OpenGL off for a broken driver.
- [ ] T012 Commit per task; report the regex result and PF-1..PF-6 outcomes.

## Dependencies

T001 -> T002 -> (T003 [P], T004) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010 -> T011/T012.

## Parallel example

T003 (core check) beside T004 (GUI probe): different files, no shared state.

## Implementation strategy

One story; MVP is the whole id (about 3 h). Song kinds: the in-memory song through `StudioDocument::setComposition`; no edit path is used; drawing is the same for song workspaces. No provider, no spend, no stored format change, no metric row.

## Phase 5: Convergence

- [ ] T013 Implement `RenderProbe::glTurnedOff` with the `gl_turned_off` reason first in `decideBackend`, the `--no-gl` switch in src/gui/main.cpp, the probe guard in `probeRendering` and the `applyRenderDecision` merge per FR-001, FR-002, SC-002 (missing)
- [ ] T014 Implement `--smoke-roll` (`runRollSmoke` in src/gui/roll_smoke.h/.cpp, `paintedFrames()`) and register `backlog.r8_056.ac01` (test_layered_roll_accel `glTurnedOffDrawsSoftware`) per FR-003, FR-006, SC-003 (missing)
- [ ] T015 Add `midigenesis_studio.exe --smoke-roll --no-gl` (exit 0) to `kLaunch` in tools/repo_check/checks/check_package.cpp and to the cap0270 driver's launch plan and start log per FR-004, SC-001 (missing)
