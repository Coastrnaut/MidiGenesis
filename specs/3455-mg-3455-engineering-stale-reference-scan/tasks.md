# Tasks: Stale-reference scan of engineering docs and code comments

**Input**: Design documents from `specs/3455-mg-3455-engineering-stale-reference-scan/`

**Prerequisites**: plan.md, spec.md, research.md

**Tests**: named per task; no build and no CTest run by this agent.

## Phase 1: Setup

- [ ] T001 Scan the base revision over `docs/lab/engineering/` and the comments of `src/`, `tools/`, `tests/`, `cmake/` (FR-001, FR-002)
- [ ] T002 List the files changed by `feat/mg-1112-1122-docs-moves`, the registration files and the files pinned by a recorded hash (FR-004, FR-005)

## Phase 2: User Story 1 - Instructions that work (P1)

- [ ] T003 [US1] Fix the live pointers in living pages under `docs/lab/engineering/` (FR-004)
- [ ] T004 [US1] Fix the live pointers in comments under `src/` and `tests/` (FR-004, FR-006)
- [ ] T005 [US1] Repeat the scan on the changed tree: 0 unfixed live instructions (SC-002)
- [ ] T006 [US1] Check that every changed code line is a comment, that no protected file changed and that no area gained a line with round wording (FR-005 to FR-007, SC-003)

## Phase 3: User Story 2 - A table that explains what stays (P2)

- [ ] T007 [US2] Write `evidence/stale-refs.tsv` with the columns of `data-model.md`; "every hit is counted in exactly one row; the sum of `hits` equals the scan's hit count" (FR-003, SC-001)
- [ ] T008 [US2] Write the scan rules, counts, the living pages under `rounds/`, noted hits for the lead and CTest names to `evidence/README.md` (FR-004)

## Dependencies

Phase 1 before Phase 2; the table is written after the fixes so that it shows the final classes.

## Implementation Strategy

User Story 1 gives the value; the table explains the rest.
