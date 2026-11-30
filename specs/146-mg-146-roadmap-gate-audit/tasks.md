# Tasks: MG-146 Roadmap gate audit

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ledger-cli.md, quickstart.md
**Tests**: required (constitution V test-first)

## Phase 1: Setup

- [x] T001 Create `.autonomy/evidence/MG-146/`. Record a red run of the new tests (written in T002) before implementation to `.autonomy/evidence/MG-146/red.log`.

## Phase 2: Tests first

- [x] T002 Add `tests/scripts/test_round2_audit.py`. It uses `MG_LEDGER_PATH`, a scratch ledger copied from `.autonomy/ledger.json`, a scratch spec directory and scratch manifests under a temp directory. Spec and evidence paths are absolute so that `ledger.py` honours them.
  - **Clean case**: the real ledger validates with zero violations (SC-002).
  - **SC-001 defects, 13 of 13.** For a round-2 pass, each of the following is rejected:
    1. a check not in any manifest (wrong hash);
    2. a manifest with a different `source_revision`;
    3. a manifest with `worktree_dirty` true;
    4. a missing manifest file;
    5. `spec.md` changed after the gated revision. Simulate this with a `source_revision` older than the last commit that touched that feature's `spec.md`.
    6. a missing `plan.md`;
    7. an unchecked task;
    8. an unchecked checklist item;
    9. a `[NEEDS CLARIFICATION` marker;
    10. a predecessor that is unknown;
    11. a predecessor that is later than the feature;
    12. a predecessor that does not match the plan;
    13. a blocked real-validation sub-gate with no note.

    Also, a removed ID (dropping the last feature from the ledger) is rejected.
  - **owner-review**: `--check` passes on the committed report and fails on a ledger that has a new blocked feature.

## Phase 3: User Story 1, fabricated and stale passes (P1)

- [x] T003 [US1] In `scripts/ledger.py`, add `round2_rules()`, called from `validate()` for IDs >= MG-137 with state `pass`. It covers manifest traceability (name, command, exit code, log, log hash, run id), the manifest `source_revision` and `worktree_dirty`, and the stale `spec.md`/`plan.md` check using `git log --format=%H <rev>..HEAD -- <spec>/spec.md <spec>/plan.md`. Paths resolve as ROOT/path unless they are absolute.

## Phase 4: User Story 2, specs and dependencies (P1)

- [x] T004 [US2] Add the spec-completeness rule to `scripts/ledger.py`: the four documents exist, there is no `- [ ]` in `tasks.md` or `checklists/*.md`, and there is no `[NEEDS CLARIFICATION` in `spec.md`.
- [x] T005 [US2] Add the dependency rule to `scripts/ledger.py` for all features: every predecessor must be known and earlier, and the predecessor list must equal `parse_spec()`.
- [x] T006 [US2] Repair the ledger gaps found by the probe:
  - tick `specs/138-*/tasks.md` T015 and `specs/222-*/tasks.md` T014, each with an inline note citing its evidence: the MG-138 gate manifest and ledger record, and commit a4bb07d respectively;
  - add ledger notes via `ledger.py set ... --note`.

## Phase 5: User Story 3, owner review (P2)

- [x] T007 [US3] Add the blocked real-validation note rule and the `owner-review [--write|--check]` command to `scripts/ledger.py`. The report has three sections:
  - blocked features with their blockers;
  - real-validation sub-gates that are pending or blocked, with their scope and notes;
  - autonomous decisions: divergences, plus notes matching "not owner approval", "lead session", "autonomous" or "owner".
- [x] T008 [US3] Generate `docs/round2-owner-review.md`, register CTest `governance.owner_review` (`ledger.py owner-review --check`) and `governance.round2_audit` (`tests/scripts/test_round2_audit.py`) in `tests/CMakeLists.txt`, and link the report from the README documentation table.

## Phase 6: Polish

- [x] T009 Run the tests and `ledger.py validate` until green; record `.autonomy/evidence/MG-146/green.log`.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.
