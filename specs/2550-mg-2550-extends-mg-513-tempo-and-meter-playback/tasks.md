# Tasks: Separate a steady tempo range from an accelerando (MG-2550)

**Input**: design documents in `specs/2550-mg-2550-extends-mg-513-tempo-and-meter-playback/`
**Tests**: requested (AC-1, `backlog.r8_277.ac01`).

## Phase 1: Foundational

- [X] T001 Add `low`/`high` bounds to `StatedTempo` and `ConstraintSet::tempoStart`/`tempoEnd` (the midpoint `tempo` is kept for every other reader), `SongPlan::tempoEnd` ("40-200 BPM, clamped like tempo") in include/midigenesis/ai/ai.h; add `ComposeRequest::tempoEnd` ("40-200 BPM, else song.bad_tempo") in include/midigenesis/generators/song.h
- [X] T002 Carry the range bounds from `tempoValueAt` into `StatedTempo` (Current grammar only) in src/ai/ai.cpp

## Phase 2: User Story 1 - An accelerando brief speeds up (P1)

**Independent test**: "trance, accelerando from 120 to 128 bpm" gives plan 120 -> 128 and one rising tempo per bar.

- [X] T003 [US1] In `compilePrompt` set `tempoStart = low`, `tempoEnd = high` (tempo stays the midpoint) when the first stated tempo is a range and the prompt has an accelerando word (accelerando, accel, accelerating, "speeding up", "speed up"; whole words, any case) in src/ai/ai.cpp
- [X] T004 [US1] Accelerando announcement `prompt tempo: accelerando <start> to <end> BPM (stated "...")` in `tempoAnnouncement` in src/ai/ai.cpp
- [X] T005 [US1] `planFromConstraints` copies and clamps the end tempo; equal end = steady; `planToJson` writes `tempo_end` only when set; `planFromJson` reads it (error `plan.tempo_end`, "tempo_end must be 40..200"); `requestFromPlan` passes it on, in src/ai/ai.cpp
- [X] T006 [US1] `composeSong` validates `tempoEnd` and writes one tempo event per bar start, start + (end - start) * b / (N - 1), after sections are planned, plus a report note, in src/generators/song.cpp
- [X] T007 [US1] Test `tests/unit/test_plan_accelerando.cpp` (slots accelerandoRisesPerBar, steadyRangeUnchanged, planJsonRoundTrip, edgeCases) and alias `backlog.r8_277.ac01` (accelerandoRisesPerBar) in tests/qt/CMakeLists.txt

## Phase 3: User Story 2 - A steady range stays steady (P1)

- [X] T008 [US2] steadyRangeUnchanged asserts one tempo event at 124, no `tempo_end` and the unchanged announcement in tests/unit/test_plan_accelerando.cpp; run the existing `test_ai` and prompt-tempo tests to show byte-identity

## Phase 4: Polish

- [X] T009 Add one sentence on accelerando ranges where the prompt tempo grammar is described in docs/guides/ (the guide that documents "90-100 bpm")

## Dependencies

T001 -> T002 -> T003..T006 -> T007/T008 -> T009. US2 needs no code of its own (it guards FR-006).
