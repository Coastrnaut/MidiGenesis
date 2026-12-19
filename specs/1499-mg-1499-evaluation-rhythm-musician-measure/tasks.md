# Tasks: MG-1499 triplet variants audition

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/triplet-audition.md](contracts/triplet-audition.md)
**Tests**: requested by the acceptance (`backlog.cap_0163.ac01_triplet_variants_side_by_side`).

## Phase 1: Setup

- [X] T001 Register test program `triplet_audition_check` (runner mg_core_tests, links mg_core) as `backlog.cap_0163.ac01_triplet_variants_side_by_side` with PASS_REGULAR_EXPRESSION "triplet_audition_check: OK" in tests/evaluation/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare TripletPassage {firstBar = 0, bars = 8}, TripletVariants, TripletAudition, tripletVariants and tripletAudition in include/midigenesis/export/triplet_audition.h

## Phase 3: User Story 1 - hear both triplet ideas one after the other (P1)

- [X] T003 [US1] Passage cut (refusals audition.no_lead, audition.no_beat, audition.bad_passage; bars clipped; notes moved to tick 0 and cut at the passage end; tempo and meter at the passage start) in src/export/triplet_audition.cpp
- [X] T004 [US1] Triplet-lead variant: snap lead onsets to the nearest of beat start, +beat/3, +2beat/3 or next beat start (ties earlier), drop collisions and onsets at the passage end, cut lengths at the next lead note, in src/export/triplet_audition.cpp
- [X] T005 [US1] Triplet-percussion variant: add track "Triplet percussion" (role Percussion, channel 9 zero-based, key 70) with a note every beat/3, velocity 90 on k % 3 == 0 else 64, length beat/3, in src/export/triplet_audition.cpp
- [X] T006 [US1] tripletAudition: render both with audio::render, join with 1 s silence, report part start seconds, in src/export/triplet_audition.cpp
- [ ] T007 [US1] Test: planted song (4/4, drums straight eighths + kick/snare, lead straight eighths): both parts peak above -40 dBFS and differ; lead on triplets; 3 percussion notes per beat; drums equal the song's; song unchanged; refusals, in tests/core_standalone/triplet_audition_check.cpp

## Phase 4: User Story 2 - see what each variant changed (P2)

- [ ] T008 [US2] Report firstBar, bars, leadMoved, leadDropped, percussionAdded; test the counts on the planted song (straight eighths: half moved, collisions counted), in src/export/triplet_audition.cpp and tests/core_standalone/triplet_audition_check.cpp

## Phase 5: Polish

- [ ] T009 Build mg_core_tests and run `ctest -R "ac01_triplet_variants_side_by_side"` through the test token

## Dependencies

T001, T002 → T003 → T004, T005 → T006 → T007 → T008 → T009.
