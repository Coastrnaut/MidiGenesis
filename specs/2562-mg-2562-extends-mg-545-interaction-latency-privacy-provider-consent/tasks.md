# Tasks: Panning a dense chord passage stays within the interaction budget (MG-2562)

**Input**: Design documents from `specs/2562-mg-2562-extends-mg-545-interaction-latency-privacy-provider-consent/`
**Tests**: requested by the spec (FR-006: `backlog.r8_289.ac01`).

## Phase 1: Setup

- [X] T001 Create tests/gui/mg2562_pan_dense_chord_test.cpp (QtTest class Mg2562PanDenseChord, MG_QTEST_MAIN) with the dense chord song builder: 7 tracks, 16 bars at 480 PPQ, a chord on every sixteenth (duration 120), 8 notes per chord, track k using pitches 36 + 8k .. 43 + 8k (36..91), velocity 90; 14,336 notes; fingerprint from mg::roll::stressFingerprint

## Phase 2: Foundational

- [X] T002 In the same file, the pure oracle: `Verdict judge(const std::vector<PanSample>&, double budgetMs)` failing on no samples, a sample without movement ("no movement"), a sample without a frame ("no frame"), or nearest-rank p95 over budget ("p95 over budget"); returns p50, p95, max

## Phase 3: User Story 1 - Panning a dense passage feels immediate (P1)

- [X] T003 [US1] Rig: StudioDocument with the song, LayeredRollWidget 1200x600 shown, LayeredRollEditor, viewport rowHeight 8, zoom 1/13, scrollY at top row 96, scrollX 0; a paint-event counter; count the notes in view from the draw list
- [X] T004 [US1] Pan: send QWheelEvent (angle delta 120 x for horizontal with Shift, y for vertical, timestamps 1 s apart so each is its own movement) by QCoreApplication::sendEvent, then QWidget::render into an image; time from before the send to after the render; record movement from viewport().scrollX / scrollY and the frame count; one untimed warm-up step per direction; 120 horizontal and 60 vertical samples; reverse direction when a step would not move (end of song or top row)
- [X] T005 [US1] Judge all samples; QVERIFY ok; write mg2562_pan_dense_chord.json (contract contracts/pan-report.md) into the working folder and print the summary line
- [X] T006 [US1] Planted faults: a copy of the real samples with one sample's movement cleared must fail with "no movement"; a copy with every time raised above 100 ms must fail with "p95 over budget"; print both as caught

## Phase 4: Polish

- [X] T007 Register `backlog.r8_289.ac01` (mg_studio_tests mg2562_pan_dense_chord, RUN_SERIAL, TIMEOUT 300, offscreen environment) inside the Qt guard of tests/privacy_provider_r7.cmake
- [X] T008 Build mg_studio_tests and run `^(backlog\.r8_289\.ac01|perf\.interaction_latency_smoke)$`; record the measured numbers here

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008.

## Implementation Strategy

Single story; the MVP is the whole feature.

## Results (2026-12-22, slot 2, Release, offscreen)

- `backlog.r8_289.ac01` passed (with `perf.interaction_latency_smoke` and `backlog.r8_027.ac01`, 3/3).
- Measured: 180 samples (120 horizontal, 60 vertical), 14,336 notes, 7,280 in view; p50 0.39-0.52 ms, p95 2.9-3.5 ms,
  max 3.2-4.3 ms, budget 100 ms (i9-14900K). Horizontal steps that miss the MG-430 grid cache take about 3 ms; the rest
  reuse it. Every sample moved the view and drew a frame.
- Planted faults caught: no movement, over budget.
- Goldens changed: none. Product change: none.
