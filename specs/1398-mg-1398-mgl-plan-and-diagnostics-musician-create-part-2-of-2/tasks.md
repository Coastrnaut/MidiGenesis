# Tasks: Decompile returns the plan the song was made from (MG-1398)

**Input**: spec.md, plan.md, contracts/decompile.md. The acceptance text asks for a test.

## Phase 1: User Story 1 - get the plan back (P1)

- [X] T001 [US1] Optional plan text in the project header, read and write: include/midigenesis/core/project.h, src/core/project.cpp (FR-001, FR-005)
- [X] T002 [US1] `decompile` with a plan: compile it with the stored seed, return it when the songs are equal: src/mgl/decompiler.cpp (FR-002)
- [X] T003 [US1] `mgl compile --project` and `mgl import --project` keep the plan; `mgl decompile` uses it: src/cli/mgl_cli.cpp (FR-001, FR-002)

## Phase 2: User Story 2 - never a wrong plan (P1)

- [X] T004 [US2] Exact notes and the note `mgl.decompile.plan_not_used` on any difference: src/mgl/decompiler.cpp, src/mgl/diagnostic_registry.cpp (FR-003)
- [X] T005 [US2] Option `--notes`, and the existing exact-note test uses it: src/cli/mgl_cli.cpp, tests/mgl/CMakeLists.txt (FR-004)

## Phase 3: Test and guide

- [X] T006 tests/cli/mgl_plan_level_roundtrip.cmake (`mgl.decompile.plan_level_roundtrip`): round trip, names, one-note change, `--notes` (SC-001, SC-002)
- [X] T007 Describe it in docs/lab/reference/mgl/README.md
- [X] T008 Run the test and the recorded project hashes (run deferred to the final test run) (FR-005) (met: mgl.decompile.plan_level_roundtrip, and with recorded hashes core.r6_studio_branch_stock_hashes (song states) and regression.x1_census (MIDI files) passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006.

## Phase 4: Convergence

- [X] T009 Plant a real one-note change in tests/cli/mgl_plan_level_roundtrip.cmake; only a changed title was tested per SC-002, US2/AC1 (partial)
- [X] T010 Name the compile options that no plan keeps in the hint of `mgl.decompile.plan_not_used` and in docs/lab/reference/mgl/README.md; it blamed an edit that never happened per FR-003 (contradicts)

## Phase 5: Convergence (a test for each half)

- [x] T011 mgl.decompile.plan_level_roundtrip: a kept plan that no longer compiles, the plan only in the file's header, and a project without a plan read as its notes without the remark, per FR-003 and FR-005 (partial) (written, not run)
