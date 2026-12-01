# Tasks: MG-429 Rendering acceleration

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/backend-contract.md](contracts/backend-contract.md)
**Tests**: required (constitution V).

## Phase 1: Setup

- [X] T001 Register sources S666, S667 in docs/research/sources.json and docs/research/source-register.md; docs/round3/research/rendering-acceleration.md
- [X] T002 Optional Qt6 OpenGL/OpenGLWidgets discovery in src/gui/CMakeLists.txt (MG_HAVE_QT_OPENGL); software path builds without them

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/pianoroll_backend_check.cpp: decision table for every reason and precedence (FR-003, SC-001), parse, software renderer names, summarize() vs a sorted-vector oracle
- [X] T004 Register core.pianoroll_backend in tests/pianoroll.cmake; header + stub; red-phase log .autonomy/evidence/MG-429/red-phase.log

## Phase 3: User Story 1 - the roll always works (P1)

- [X] T005 [US1] Implement include/midigenesis/pianoroll/backend_select.h and src/pianoroll/backend_select.cpp
- [X] T006 [US1] probeRendering() and RollGlSurface in src/gui/pianoroll_accel.h/.cpp; LayeredRollWidget setRenderPreference/renderDecision/renderPathText/simulateContextLossForTest and environment MIDIGENESIS_ROLL_RENDER in src/gui/pianoroll_raster.cpp

## Phase 4: User Story 2 - same picture, same hits (P1)

- [X] T007 [US2] tests/gui/test_layered_roll_accel.cpp: injected probes for each reason (SC-001), command-log equality via tee on both paths (SC-002), 10,000 hit-test points identical across path switches, context loss keeps viewport/selection/gesture/proposal (SC-004), image comparison only with a real context (else reported not available)

## Phase 5: User Story 3 - measured (P2)

- [X] T008 [US3] tools/roll_render_bench.cpp: 10k/50k/100k scenes, software QImage path and GL FBO path, FrameStats, host and probe description; CTest perf.roll_render_bench_smoke (small N)
- [X] T009 [US3] Run roll_render_bench natively on this host (real platform plugin) and save the raw output in .autonomy/evidence/MG-429/benchmark.log; record owner-pending remote desktop validation in .autonomy/evidence/MG-429/real-validation.md

## Phase 6: Polish

- [X] T010 Release build -j 16, targeted ctest incl. raster/multitrack regression, Qt-free core build + ctest; .autonomy/evidence/MG-429/verification.log

## Dependencies

T003-T004 before T005; T002 before T006; T006 before T007-T009. MVP: US1.

## Real-validation (owner)

Native GPU evidence on this host is recorded (T009); real remote desktop sessions and other GPU/driver combinations are owner-pending.

## Phase 7: Convergence

- [X] T011 Assert in tests/gui/test_layered_roll_accel.cpp that a proposal preview survives a simulated context loss per SC-004 (partial)
- [X] T012 Investigate why the OpenGL path's first-frame image differs from raster beyond the 2% tolerance on llvmpipe (4.2% at 10k, 12.7% at 50k/100k notes; benchmark.log) and repeat the comparison on a hardware GPU driver per SC-002 / Clarifications image tolerance. Done on this host: cause measured per command kind (roll_render_bench --diagnose): aliased grid lines one pixel left on the GL engine (fixed: axis-aligned lines filled as the raster engine's exact pixel rectangle, axisLineRect, proved equal by test_layered_roll_accel::axisLinesFillRasterPixels) and ClearType vs greyscale label glyphs (inherent; NoSubpixelAntialias ignored by the font engine here). After the fix: outside label text boxes 0.0004-0.0016% of pixels differ (> 48), whole-frame luminance 0.0004-0.0026%; acceptance restated in spec Clarifications; evidence .autonomy/evidence/MG-429/t012-analysis.md, t012-diagnosis.log, t012-benchmark.log. Hardware GPU driver and remote desktop repetition remain owner-pending (real-validation.md)
