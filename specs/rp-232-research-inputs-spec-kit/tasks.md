# Tasks: Research inputs to Spec Kit retirement (RP-232)

> **PARKED until rc.2.** Only Phase 0 (the parked record) is done now. Every implementation task below stays
> unticked as "blocked: parked until rc.2" until rc.2 exists and the owner gives Wave 0 activation; this feature is never deleted or
> archived in a documentation restructure.

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-232-research-inputs-spec-kit/`
**Tests**: none requested; quickstart.md holds the checks.

## Phase 0: Parked record (done now)

- [x] T001 Write spec, clarifications, plan, research, data model, quickstart and checklists in specs/rp-232-research-inputs-spec-kit/
- [x] T002 Confirm the parked status (no outputs made, no folder under docs/lab/research-review-audit/rp-232/) in specs/rp-232-research-inputs-spec-kit/status.md

## Phase 1: Setup

- [ ] T003 Record the unpark (rc.2 and the owner's Wave 0 words) in the research ledger notes for RP-232 in docs/lab/paper/ledger.json (blocked: parked until rc.2)
- [ ] T004 Create docs/lab/research-review-audit/rp-232/README.md with purpose and method in words (blocked: parked until rc.2)

## Phase 2: Foundational

- [ ] T005 Write the reader list (registration list read only, paper citations, rulings, research ledger evidence) and the inventory method in words in docs/lab/research-review-audit/rp-232/README.md (blocked: parked until rc.2)

## Phase 3: User Story 1 - Complete pin inventory (P1)

- [ ] T006 [US1] Write pin rows (path, commit, blob hash taken from git for that commit and path, reader) in docs/lab/research-review-audit/rp-232/pins.md (blocked: parked until rc.2)
- [ ] T007 [US1] A second reader recounts by the written method and records the count in docs/lab/research-review-audit/rp-232/README.md (blocked: parked until rc.2)

## Phase 4: User Story 2 - No pinned folder retired (P2)

- [ ] T008 [US2] Compare each retirement list with the pin rows (BLOCK if any pinned folder is listed) in docs/lab/research-review-audit/rp-232/wave-reviews.md; review part also waits for X06 and the owner amendment (blocked: parked until rc.2)

## Phase 5: User Story 3 - Per-wave review verdict (P3)

- [ ] T009 [US3] Record PASS or BLOCK per wave, plus a resolver sample with matching blob hashes, in docs/lab/research-review-audit/rp-232/wave-reviews.md (blocked: parked until rc.2)

## Phase 6: Polish

- [ ] T010 Run every quickstart check in specs/rp-232-research-inputs-spec-kit/quickstart.md and write the results in specs/rp-232-research-inputs-spec-kit/status.md (blocked: parked until rc.2)
- [ ] T011 Report to the PM with counts and paths; ask for the ledger record of RP-232 in docs/lab/paper/ledger.json (blocked: parked until rc.2)

## Dependencies

Phase 0 done. Phase 1 waits on rc.2 and Wave 0. Phase 2 waits on Phase 1 and the named engineering feature. User
stories run in priority order; tasks marked [P] use different files and can run side by side. Polish comes last.

## Implementation strategy

MVP is User Story 1 after unparking; the others follow in order. Nothing beyond Phase 0 runs while parked.
