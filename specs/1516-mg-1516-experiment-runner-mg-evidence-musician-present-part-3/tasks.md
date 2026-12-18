# Tasks: Cleanup space report keeps reuse fragments (MG-1516)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest).

## Phase 1: Setup

- [ ] T001 Confirm the shared foundation of MG-1511 (tools/evidence/musician/song_folder.h, the test program tests/evidence/musician/test_musician.cpp and its CMake registration) is in place

## Phase 2: Foundational

- [ ] T002 Add the command factory to tools/evidence/commands.h and tools/evidence/commands.cpp and the source to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the whole feature

**Independent test**: CTest `backlog.cap_0171.ac04_cleanup_reports_space_keeps_reuse`.

- [ ] T003 [US1] Implement `fragments mark` in tools/evidence/musician/fragments.cpp: reuse list `fragments/reuse.json` (`mg.evidence.reuse/1`, keep sorted and unique, no path separator), --unmark, `evidence.fragments.not_found` for a name that is not a file in fragments/
- [ ] T004 [US1] Implement `fragments cleanup` in tools/evidence/musician/fragments.cpp: read the reuse list and the record's `fragments/` files first (refuse `evidence.fragments.reuse_unreadable` / `record_unreadable` before deleting), delete only unlisted, unrecorded regular files directly in fragments/ (never reuse.json), --dry-run, report `mg.evidence.fragments_cleanup/1` with available_bytes = std::filesystem::space(DIR).available read after the cleanup, and the text line in bytes and MiB (one decimal)
- [ ] T005 [US1] Add case cleanup_reports_space_keeps_reuse to tests/evidence/musician/test_musician.cpp (four fragments, one marked, one recorded: the marked and recorded survive byte for byte, two removed, freed bytes equal their sizes, available > 0; dry run deletes nothing; unreadable reuse list refused with nothing deleted) and register CTest backlog.cap_0171.ac04_cleanup_reports_space_keeps_reuse

## Phase 4: Polish

- [ ] T006 Build Release through the build token and run `ctest -R "^backlog[.]cap_0171[.]ac04_cleanup_reports_space_keeps_reuse$"` plus the evidence suite for tools/evidence (evidence.*) in build/windows-msvc-ninja/Release
- [ ] T007 Add the command to the CLI reference if the reference check requires it (tests/resources/generated/reference/cli/cli-reference.md)

## Dependencies

Setup → Foundational → US1 → Polish. MG-1512/1514/1515/1516 depend only on MG-1511's foundation (T002-T004 there).

## Parallel opportunities

The five command files are disjoint; their test cases are separate functions of one program.

## Implementation strategy

MVP = US1 (the only story). Commit after each task group.
