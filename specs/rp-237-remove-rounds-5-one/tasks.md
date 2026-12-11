# Tasks: Remove rounds 5: one labelled history area (RP-237)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md. Output `O` = `docs/lab/research-review-audit/rp-237/`.
**Tests**: none requested; quickstart.md checks.

## Phase 1: Setup

- [X] T001 Create `O/`; load RP-189 inventory, registration list and RP-233 allow-list (read only)

## Phase 2: Foundational

- [X] T002 List RP-189 records (dated-record, frozen, registered, parked) still tracked; count full-path readers by area (research.md D2) with a throwaway scan run with `python -I`, holdout paths and the run-rulings and cells files skipped

## Phase 3: User Story 1 - move table (P1)

**Independent test**: quickstart steps 1-3.

- [X] T003 [US1] Write `O/move-table.tsv` with the data-model columns; verdict "can move", "blocked: engineering doc readers" or "stays" by D3; proposed_path empty when verdict is "stays"

## Phase 4: User Story 2 - README draft (P2)

**Independent test**: quickstart step 4.

- [X] T004 [US2] Write `O/history-readme-draft.md`: purpose, finding a record by its old path, kept groups with counts and reasons

## Phase 5: User Story 3 - move procedure (P3)

- [X] T005 [US3] Write `O/README.md`: method in words, counts, the move procedure (recount, sha256 before and after, re-point readers, allow-list update, 0 dangling readers, governance and docs tests through the build token), blockers

## Phase 6: Move (blocked)

- [ ] T006 BLOCKED (this run's no-move rule; RP-234 renames by purpose with the same reader check; engineering B26 and B27, no MG id yet): move the "can move" records, re-point readers, update RP-233's allow-list
- [ ] T007 BLOCKED (engineering B26/B27): move the 6 records read by engineering docs together with the paired engineering change

## Phase 7: Polish

- [X] T008 Run quickstart.md; record results in `specs/rp-237-remove-rounds-5-one/status.md`

## Dependencies

T001 → T002 → T003 → T004/T005 → T008; T006, T007 wait on blockers.
