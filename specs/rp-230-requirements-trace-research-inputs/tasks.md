# Tasks: Requirements trace, research inputs (RP-230)

> **PARKED until rc.2.** Only Phase 0 (the parked record) is done now. Every implementation task below stays
> unticked as "blocked: parked until rc.2" until rc.2 exists and the owner gives Wave 0 activation; this feature is never deleted or
> archived in a documentation restructure.

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-230-requirements-trace-research-inputs/`
**Tests**: none requested; quickstart.md holds the checks.

## Phase 0: Parked record (done now)

- [x] T001 Write spec, clarifications, plan, research, data model, quickstart and checklists in specs/rp-230-requirements-trace-research-inputs/
- [x] T002 Confirm the parked status (no outputs made, no folder under docs/lab/research-review-audit/rp-230/) in specs/rp-230-requirements-trace-research-inputs/status.md

## Phase 1: Setup

- [ ] T003 Record the unpark (rc.2 and the owner's Wave 0 words) in the research ledger notes for RP-230 in docs/lab/paper/ledger.json (blocked: parked until rc.2)
- [ ] T004 Create docs/lab/research-review-audit/rp-230/README.md with purpose and method in words (blocked: parked until rc.2)

## Phase 2: Foundational

- [ ] T005 Read MG-1176 and MG-1177 layer formats and MG-1181 wave plan; record their commits in docs/lab/research-review-audit/rp-230/README.md (blocked: parked until rc.2)

## Phase 3: User Story 1 - Sourced input rows (P1)

- [ ] T006 [US1] Write input rows (kind, text, sources with path and commit, target layer; at least one source) in docs/lab/research-review-audit/rp-230/inputs.md (blocked: parked until rc.2)

## Phase 4: User Story 2 - Every obligation disposed (P2)

- [ ] T007 [US2] Record exactly one disposition per research obligation, with owner words for any dropped one, in docs/lab/research-review-audit/rp-230/dispositions.md (blocked: parked until rc.2)

## Phase 5: User Story 3 - Loss audit and non-writer review (P3)

- [ ] T008 [US3] Run research's loss-audit share on each MG-1181 wave before signing (0 obligations lost or BLOCK) in docs/lab/research-review-audit/rp-230/wave-audits.md (blocked: parked until rc.2)
- [ ] T009 [US3] A non-writer records PASS or fixes in docs/lab/research-review-audit/rp-230/review.md (blocked: parked until rc.2)

## Phase 6: Polish

- [ ] T010 Run every quickstart check in specs/rp-230-requirements-trace-research-inputs/quickstart.md and write the results in specs/rp-230-requirements-trace-research-inputs/status.md (blocked: parked until rc.2)
- [ ] T011 Report to the PM with counts and paths; ask for the ledger record of RP-230 in docs/lab/paper/ledger.json (blocked: parked until rc.2)

## Dependencies

Phase 0 done. Phase 1 waits on rc.2 and Wave 0. Phase 2 waits on Phase 1 and the named engineering feature. User
stories run in priority order; tasks marked [P] use different files and can run side by side. Polish comes last.

## Implementation strategy

MVP is User Story 1 after unparking; the others follow in order. Nothing beyond Phase 0 runs while parked.
