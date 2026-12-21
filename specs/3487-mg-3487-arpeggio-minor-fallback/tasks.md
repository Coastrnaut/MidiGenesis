# Tasks: Arpeggio without a chord follows the key's mode (MG-3487)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/sound-rules.md](contracts/sound-rules.md)

## Phase 1: Setup

- [ ] T001 Register `arp_minor_third_check` (CTest `backlog.mg_3487.ac01_arpeggio_minor_third`) in tests/generators/CMakeLists.txt and `mg3487_stored_arp` (CTest `backlog.mg_3487.ac01_stored_song_replay`) in tests/cli/CMakeLists.txt
- [ ] T002 [P] Dropped-list rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: Foundational

- [ ] T003 Context switch for the old third and `arpFallbackThird` in include/midigenesis/generators/generators.h and src/generators/rhythm_arrangement.cpp

## Phase 3: User Story 1 - A minor-key arpeggio without chords sounds minor (P1)

**Independent test**: eight patterns in A minor give only A, C, E; in C major the notes equal the old rule's.

- [ ] T004 [US1] Use the third in `generateArpeggio` in src/generators/rhythm_arrangement.cpp; version 2 for `arp_*` in src/generators/catalog.cpp
- [ ] T005 [US1] Checks of FR-001, FR-002, FR-004 in tests/core_standalone/arp_minor_third_check.cpp

## Phase 4: User Story 2 - A song saved earlier keeps its notes (P1)

**Independent test**: a stored song without the mark replays with 0 different notes.

- [ ] T006 [US2] Compile option, mark `mgl.sound_rules` and note `mgl.compile.sound_rules` in include/midigenesis/mgl/compiler.h, src/mgl/compiler.cpp, src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp
- [ ] T007 [US2] Replay option in include/midigenesis/mgl/replay.h and src/mgl/replay.cpp; mark, second try, result field and warning in src/cli/studio/studio_reproduce.cpp
- [ ] T008 [US2] `--sound-rules 1|2` in src/cli/mgl_cli.cpp
- [ ] T009 [US2] Checks of FR-005..FR-008 in tests/core_standalone/arp_minor_third_check.cpp and tests/cli/studio/reproduce/test_mg3487_stored_arp.cpp

## Phase 5: Polish

- [ ] T010 Regenerate the catalogue fixtures and generated references; list every changed golden below (FR-003)
- [ ] T011 Run the feature tests, the catalogue, benchmark, MGL and reproduce suites, `governance.interface_index` and `governance.r6_test_honesty`; confirm with git that no file of FR-009 changed

## Dependencies

T003 before US1; US1 before US2; T010 and T011 last. T002 can run beside T001.

## Implementation strategy

MVP is US1 with US2 (the lead's condition ships with the change).

## Changed goldens (FR-003)

Filled by T010.
