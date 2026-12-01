# Tasks: MG-549 Render fallback

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/render-fallback.md, quickstart.md
**Tests**: required (test-first; red phase recorded)

## Phase 1: Setup

- [X] T001 Add source S819 and reuse S421 (renumbered from S816..S817 after an ID collision) to `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/core_standalone/pianoroll_render_fallback_check.cpp` (describeFallback only for accelerated -> software; every reason text; kRemoteRecheckMs == 2000 by static_assert) and register `core.pianoroll_render_fallback`
- [X] T003 Write `tests/gui/test_render_fallback.cpp` (US1 drag across simulated context loss vs raster control; US2 remote reader flip -> remote_session within the check; one renderFallback per transition, none with Off; accessible description contains the path; studio alert posted)
- [X] T004 Record the red phase in `.autonomy/evidence/MG-549/red-phase.log`

## Phase 3: US1 - editing continues across a context loss (P1)

- [X] T005 [US1] `describeFallback` / `fallbackReasonText` / `kRemoteRecheckMs` in `include/midigenesis/pianoroll/backend_select.h`, `src/pianoroll/backend_select.cpp`
- [X] T006 [US1] `renderFallback` signal from `applyRenderDecision` and `setGlSurfaceEnabledForTest` in `src/gui/pianoroll_raster.h/.cpp`

## Phase 4: US2 - remote session starting later (P1)

- [X] T007 [US2] `isRemoteSessionNow()` (SM_REMOTESESSION + GlassSessionId) in `src/gui/pianoroll_accel.h/.cpp`; 2 s watch, `recheckRenderEnvironment()`, `setRemoteSessionReaderForTest` in `src/gui/pianoroll_raster.*`

## Phase 5: US3 - explained fallback (P2)

- [X] T008 [US3] `AlertKind::Rendering` in `src/gui/accessible_alerts.h/.cpp`; MainWindow connects the shell's layered roll `renderFallback` to a polite alert (`src/gui/mainwindow.cpp`)

## Phase 6: Polish

- [X] T009 Research note `docs/round3/research/render-fallback.md` (what is simulated, owner-pending real checks)
- [X] T010 Release + core-only builds, targeted ctest (render_fallback, layered_roll_accel, accessible_alerts, keyboard/naming scans), research_check; verification log; scoped commit

## Dependencies

T002-T004 before T005-T008; T009-T010 last.
