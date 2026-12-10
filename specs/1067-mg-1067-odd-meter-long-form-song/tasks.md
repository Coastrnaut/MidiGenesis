# Tasks: Odd meter and long form in song from source (MG-1067)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/odd_meter.md
**Tests**: requested (spec SC-001..005); independent tick tables, planted limits.

## Phase 1: Setup

- [X] T001 Add tests/song_from_source_meter.cmake (core.song_from_source_meter, TIMEOUT 600) and include it after song_from_source.cmake in tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Extend SongFromSourceRequest in include/midigenesis/arrange/song_from_source.h with targetMeter (optional numerator/denominator), additiveGroups ("positive, summing to the numerator"), pickupTicks ("0..one source bar"), pickupPolicy ("repeat" default | "into_next"), cancel (optional jobs::CancelToken), deadlineMs ("0 = none"), clockMs (default steady clock), maxNotes (default 200000), plus a test-only step hook; all defaults keep MG-1066 bytes (FR-007)

## Phase 3: User Story 1 - meter kept (P1)

**Independent test**: 3/4 and 7/8 sources extended to 32 bars, ticks against independent tables.

- [X] T003 [US1] Write cases meter34, meter78, conversion and mixed in tests/core_standalone/song_from_source_meter_check.cpp (3/4 starts 0/11520/34560, end 46080; 7/8 bar 1680 with kicks 0/480/960 and snare 960 per drum bar; conversion and mid-source meter change refused with no composition; equal target meter accepted byte-identical (FR-008); groups 2+2+2 on 7/8 refused with bad_groups)
- [X] T004 [US1] Implement single-meter validation (bad_source), targetMeter refusal (meter_conversion_unsupported, equal accepted per FR-008) and group validation (bad_groups) in src/arrange/song_from_source.cpp
- [X] T005 [US1] Implement x/8 Drums via gen::additiveDrumPattern per listed section with section-energy velocity scaling, role-engine fallback plus report note for other x/8 meters, in src/arrange/song_from_source.cpp

## Phase 4: User Story 2 - pickup policy (P1)

**Independent test**: 4/4 source with a one-beat pickup; sections A 16 (carries), B 8 (does not), A' 8.

- [X] T006 [US2] Write cases pickup_repeat, pickup_into_next and bad_pickup in tests/core_standalone/song_from_source_meter_check.cpp (into_next: pickups before bars 8 and 24 only; none at 16 or the song end)
- [X] T007 [US2] Implement pickup validation (bad_pickup) and the into_next placement (tiled copies drop pickup notes; pickups added before every carried cycle start > 0 on source tracks whose role the destination section lists, locks kept) in src/arrange/song_from_source.cpp

## Phase 5: User Story 3 - long form and limits (P2)

**Independent test**: 96-bar song at 112 BPM; cancel, timeout and note-limit runs.

- [X] T008 [US3] Write cases long_form, cancel, timeout and too_large in tests/core_standalone/song_from_source_meter_check.cpp (the MG-1066 source re-tempoed to 112 BPM, 96 bars; repeat run byte-identical; hook cancels after the second section; fake clock passes the deadline; maxNotes below need; no composition in each failure; wall-clock time printed only)
- [X] T009 [US3] Implement cooperative checks (cancel token, deadline via clockMs) before each section of each track and each transition, and the note limit on the finished song, in src/arrange/song_from_source.cpp

## Phase 6: Polish

- [X] T010 Build mg_core_tests through the build token; run core.song_from_source_meter and core.song_from_source (SC-005) through the test token; save the log to specs/1067-mg-1067-odd-meter-long-form-song/evidence/ctest-feature.log
- [ ] T011 Run `^(governance|docs)\.` and the touched-area tests through the test token at the group end; record results in evidence/

## Dependencies

T001, T002 first; US1 (T003-T005) before US2 (T006-T007) and US3 (T008-T009), all in one source file, so sequential.
T010 after T009; T011 at group end.

## Parallel examples

Test-writing tasks (T003, T006, T008) share one file: sequential. No [P] tasks.

## Implementation strategy

MVP = US1 (meter kept and conversion refused, R8F17-AC02). Then pickups, then long form and limits (AC05).

## Phase 7: Convergence

- [ ] T012 Check the cancel token and deadline before each section of each source track (not once per track) in src/arrange/song_from_source.cpp per FR-005 and Clarifications (check points) (partial)
- [ ] T013 Test the 5/8 (2+3) and 9/8 (2+2+2+3) default groupings and a pickup whose first section does not carry the source (no pickup before bar 0) in tests/core_standalone/song_from_source_meter_check.cpp per FR-003 and Edge Cases (partial)
