# Tasks: MG-1495 accent-shift audition

**Input**: spec.md, plan.md, data-model.md, contracts/accent-audition.md
**Tests**: requested by the acceptance (`backlog.cap_0162.ac01_audition_shifted_accent_grid`).

## Phase 1: Setup

- [ ] T001 Declare `AccentShiftCopy`, `AccentAudition`, `accentShiftedCopy` and `accentShiftAudition` per the contract in include/midigenesis/export/accent_audition.h

## Phase 2: Foundational

- [ ] T002 Implement the accent pattern (key: track, meter numerator, meter denominator, position = floor(tick in bar / (ppq / 4)); mean velocity) in src/export/accent_audition.cpp

## Phase 3: User Story 1 - hear the accents moved, keep the song (P1)

**Independent test**: shift 4 moves velocity 120 from beat 1 to beat 2 in the copy; the song and its SMF bytes are unchanged; the audio peak is above -40 dBFS and differs from the unshifted render.

- [ ] T003 [US1] Implement `accentShiftedCopy` with v' = clamp(lround(v + P(s') - P(s)), 1, 127), s' = (s - shift) mod S, unchanged when the track has no note at s', and the `audition.empty` refusal, in src/export/accent_audition.cpp
- [ ] T004 [US1] Implement `accentShiftAudition` (render the copy with `audio::render`, pass on its errors) in src/export/accent_audition.cpp
- [ ] T005 [US1] Write the planted-song test (copy velocities, song and SMF bytes unchanged, audible, differs from unshifted, shift 0 and 16 keep the accents) in tests/core_standalone/accent_audition_check.cpp

## Phase 4: User Story 2 - what the audition changed (P2)

- [ ] T006 [US2] Count changed notes in `accentShiftedCopy` and test flat-accent song (0 changed) and empty-song refusal in tests/core_standalone/accent_audition_check.cpp

## Phase 5: Polish

- [ ] T007 Register `backlog.cap_0162.ac01_audition_shifted_accent_grid` (mg_core_tests, PASS_REGULAR_EXPRESSION "accent_audition_check: OK") in tests/core/CMakeLists.txt
- [ ] T008 Build mg_core_tests through the build token and run the test

## Dependencies

T001 -> T002 -> T003 -> T004; T005/T006 after their implementation; T007 before T008.

## Implementation strategy

MVP is US1; US2 is the changed-note count in the same functions.
