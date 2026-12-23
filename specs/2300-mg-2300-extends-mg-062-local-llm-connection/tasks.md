# Tasks: The studio screen says why the oscillator plays (MG-2300)

**Input**: Design documents from `specs/2300-mg-2300-extends-mg-062-local-llm-connection/`
**Tests**: requested by the spec (FR-005, CTest `backlog.r8_027.ac01`).

## Phase 1: Setup

- [X] T001 Confirm mg_gui sources are globbed (src/CMakeLists.txt) so a new src/gui/play_status.cpp needs only a re-run of `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [X] T002 Add `QString playStatusText(const QString& describe, const qt::BackendResolution& r)` in src/gui/play_status.h and src/gui/play_status.cpp, returning the three forms of contracts/play-status.md: "<describe> (FluidSynth <version>)", "<describe> (original oscillator synth)", "<describe> (original oscillator synth; FluidSynth cannot be used: <cause>)" when `r.fellBack` (cause = `r.cause`, else `r.reason` when cause is empty)

## Phase 3: User Story 1 - Play names the fallback and its cause (P1)

**Independent test**: unloadable library path, Play, status names oscillator and cause; planted renderer-name-only text fails.

- [X] T003 [US1] Replace the inline synth bracket in the Play path of src/gui/mainwindow.cpp with `playStatusText(transport_->describe(), instrumentPreview_->resolution())`; refusal messages unchanged
- [X] T004 [US1] Write tests/gui/mg2300_play_fallback_reason_test.cpp: offscreen MainWindow on a temporary folder, a song with one lead track, Instrument preview library path set to a missing file in the temporary folder, Apply, source FluidSynth, Transport > Play; a check function requires "original oscillator synth", "FluidSynth cannot be used" and the resolution's cause in the status; the same check run on the planted old text "<describe> (original oscillator synth)" must fail
- [X] T005 [US1] Register `backlog.r8_027.ac01` (runner mg_studio_tests, offscreen environment, TIMEOUT 300) in tests/gui/privacy_provider_r7.cmake and include it from tests/CMakeLists.txt

## Phase 4: User Story 2 - No false warning (P1)

- [X] T006 [US2] In tests/gui/mg2300_play_fallback_reason_test.cpp add the default-settings case: Play status names "original oscillator synth" and contains no "cannot be used"

## Phase 5: Polish

- [X] T007 Add a `backlog.r8_027.ac01` row to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core filter drops it (it is a Qt test, absent from the core build: check the file's rule first). Decision: no row; the test is registered only in the Qt build (as gui.window_user_flows, which has no row)
- [X] T008 Add the honesty entry for the new driver program in tests/r6/end_user_paths/honesty-reasons.json if the test uses PASS_REGULAR_EXPRESSION (it does not: QtTest exit code); record the decision. Decision: no entry; the test passes on the QtTest exit code, no PASS_REGULAR_EXPRESSION
- [X] T009 Build mg_studio_tests through the build token and run `^backlog\.r8_027\.ac01$`, `^gui\.window_user_flows$` and `^governance\.(interface_index|r6_test_honesty)$`; record results here. Result 2026-12-22: backlog.r8_027.ac01 and gui.window_user_flows pass (2/2); the planted renderer-name-only status is caught on every run; the governance pair runs once at the end of group R7-G006

## Dependencies

T001 → T002 → T003 → T004/T006 → T005 → T007/T008 → T009. US2 shares the test file with US1.

## Implementation Strategy

MVP is US1 (T001-T005); US2 is one more case in the same file.
