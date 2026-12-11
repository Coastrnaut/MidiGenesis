# Tasks: Test-report pilot acceptance (RP-228)

> **PARKED until rc.2.** Only Phase 0 (the parked record) is done now. Every implementation task below stays
> unticked as "blocked: parked until rc.2" until rc.2 exists and the owner gives Wave 0 activation; this feature is never deleted or
> archived in a documentation restructure.

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-228-test-report-pilot-acceptance/`
**Tests**: none requested; quickstart.md holds the checks.

## Phase 0: Parked record (done now)

- [x] T001 Write spec, clarifications, plan, research, data model, quickstart and checklists in specs/rp-228-test-report-pilot-acceptance/
- [x] T002 Confirm the parked status (no outputs made, no folder under docs/lab/research-review-audit/rp-228/) in specs/rp-228-test-report-pilot-acceptance/status.md

## Phase 1: Setup

- [ ] T003 Record the unpark (rc.2 and the owner's Wave 0 words) in the research ledger notes for RP-228 in docs/lab/paper/ledger.json (blocked: parked until rc.2)
- [ ] T004 Create docs/lab/research-review-audit/rp-228/README.md with purpose and method in words (blocked: parked until rc.2)

## Phase 2: Foundational

- [ ] T005 Confirm MG-1174's pilot scope and the result file format named there; write both in docs/lab/research-review-audit/rp-228/README.md (blocked: parked until rc.2)

## Phase 3: User Story 1 - Written criteria before the pilot (P1)

- [ ] T006 [US1] Write each criterion in plain English with one fixture name and expected outcome (every criterion names exactly one fixture) in docs/lab/research-review-audit/rp-228/criteria.md (blocked: parked until rc.2)
- [ ] T007 [US1] Record the criteria commit and the pilot commit order in docs/lab/research-review-audit/rp-228/README.md (blocked: parked until rc.2)

## Phase 4: User Story 2 - Planted fixtures (P2)

- [ ] T008 [P] [US2] Build at least three compatible made-up result files with expected counts in docs/lab/research-review-audit/rp-228/fixtures/ (blocked: parked until rc.2)
- [ ] T009 [P] [US2] Build at least three incompatible made-up result files (missing required field, wrong nesting, unknown status) with expected refusal in docs/lab/research-review-audit/rp-228/fixtures/ (blocked: parked until rc.2)

## Phase 5: User Story 3 - Review verdict (P3)

- [ ] T010 [US3] Record PASS, FAIL or NOT ADOPTED with one line per criterion and the reviewed pilot commit in docs/lab/research-review-audit/rp-228/verdict.md (blocked: parked until rc.2)

## Phase 6: Polish

- [ ] T011 Run every quickstart check in specs/rp-228-test-report-pilot-acceptance/quickstart.md and write the results in specs/rp-228-test-report-pilot-acceptance/status.md (blocked: parked until rc.2)
- [ ] T012 Report to the PM with counts and paths; ask for the ledger record of RP-228 in docs/lab/paper/ledger.json (blocked: parked until rc.2)

## Dependencies

Phase 0 done. Phase 1 waits on rc.2 and Wave 0. Phase 2 waits on Phase 1 and the named engineering feature. User
stories run in priority order; tasks marked [P] use different files and can run side by side. Polish comes last.

## Implementation strategy

MVP is User Story 1 after unparking; the others follow in order. Nothing beyond Phase 0 runs while parked.
