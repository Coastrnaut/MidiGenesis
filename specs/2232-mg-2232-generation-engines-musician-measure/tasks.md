# Tasks: Every engine of a part, with its bars (MG-2232)

**Input**: spec.md, plan.md, research.md, contracts or data model beside this file. Brought up to date with `/speckit-tasks` on 2026-12-13; numbers from before stay, new tasks have higher ones.

Setup and shared ground: nothing to do, the feature uses what exists.

## Phase 1: User Story 1 - See which engine wrote which bars (P1, the whole feature)

**Independent test**: change the engine of some bars of a part and read the overview

- [x] T001 [US1] Write `tests/mgl/engine_coverage_check.cpp` (SC-001, SC-002)
- [x] T002 [US1] Record and list, now in `src/core/engine_record.cpp` and `src/mgl/engine_coverage.cpp` (FR-001, FR-002)
- [x] T003 [US1] Keep the record in the plan operations: `src/mgl/transaction.cpp` (FR-003)
- [x] T004 [US1] Show it in `score.summary`: `src/mcp/tools/inspection_tools.cpp`, `tests/ai/boundary/free-text-fields.tsv` (FR-004, FR-005); a removed part takes its record along: `src/arrange/track_ops.cpp`
- [x] T007 [US1] Regenerated bars get into the record, locked bars between them do not: `src/generators/edit.cpp` (FR-003)
- [x] T008 [US1] The same for variants and for edits placed again: `src/orchestration/variants/variant_jobs.cpp`, `src/workspace/stale_edit.cpp` (FR-003)
- [x] T009 [US1] A list when the engine was changed and no bar written again; no list when sections were moved: `src/mgl/engine_coverage.cpp` (FR-001, edge case)
- [x] T010 [US1] Cases for T007 to T009 in `tests/mgl/engine_coverage_check.cpp`, for a variant in `tests/core_standalone/variant_jobs_check.cpp`, for an edit placed again in `tests/workspace/stale_edit/stale_reapply_check.cpp`

## Phase 2: Finish

- [x] T005 Register the test and its audit row in `tests/test-audit.tsv`; compile
- [X] T006 Run the tests. Run deferred to the final test run. (met: core.engine_coverage and core.part_proposals passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Order

T001 before T002; T002 before all others; T007 before T008. A test is written before the code that it checks. The first phase alone is of use to a person.

## Phase 3: Convergence

- [x] T011 Leave the list out when the plan has no part of this name and the record needs the plan, as after a part was renamed without the plan: `src/mgl/engine_coverage.cpp`, case in `tests/mgl/engine_coverage_check.cpp` per FR-001 (partial)
- [x] T012 Give a new part its own record in a song with a plan, so that a removed part of the same name does not lend it its bars: `src/arrange/part_proposals.cpp`, case in `tests/core_standalone/part_proposals_check.cpp` per FR-002 (partial)
