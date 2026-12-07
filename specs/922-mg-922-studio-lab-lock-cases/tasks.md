# Tasks: `studio lab lock-cases` and `studio auto log --trace` (MG-922)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/lock-cases-cli.md, quickstart.md
**Tests**: required by the spec (SC-005: `core.r7_lock_cases`, `cli.r7_lock_cases`, `core.r7_auto_trace`, `cli.r7_auto_trace`).

## Phase 1: Setup

- [x] T001 Add core.r7_lock_cases (args: the two committed cases.json files), core.r7_auto_trace, cli.r7_lock_cases and cli.r7_auto_trace to tests/r7/analysis_outputs/analysis_outputs.cmake

## Phase 2: Foundational

- [x] T002 CPython 3.12 random.Random port (string seed version 2 with sha512, int seed, init_by_array, genrand_uint32, getrandbits, randbelow, randrange, shuffle) in include/midigenesis/analysis/py_random.h

## Phase 3: User Story 1 - the frozen case sets (P1)

**Goal**: case sets equal make_cases(). **Independent test**: `core.r7_lock_cases`, `cli.r7_lock_cases`.

- [x] T003 [US1] e06Cases, e60Cases (default eight workspaces, 5 per class; other songs and sizes for tests) and casesSha256 (sha256 of the compact canonical dump) in src/analysis/lock_cases.cpp, declared in include/midigenesis/analysis/lock_cases.h with kLockCasesSchema "mg.lock_cases/1"
- [x] T004 [US1] Command `lab lock-cases` (--mode e06|e60 checked by the command, `studio.usage.mode`; result schema, mode, source, count, cases_sha256, cases; catalog row with exits 0 1 2, closed param schema, output schema, side effect read, base revision none, examples) in src/cli/studio_lab_lock_cases.cpp; register in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [x] T005 [US1] Core test: CPython random vectors, both sets equal the committed cases.json, counts and ids, sha stability, seeded per workspace, in tests/r7/analysis_outputs/lock_cases_check.cpp (r7_lock_cases_check)
- [x] T006 [US1] CLI test: both modes equal cases.json, count, 64-hex sha, runs and hosts identical, in tests/r7/analysis_outputs/lock_cases_cli.cmake

## Phase 4: User Story 2 - the E29 trace (P1)

**Goal**: trace values equal e29. **Independent test**: `core.r7_auto_trace`, `cli.r7_auto_trace`.

- [x] T007 [US2] autoTrace (e29 summary, best_trace by the objective padded to the budget, share, auc as a plain mean, first_full, stop_index rule D, plan_ok_at_first) and autoTraceCensus (distinct shares, seed_sensitive, by_construction/contrast labels) in src/analysis/auto_trace.cpp, declared in include/midigenesis/analysis/auto_trace.h (kAutoTraceSchema "mg.auto_trace/1", kAutoTraceBudget 12)
- [x] T008 [US2] `auto log --trace [--trace-budget 1..64] [--census-runs N1,...]` in src/cli/studio_auto.cpp (kLogParams, output schema with trace and census, a --trace example) and the option map (`trace` flag, `trace-budget`, `census-runs`) in src/cli/studio_core.cpp
- [x] T009 [US2] Core test on hand-built records: objective order, padding, constant curve, budget 1, the cap of 8, nulls, census, in tests/r7/analysis_outputs/lock_cases_check.cpp (r7_auto_trace_check)
- [x] T010 [US2] Equivalence: unchanged e06/e60 make_cases against the command (and the sha against Python's compact dump); unchanged e29 functions on real `auto log` output of three offline runs on tests/fixtures/mgl/genres/pop.mgl, pinned in tests/fixtures/r7/auto_trace/oracle.json; per-field comparison and the proposed path-map rows in specs/922-mg-922-studio-lab-lock-cases/equivalence.md
- [x] T011 [US2] CLI test: condition-9 key presence on the real log, evaluations = the log's check steps, oracle values, census, hosts, in tests/r7/analysis_outputs/auto_trace_cli.cmake

## Phase 5: User Story 3 - refusals (P2)

- [x] T012 [US3] CLI cases: lock-cases without or with a bad mode; --trace-budget 0, --trace-budget without --trace, --census-runs x, an unknown census run, in lock_cases_cli.cmake and auto_trace_cli.cmake

## Phase 6: Polish

- [x] T013 Regenerate the command catalog, studio action audit and studio client api block with `cmake -DREASON=... -DCLASS=catalogs -P cmake/goldens_update.cmake`
- [x] T014 Confirm scripts/experiments/e06, e60, e29 unchanged (FR-013) and both commands write nothing (FR-008); build Release and run `ctest -R "^(core|cli)\.r7_(lock_cases|auto_trace)$"`; the full Release ctest runs once for the group after the final `git merge main`

## Requirement coverage

FR-001 T002, T003, T005; FR-002 T003, T006; FR-003 T004, T013; FR-004 T008; FR-005 T007, T009, T011; FR-006 T007, T009, T011;
FR-007 T013; FR-008 T004, T008, T014; FR-009 T003, T007; FR-010 T005, T006, T009-T011; FR-011 T010; FR-012 T011; FR-013 T014.
SC-001 T005, T006, T010; SC-002 T010, T011; SC-003 T009; SC-004 T012; SC-005 T014.

## Dependencies

T002 before T003; T003 before T004-T006; T007 before T008-T011; T013 after T004 and T008; T014 last.

## Implementation strategy

MVP = US1 (T001-T006); US2 adds the trace; US3 the refusal cases; polish regenerates catalogs.
