---

description: "Task list for MG-3625 supplied comparison protocol (implemented; tasks map to the built files and tests)"
---

# Tasks: Supplied comparison protocol (MG-3625, F18)

**Input**: Design documents from `specs/3625-mg-3625-mgchart-supplied-comparison-protocol/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/experiment-protocol.md

**Tests**: Requested by the spec (SC-005): CTest `core.experiment_contract` (contract mode, `f18()`).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Keep CTest `core.experiment_contract` registered (contract mode with the review folder argument and `MG_BIN_DIR` for `mg_evidence`) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add "groups" to the allowed plan keys of `normalized` (allowed after F18: schema, reference, choices, question, budget, objective, original, track, title, goal_only, morph_batches, minimum_gain, groups; later features add card, guards, audibility and keymap) in scripts/experiments/review/experiment.py

## Phase 3: User Story 1 - Existing plans keep running (P1)

**Independent Test**: contract mode expands a four-batch plan to 200 rows ending `D-50`; eligibility at 0.90 refused, 0.90 + 1e-12 accepted.

- [X] T003 [US1] Keep every existing plan and result field unchanged and make the new result keys (`groups`, `outstanding`, `ten_a`) additive in scripts/experiments/review/experiment.py
- [X] T004 [US1] Keep the existing-shape expansion and strict eligibility edge assertions in `contract()` of scripts/experiments/review/tests/test_experiment.py

## Phase 4: User Story 2 - A missing proof never removes an obligation (P1)

**Independent Test**: `conditions` on completed, invalid, pending, skipped and aliased priors.

- [X] T005 [US2] Implement `conditions(choice, rows)` returning (why, unresolved): pending/failed/invalid prior -> "<dep> is <state>"; verified prior lacking the predicate -> "<dep> did not satisfy <predicate>"; aliases resolved first, in scripts/experiments/review/experiment.py
- [X] T006 [US2] Wire `conditions` into the round loop of `run` (unresolved keeps the row pending with reason "unresolved: ..."; false skips) and add `outstanding` to the report; rows are only processed in their own round, so an unresolved row is never retried within the run, in scripts/experiments/review/experiment.py
- [X] T007 [US2] Stop with "required control unresolved" when a control is still pending (after the existing "invalid required control" stop) in scripts/experiments/review/experiment.py
- [X] T008 [US2] Test the five condition cases in `f18()` of scripts/experiments/review/tests/test_experiment.py

## Phase 5: User Story 5 - Refusals for a source mismatch and a lost metric (P1)

**Independent Test**: a stale binding is refused; a lost-metric row is not eligible.

- [X] T009 [US5] Test that `binding` refuses a file whose sha256 differs ("missing, stale or oversized input") and that `eligible` refuses a row with a lost `melody.leap_recovery` despite 0.95/0.95 scores, in `f18()` of scripts/experiments/review/tests/test_experiment.py (rules in scripts/experiments/review/review_queue.py)

## Phase 6: User Story 3 - Declared linked groups are judged as a whole (P2)

**Independent Test**: qualified group with attribution "unknown"; unqualified group with attribution "unresolved"; malformed groups refused.

- [X] T010 [US3] Implement `check_groups(groups, ids)` ("list of at most 64"; keys only id, primary, members, required; unique ids; primary and members supplied; primary not a member; required subset of members) and call it in `run` after `expand` in scripts/experiments/review/experiment.py
- [X] T011 [US3] Implement `group_results(groups, rows)` (qualified, unresolved_required, attribution complete|unknown|unresolved; required members close when completed or skipped) and drop unqualified primaries from the shortlist in scripts/experiments/review/experiment.py
- [X] T012 [US3] Test valid and malformed groups and both group outcomes in `f18()` of scripts/experiments/review/tests/test_experiment.py

## Phase 7: User Story 4 - A final pair needs two separate passing records (P2)

**Independent Test**: O=(0.890,0.840), S=(0.899,0.845); F=(0.901,0.843) fails, F=(0.901,0.846) passes.

- [X] T013 [US4] Implement `record(row, base, floor)` (strict: chart > 0.90, all deltas > floor, same terms, same lead, comparable, hard_gate; vs step also row strict) and `link_records(vs_original, vs_step)` (same final pair, both strict, deltas never summed) in scripts/experiments/review/experiment.py
- [X] T014 [US4] Attach `ten_a` to every eligible row when `original` is bound and AND `useful` with its pass in `run` in scripts/experiments/review/experiment.py
- [X] T015 [US4] Test both 10A finals, different final pairs, mismatched lead and equality at 0.90 in `f18()` of scripts/experiments/review/tests/test_experiment.py

## Phase 8: Polish & Cross-Cutting

- [X] T016 [P] Document `when` unknowns, `groups` and `ten_a` in the experiment section of docs/cli/README.md
- [X] T017 Run `core.experiment_contract` in the Release suite per quickstart.md (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: core.experiment_contract passed)
- [X] T018 Confirm the runner reads only local bound files, opens no network connection and never adopts a result (shortlist only, no pointer change) in scripts/experiments/review/experiment.py, per FR-013

## Dependencies

- T001-T002 first. US1 and US5 are independent tests of existing rules. US2, US3 and US4 each change `run` in experiment.py, so their wiring tasks (T006, T011, T014) run in order.

## Parallel Example

- T016 (README) runs in parallel with any experiment.py task.

## Implementation Strategy

MVP: US1 + US2 + US5 (compatibility, no silent skips, ledger refusals); then groups (US3) and 10A (US4).

## Verification (speckit-implement, 2026-12-17)

Checked against main 2a88e4b76; scripts/experiments/review is unchanged since gate 20261217T051341Z, where
`core.experiment_contract` passed. `conditions`, `check_groups`, `group_results`, `record`, `link_records`, the
`outstanding` list, the "required control unresolved" stop and the `ten_a` attachment are in experiment.py; `f18()` in
tests/test_experiment.py covers the five condition cases, groups, the 10A records, the lost-metric refusal and the stale
binding. experiment.py imports no network module; `handoff` writes only the run folder. T017 waits for the local
Release run on this branch.
