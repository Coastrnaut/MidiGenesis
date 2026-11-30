# Tasks: MG-151 Time and duration

**Input**: specs/151-mg-151-time-and-duration/ (plan, spec, research, data-model, contracts/timeline.md)
**Tests**: Required (test-first; red phase before src/mgl/timeline.cpp exists).

## Phase 1: Setup

- [X] T001 Declare include/midigenesis/mgl/timeline.h per contracts/timeline.md: `MeterSegment` (startBar ≥ 1, numerator, denominator, startTick, ticksPerBar, ticksPerBeat), `TempoPoint`, `MusicalTimeline` (ppq, pickupTicks, firstBar, segments, tempos, endBar, barStart, ticksPerBar, ticksPerBeat, positionToTick, tickToPosition, durationToTicks, ticksToWholeNotes, scoreBar, mglBar, timeMap), `TimelineResult`, `buildTimeline` (FR-001..FR-005)

## Phase 2: User Story 1 - exact positions and durations (P1) MVP

- [X] T002 [US1] tests/unit/test_mgl_time.cpp (out-of-line slots): position table (PPQ 480, 4/4: bar 2 beat 1 = 1920, bar 2 beat 5/2 = 2640; 4/4×8 then 7/8: bar 10 beat 1 = 17040; 6/8 beat unit = eighth); duration table (1/4 = 480, 1/8. = 360, 1/8t = 160, 1/16t5:4 = 96, 1/2.. = 1680, 1/4.. = 840, PPQ 96: 1/64 = 6, 1/256 inexact); exhaustive tick→position→tick for ≥100k ticks of a mixed-meter plan with pickup; grid position→tick→position at 1/16 and 1/8t resolution; defaults (PPQ 480, 4/4, 120 BPM) (FR-001..FR-004, SC-001, SC-002)

## Phase 3: User Story 2 - canonical score agreement (P1)

- [X] T003 [US2] Test slots: pickup 1/4 in 4/4 (bar 0 beat 4 = tick 0, bar 1 = 480, score bar 0 meter 1/4); pickup 1/8 in 4/4 (score meter 1/8); every bar start equals `timeMap().barToTick(scoreBar(bar))`; `TimeMap::validate` ok; tempos at converted ticks with `microsFromBpm`; composition toJson/compositionFromJson keeps tempo/meter maps; notes placed at musical positions survive MIDI write/read (`midi::compositionToSmf`, `writeSmf`, `readSmf`, `smfToComposition`) with identical ticks and maps (FR-005, SC-003)

## Phase 4: User Story 3 - impossible times refused (P1)

- [X] T004 [P] [US3] tests/fixtures/mgl/time/cases.json: text plans → expected `code@path` for ppq, ppq_indivisible, meter_bar, pickup_too_long, pickup_unrepresentable, bar_range, beat_out_of_bar, before_start, inexact (tempo beat, rhythm, pickup), beyond_end (FR-006, FR-007, SC-004)
- [X] T005 [US3] Test slots: manifest iteration; `Result` errors of positionToTick/tickToPosition/durationToTicks carry the codes; PPQ hint text (96 + quintuplet → 480); bar 1,000,000 converts without overflow, 1,000,001 refused (FR-002, FR-004, FR-006)
- [X] T006 Record failing build to .autonomy/evidence/MG-151/red-phase-build.log
- [X] T007 Implement src/mgl/timeline.cpp per contracts/timeline.md (FR-001..FR-008)
- [X] T008 Append timeline smoke (pickup plan → TimeMap validates, bar starts agree, inexact rhythm refused) to tests/core_standalone/mgl_check.cpp (FR-008)

## Phase 5: Polish & evidence

- [X] T009 Run Debug/Release/core gates; logs in .autonomy/evidence/MG-151/ (SC-005)
- [X] T010 Commit `feat(mg-151): ...` (no attribution trailers)

## Dependencies

T001 → T002, T003, T004 → T005 → T006 → T007 → T008 → T009 → T010. MVP: US1.

## Phase 6: Convergence

- [X] T011 Add meter_range (METER 3/5) and tempo_range (TEMPO 2) cases to tests/fixtures/mgl/time/cases.json per FR-006 (partial)
