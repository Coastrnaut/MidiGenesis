# Tasks: Song report section source and deltas (MG-1514)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest).

## Phase 1: Setup

- [ ] T001 Confirm the shared foundation of MG-1511 (tools/evidence/musician/song_folder.h, the test program tests/evidence/musician/test_musician.cpp and its CMake registration) is in place

## Phase 2: Foundational

- [ ] T002 Add the command factory to tools/evidence/commands.h and tools/evidence/commands.cpp and the source to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the whole feature

**Independent test**: CTest `backlog.cap_0171.ac01_section_source_and_deltas`.

- [ ] T003 [US1] Implement `song-report` in tools/evidence/musician/song_report.cpp: readChart + expandChart (refuse `evidence.song_report.chart` for --chart or --before), section of each note from its trace placement `s<N>.`, authored when trace.derivation is empty else engine, source authored/engine/mixed/empty with both counts
- [ ] T004 [US1] Add deltas and unknowns in tools/evidence/musician/song_report.cpp: match sections by name and occurrence; notes as (lane, start minus section start, pitch, length) multisets on the written grid; {notes_added, notes_removed, bars_before, bars_after}; unknowns `no_earlier_version`, `new_section`; song-level `unplaced_notes`, `removed_sections`
- [ ] T005 [US1] Add case section_source_and_deltas to tests/evidence/musician/test_musician.cpp (planted industrial chart: a written section, a TAKE section, a section with a LAYER; an earlier version with one note less and one section missing) and register CTest backlog.cap_0171.ac01_section_source_and_deltas

## Phase 4: Polish

- [ ] T006 Build Release through the build token and run `ctest -R "^backlog[.]cap_0171[.]ac01_section_source_and_deltas$"` plus the evidence suite for tools/evidence (evidence.*) in build/windows-msvc-ninja/Release
- [ ] T007 Add the command to the CLI reference if the reference check requires it (tests/resources/generated/reference/cli/cli-reference.md)

## Dependencies

Setup → Foundational → US1 → Polish. MG-1512/1514/1515/1516 depend only on MG-1511's foundation (T002-T004 there).

## Parallel opportunities

The five command files are disjoint; their test cases are separate functions of one program.

## Implementation strategy

MVP = US1 (the only story). Commit after each task group.
