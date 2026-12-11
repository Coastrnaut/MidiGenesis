# Tasks: Curated internal research view for the manual (RP-231)

> **PARKED until rc.2.** Only Phase 0 (the parked record) is done now. Every implementation task below stays
> unticked as "blocked: parked until rc.2" until rc.2 exists and the owner gives Wave 0 activation; this feature is never deleted or
> archived in a documentation restructure.

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-231-curated-internal-research-view/`
**Tests**: none requested; quickstart.md holds the checks.

## Phase 0: Parked record (done now)

- [x] T001 Write spec, clarifications, plan, research, data model, quickstart and checklists in specs/rp-231-curated-internal-research-view/
- [x] T002 Confirm the parked status (no outputs made, no folder under docs/lab/research-review-audit/rp-231/) in specs/rp-231-curated-internal-research-view/status.md

## Phase 1: Setup

- [ ] T003 Record the unpark (rc.2 and the owner's Wave 0 words) in the research ledger notes for RP-231 in docs/lab/paper/ledger.json (blocked: parked until rc.2)
- [ ] T004 Create docs/lab/research-review-audit/rp-231/README.md with purpose and method in words (blocked: parked until rc.2)

## Phase 2: Foundational

- [ ] T005 Read the RP-189 inventory at the unpark commit and the MG-1175 view list; record both in docs/lab/research-review-audit/rp-231/README.md (blocked: parked until rc.2)

## Phase 3: User Story 1 - Link list that resolves offline (P1)

- [ ] T006 [US1] Write link rows (label, target path, commit, view kind, owner class; target exists offline and is research-owned) in docs/lab/research-review-audit/rp-231/links.md (blocked: parked until rc.2)

## Phase 4: User Story 2 - Clean public allowlist draft (P2)

- [ ] T007 [US2] Write the allowlist draft (no private or sealed path, checked by names only; publishes nothing) in docs/lab/research-review-audit/rp-231/allowlist-draft.md (blocked: parked until rc.2)

## Phase 5: User Story 3 - DOCMOD-15 amendment text (P3)

- [ ] T008 [US3] Write old wording, new wording and the steer 11.10 Q9 basis for owner decision in docs/lab/research-review-audit/rp-231/docmod-15-amendment.md (blocked: parked until rc.2)

## Phase 6: Polish

- [ ] T009 Run every quickstart check in specs/rp-231-curated-internal-research-view/quickstart.md and write the results in specs/rp-231-curated-internal-research-view/status.md (blocked: parked until rc.2)
- [ ] T010 Report to the PM with counts and paths; ask for the ledger record of RP-231 in docs/lab/paper/ledger.json (blocked: parked until rc.2)

## Dependencies

Phase 0 done. Phase 1 waits on rc.2 and Wave 0. Phase 2 waits on Phase 1 and the named engineering feature. User
stories run in priority order; tasks marked [P] use different files and can run side by side. Polish comes last.

## Implementation strategy

MVP is User Story 1 after unparking; the others follow in order. Nothing beyond Phase 0 runs while parked.
