# Tasks: Two proposed limits (P3 and P7) are adopted or closed (MG-3534)

**Input**: spec.md, plan.md, research.md (13 dispositions), data-model.md, quickstart.md
**Tests**: no new test; the jargon checks and a scratch name lookup (quickstart.md).

## Phase 1: Setup

- [ ] T001 Re-run research.md's evidence greps on the current tree (label absent, offscreen count, retired names absent from `ctest -N`, files present) before writing

## Phase 2: User Story 1 - P3 and P7 recorded (P1)

**Independent test**: the new section of docs/lab/engineering/backlog.md has one row each for P3 and P7, "not adopted", with reason and look-again condition.

- [ ] T002 [US1] Add the section "Gate-time proposals P3 and P7 and their process asks (MG-3534)" to docs/lab/engineering/backlog.md after "Unallocated and held items", with the lead-decision paragraph (2026-12-18, reversible, owner packet card 29) and rows 1-2 of research.md

## Phase 3: User Story 2 - process asks placed (P1)

**Independent test**: rows 3-13 present, each with one state ("done, not adopted, record only, not carried, open") and a home or reason.

- [ ] T003 [US2] Add rows 3-13 of research.md to the same table in docs/lab/engineering/backlog.md
- [ ] T004 [US2] Add the fuzz-recheck row to the "Unallocated and held items" table in docs/lab/engineering/backlog.md

## Phase 4: Polish

- [ ] T005 Look up every test name in the section in `ctest --preset agent-ninja-release -N`; run docs.jargon_check, _negative and _selftest through the test token
- [ ] T006 Write the results into specs/3534-mg-3534-ratchets-adopt-or-close/quickstart.md "## Result"

## Dependencies

T001 -> T002 -> T003 -> T004 (one file) -> T005 -> T006. No parallel tasks.
