# Tasks: Generator preview audition and transition window (MG-1549)

Tests are requested (SC-004: three backlog tests with planted negatives).

## Phase 1: Setup

- [ ] T001 Confirm the already-met check (research.md) and the transport role (`TransportOwner::InstrumentPreview`)

## Phase 2: Foundational

- [ ] T002 Add `struct TransitionOptions { int windowBars = 1; }` (1..8, else `transitions.bad_window`) and `Result<TransitionReport> transitionsWith(const Composition&, const TransitionOptions&)`, plus `BoundaryTransitions.windowBars`, in `include/midigenesis/analysis/transition_detectors.h`

## Phase 3: User Story 1 - audition (P1) MVP

- [ ] T003 [US1] `src/gui/generator_browser.{h,cpp}`: button `generatorAudition` ("Audition", accessible name "Audition preview"), `setTransport`, `startAudition()`, `lastAuditionMs()`, `auditionPlaying()`; on the preview result load `gen::previewComposition(preview, song)` into the transport as InstrumentPreview, seek to the preview's start and play; record click-to-play ms; no transport: status says audio is unavailable
- [ ] T004 [US1] `src/gui/mainwindow.cpp`: `generators_->setTransport(transport_)` after the transport exists; preemption message when song playback takes over
- [ ] T005 [US1] Test `tests/gui/test_mg1549_preview_audition.cpp` slot `auditionPlaysFastSongUnchanged`: real preview engine, audition, play within 1000 ms, transport owner InstrumentPreview and playing, song dump/revision/undo count unchanged; planted negative: without a transport nothing plays and the status says so

## Phase 4: User Story 2 - responsive and cancellable (P1)

- [ ] T006 [US2] `src/gui/generator_browser.cpp`: keep the running request; a click on Preview or Audition with the same request while running cancels (status "Preview cancelled."), a changed request restarts (MG-1544 unchanged)
- [ ] T007 [US2] Test slot `previewNonBlockingAndCancellable`: slow engine (> 1 s), measure the turnaround of a 10 ms timer during preparation (max < 100 ms), repeat click cancels, late result never shown or played; planted negative: a changed seed restarts instead of cancelling

## Phase 5: User Story 3 - transition window (P2)

- [ ] T008 [US3] `src/analysis/transition_detectors.cpp`: window = the N bars before the boundary (start cut at bar 1); thinning compares with the N bars before (not evaluated when the window starts at bar 1); sweep and ramp over the window; `transitions(c)` = `transitionsWith(c, {})`; JSON `window_bars` only when != 1
- [ ] T009 [US3] Check `tests/album/checks/mg1549_transition_window_check.cpp` (mg_core_tests): planted thinning, sweep and ramp spread over the two bars before a boundary are found with 2 bars and missed with 1 (planted negative); default report byte-identical to `transitions(c)`; windows 0 and 9 refused; registered in `tests/composer.cmake` as `backlog.cap_0185.ac03_transition_window_setting_used`

## Phase 6: Polish

- [ ] T010 Register `backlog.cap_0185.ac01_preview_audio_fast_song_unchanged` and `backlog.cap_0185.ac02_preview_nonblocking_and_cancellable` (offscreen, timeout) beside the generator browser tests
- [ ] T011 Regenerate the UX inventory for the new button (`tests/repo_check/r6-268/ux_inventory_driver.cmake` MODE=generate)
- [ ] T012 Build `mg_qt_tests mg_core_tests` (and the inventory tools), run `-R "cap_0185|album.transition_detectors|generator_browser|ux.inventory"` through the test token

## Dependencies

T002 → US3; US1 → US2 (same file); T010-T012 last.
