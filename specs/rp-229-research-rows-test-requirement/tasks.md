# Tasks: Research rows of the test-to-requirement mapping file (RP-229)

> **PARKED until rc.2.** Only Phase 0 (the parked record) is done now. Every implementation task below stays
> unticked as "blocked: parked until rc.2" until rc.2 exists and the owner gives Wave 0 activation; this feature is never deleted or
> archived in a documentation restructure.

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-229-research-rows-test-requirement/`
**Tests**: none requested; quickstart.md holds the checks.

## Phase 0: Parked record (done now)

- [x] T001 Write spec, clarifications, plan, research, data model, quickstart and checklists in specs/rp-229-research-rows-test-requirement/
- [x] T002 Confirm the parked status (no outputs made, no folder under docs/lab/research-review-audit/rp-229/) in specs/rp-229-research-rows-test-requirement/status.md

## Phase 1: Setup

- [ ] T003 Record the unpark (rc.2 and the owner's Wave 0 words) in the research ledger notes for RP-229 in docs/lab/paper/ledger.json (blocked: parked until rc.2)
- [ ] T004 Create docs/lab/research-review-audit/rp-229/README.md with purpose and method in words (blocked: parked until rc.2)

## Phase 2: Foundational

- [ ] T005 Read MG-1174's mapping file format and adapter notes; record the format version in docs/lab/research-review-audit/rp-229/README.md (blocked: parked until rc.2)

## Phase 3: User Story 1 - Every research requirement mapped (P1)

- [ ] T006 [US1] List claims C01..C20, registered endpoints and metric guards with source records (each listed once) in docs/lab/research-review-audit/rp-229/requirements.md (blocked: parked until rc.2)
- [ ] T007 [US1] Write one research row per requirement (test name or no test; reason required for no test; no pass or fail status) for hand-off to MG-1174's mapping file, drafted in docs/lab/research-review-audit/rp-229/rows.md (blocked: parked until rc.2)

## Phase 4: User Story 2 - Missing and stale results visible (P2)

- [ ] T008 [US2] Describe one planted missing and one planted stale row and the expected display in docs/lab/research-review-audit/rp-229/README.md (blocked: parked until rc.2)

## Phase 5: User Story 3 - Independent 10% check (P3)

- [ ] T009 [US3] A second reader who wrote no rows checks every tenth row, rounded up, and records agree or disagree in docs/lab/research-review-audit/rp-229/check.md (blocked: parked until rc.2)

## Phase 6: Polish

- [ ] T010 Run every quickstart check in specs/rp-229-research-rows-test-requirement/quickstart.md and write the results in specs/rp-229-research-rows-test-requirement/status.md (blocked: parked until rc.2)
- [ ] T011 Report to the PM with counts and paths; ask for the ledger record of RP-229 in docs/lab/paper/ledger.json (blocked: parked until rc.2)

## Dependencies

Phase 0 done. Phase 1 waits on rc.2 and Wave 0. Phase 2 waits on Phase 1 and the named engineering feature. User
stories run in priority order; tasks marked [P] use different files and can run side by side. Polish comes last.

## Implementation strategy

MVP is User Story 1 after unparking; the others follow in order. Nothing beyond Phase 0 runs while parked.
