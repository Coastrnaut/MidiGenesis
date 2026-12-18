# Tasks: Failed run cause class (MG-1515)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md
**Tests**: requested by the acceptance (one planted CTest).

## Phase 1: Setup

- [X] T001 Confirm the shared foundation of MG-1511 (tools/evidence/musician/song_folder.h, the test program tests/evidence/musician/test_musician.cpp and its CMake registration) is in place

## Phase 2: Foundational

- [X] T002 Add the command factory to tools/evidence/commands.h and tools/evidence/commands.cpp and the source to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 (P1) — the whole feature

**Independent test**: CTest `backlog.cap_0171.ac02_failed_run_cause_class`.

- [X] T003 [US1] Implement `run-report` in tools/evidence/musician/run_report.cpp: classes `none, refused_by_model, spend, rate_limit, timeout, malformed, uncertain, interrupted, held, not_sent, record_broken, other` by the spec FR-002 precedence, case-insensitive code words; repairs from `repair` events and `repair-N` sends with the last repair outcome; --failed-only; table and `mg.evidence.run_report/1` with counts
- [X] T004 [US1] Add case failed_run_cause_class to tests/evidence/musician/test_musician.cpp (six planted failures giving six classes with their codes, a failed repaired song with repair_tried yes, an unrepaired one with no, an open send as interrupted) and register CTest backlog.cap_0171.ac02_failed_run_cause_class

## Phase 4: Polish

- [ ] T005 Build Release through the build token and run `ctest -R "^backlog[.]cap_0171[.]ac02_failed_run_cause_class$"` plus the evidence suite for tools/evidence (evidence.*) in build/windows-msvc-ninja/Release
- [ ] T006 Add the command to the CLI reference if the reference check requires it (tests/resources/generated/reference/cli/cli-reference.md)

## Dependencies

Setup → Foundational → US1 → Polish. MG-1512/1514/1515/1516 depend only on MG-1511's foundation (T002-T004 there).

## Parallel opportunities

The five command files are disjoint; their test cases are separate functions of one program.

## Implementation strategy

MVP = US1 (the only story). Commit after each task group.
