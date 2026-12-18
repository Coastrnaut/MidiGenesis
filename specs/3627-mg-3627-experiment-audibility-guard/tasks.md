---

description: "Task list for MG-3627 experiment audibility guard (implemented; tasks map to the built files and tests)"
---

# Tasks: Experiment audibility guard (MG-3627)

**Input**: Design documents from `specs/3627-mg-3627-experiment-audibility-guard/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/audibility-guard.md

**Tests**: Requested by the spec (SC-004): CTest `core.experiment_audibility_guard`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register CTest `core.experiment_audibility_guard` (experiment Python `-I -B` running scripts/experiments/review/tests/audibility_guard_test.py, `MG_BIN_DIR` for `mg_evidence`) in tests/cli/CMakeLists.txt
- [X] T002 Add "audibility" and "keymap" to the allowed plan keys of `normalized` in scripts/experiments/review/experiment.py

## Phase 2: Foundational

- [X] T003 Implement `low_notes(parent_raw, child_raw)` returning {track, tick, key, velocity, parent_min} for child notes below the parent's minimum velocity over all parent notes on tracks with the same name, in scripts/experiments/review/experiment.py

## Phase 3: User Story 1 - No new low velocity, no receipt needed (P1)

- [X] T004 [US1] Return {outcome "ok", new_low_notes 0, receipts_needed 0} from `audibility_guard` when there are no low notes, in scripts/experiments/review/experiment.py
- [X] T005 [US1] Test a raise-only child in scripts/experiments/review/tests/audibility_guard_test.py

## Phase 4: User Story 2 - A low cell without a passing receipt is refused, named (P1)

- [X] T006 [US2] Refuse without a binding (reason "no audibility receipts bound", every note listed with status refused, reason "no receipt for this cell") in `audibility_guard`, scripts/experiments/review/experiment.py
- [X] T007 [US2] Call `midigenesis_studio_core studio audibility check CHILD --parent PARENT --setup SETUP --receipts DIR --json` (timeout 120 s, no stdin) and return outcome, new_low_notes, proven, refused and the non-proven notes with cell_id and reason, in scripts/experiments/review/experiment.py
- [X] T008 [US2] Keep only rows whose audibility outcome is "ok" in the shortlist and recommend the first of them in `run`, scripts/experiments/review/experiment.py
- [X] T009 [US2] Test the low note fields, the unbound refusal and the stubbed check verdicts (no receipt, failing receipt, proven) with cell ids, in scripts/experiments/review/tests/audibility_guard_test.py

## Phase 5: User Story 3 - Receipts are bound safely (P1)

- [X] T010 [US3] Require exactly {setup, receipts}, a local request and a setup matching its sha256 (via `binding`), and refuse with "audibility check failed: ..." when the check exits with an error, listing every new low note (track, tick, key, velocity, parent_min) with status refused, in scripts/experiments/review/experiment.py
- [X] T011 [US3] Test a binding without receipts, a setup hash mismatch and a failing check run that still names the low note in scripts/experiments/review/tests/audibility_guard_test.py

## Phase 6: User Story 4 - Kit key map (decision 140) (P2)

- [X] T012 [US4] Implement `keymap_report(spec, parent, child, original, base, title, audibility, remote)` (pinned path and sha256, optional report_only; receipts folder and setup from `audibility` for local runs) over review_evidence.silent_with_receipts in scripts/experiments/review/experiment.py
- [X] T013 [US4] In `run`, record `silent` and `silent_new` for each shortlisted row and turn a refused key-map report into audibility outcome "refused" with reason "decision 140: <code> <count>" in scripts/experiments/review/experiment.py
- [X] T014 [US4] Test silent_new refusal, report_only and an unchanged pair in scripts/experiments/review/tests/audibility_guard_test.py

## Phase 7: Polish & Cross-Cutting

- [X] T015 [P] Document the audibility binding and the guard in the experiment section of docs/cli/README.md
- [X] T016 Confirm the guard never changes scores, eligibility, ranking or the 0.90 gate, and never renders audio or starts REAPER, in scripts/experiments/review/experiment.py
- [X] T017 Run `core.experiment_audibility_guard` in the Release suite per quickstart.md

## Dependencies

- T001-T003 first. US1 and US2 share `audibility_guard` (T004 before T006-T007). US3 extends the binding branch of T007. US4 depends on T008 (shortlist filter).

## Parallel Example

- T015 (README) in parallel with any experiment.py task.

## Implementation Strategy

MVP: US1 + US2 + US3 (the ledger acceptance with safe bindings); then the decision 140 key map (US4).

## Verification (speckit-implement, 2026-12-17)

Checked against main 2a88e4b76 (code unchanged since gate 20261217T051341Z, where `core.experiment_audibility_guard` passed).
T003 is open: with two parent tracks of the same name the later track's minimum replaces the earlier one instead of
taking the lower. T010 and T011 are open: when the check run fails, the refusal does not list the low notes. T017 waits
for the local Release run after those fixes.

## Phase 8: Convergence

- [X] T018 List every new low note (track, tick, key, velocity, parent_min, status refused, reason "audibility check failed") in the refusal returned when `studio audibility check` exits with an error, in scripts/experiments/review/experiment.py per FR-006 (partial)
- [X] T019 Take the parent lane minimum over all parent tracks with the same name instead of the last one, in `low_notes`, scripts/experiments/review/experiment.py per Clarifications Q1 (contradicts)
- [X] T020 Test a failing check run (cells still named) and two same-named parent tracks (lower minimum used) in scripts/experiments/review/tests/audibility_guard_test.py per SC-004 (missing)

## Convergence verification (2026-12-17, slot-3 on proto 6704b3e62)

T003/T019: `low_notes` takes the lower minimum over same-named parent tracks (`min([floor.get(name,128)] + ...)`).
T010/T018: a failing `studio audibility check` run refuses with "audibility check failed: ..." and lists every new
low note with status refused. T011/T020: audibility_guard_test.py covers a binding without receipts, a setup hash
mismatch, a failing check run that still names the note, and two same-named parent tracks. T017: the Release build
passed and `core.experiment_audibility_guard` passed, along with the other `core.experiment_*` tests. One of those,
`core.experiment_runner_fixes`, failed once in the parallel run: its temp folder cleanup hit a locked
package/mg_evidence.exe. It passed when rerun alone, and the file is not touched by this feature.
