---

description: "Task list for MG-643 Round 5 integration and reconciliation"

---

# Tasks: Round 5 integration and reconciliation (MG-643)

**Input**: Design documents from `specs/643-mg-643-round-5-integration-and-reconciliation/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/round5-handoff-check.md, quickstart.md

**Tests**: Required (constitution V, test-first): unit tests for the Round 5 summary and a self-test for the checker,
both written and run red before implementation.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Create the evidence folder `.autonomy/evidence/MG-643/` with a README skeleton (red/green log list, lead commands)

## Phase 2: Foundational

- [X] T002 Register the new CTests in `tests/round5_handoff.cmake` (`docs.round5_handoff`, `docs.round5_handoff_negative`, `governance.final_reconcile_round5_negative`, inside an `if(Python3_EXECUTABLE)` guard) and add one include line to `tests/CMakeLists.txt`

## Phase 3: User Story 2 - Handoff claims checked against the ledger (P1)

**Goal**: a checker that refuses pass claims the ledger lacks. **Independent test**: `--self-test` detects every mutation.

- [X] T003 [US2] Write `scripts/round5_handoff_check.py` with the CLI, constants and a self-test of one mutation per rule R5H1..R5H8 (contract `contracts/round5-handoff-check.md`) whose `check()` is a stub returning no errors; run `--self-test` and save the failing output to `.autonomy/evidence/MG-643/red-handoff-check.log`
- [X] T004 [US2] Implement `check()` in `scripts/round5_handoff_check.py`: sections, Status (preview, HOLD, revision), features table (each MG-612..MG-643 once; status in {`pass`, `merged, record pending`, `pending merge`, `owner hold`, `blocked`, `in progress`}; `pass` only when the ledger state is pass; merged statuses need `specs/NNN-mg-NNN-*`; blocked/failed ledger records shown as `blocked` or `owner hold`; stale rows as info), owner holds (OD-4, MG-642 with a USD amount, MG-621, MG-609, every ROUND5_OWNER_CHECKS key), resume and one-shot blocks, backticked paths exist, no e-mail or profile path; skip with OK when the ledger has no `round5` block

## Phase 4: User Story 1 - Owner reads where Round 5 stands (P1)

**Goal**: `docs/lab/engineering/rounds/round5/handoff.md`. **Independent test**: `python -I scripts/round5_handoff_check.py` prints OK.

- [X] T005 [US1] Collect per-feature facts for MG-612..MG-642 from `specs/*-mg-6NN-*/spec.md`, the merge commits on main and `.autonomy/evidence/MG-6NN/`; list unmerged branches as pending merge without results
- [X] T006 [US1] Write `docs/lab/engineering/rounds/round5/handoff.md` (Status, What changed in Round 5, Round 5 features table, Owner holds, Known follow-ups, Resume, One-shot prompt, Future backlog) and run the checker green; save `.autonomy/evidence/MG-643/green-handoff-check.log`

## Phase 5: User Story 3 - Final reconciliation summarises Round 5 (P2)

**Goal**: `round5` summary in the reconciliation. **Independent test**: `tests/scripts/test_final_reconcile_round5.py`.

- [X] T007 [US3] Write `tests/scripts/test_final_reconcile_round5.py` (643-ID synthetic repos built on the Round 4 suite: incomplete while pending, complete when all pass, owner checks REAL-SONG-R5/BLIND-LISTENING-R5/PROMPT-AB-R5 never counted as passed while pending, R13 for a missing MG-642, no summary without the `round5` block, markdown section and next actions, Round 4 summary stops at MG-611, ledger unchanged); run red and save `.autonomy/evidence/MG-643/red-final-reconcile-round5.log`
- [X] T008 [US3] Implement `ROUND5_OWNER_CHECKS`, `round5_summary`, the markdown section, the console line and the owner next actions in `scripts/final_reconcile.py` (shared helper with the Round 4 summary; Round 4 output unchanged); run green and save `.autonomy/evidence/MG-643/green-final-reconcile-round5.log`

## Phase 6: Polish and cross-cutting

- [X] T009 Run the existing reconciliation, handoff, readiness and Round 4 suites (`tests/scripts/test_final_reconcile_round4.py`, `scripts/handoff_check.py --self-test`, `scripts/final_reconcile.py verify`) for regressions; save logs under `.autonomy/evidence/MG-643/`
- [X] T010 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` against an existing configured build if the worktree has one, else the Python checks directly; record the result and the limitation in `.autonomy/evidence/MG-643/README.md`
- [X] T011 Write the lead's end-of-round commands (merge remaining branches, MG-642 real run under the cap, one gate, record, regenerate reconciliation/evidence index/owner review, update handoff statuses) in `.autonomy/evidence/MG-643/README.md`

## Dependencies

- T001, T002 first; US2 (T003-T004) before US1's green run (T006); US3 (T007-T008) independent of US1/US2; Polish last.
- Parallel: T007 can be written alongside T003 (different files).

## Implementation strategy

MVP: US2 + US1 (checked handoff). Then US3 (reconciliation summary). Each task is committed in a scoped commit.

## Phase 7: Convergence

- [X] T012 Assert in tests/scripts/test_final_reconcile_round5.py that a Round 5 owner-check R13 (MG-642 missing) fails the Round 5 result but leaves the Round 4 result unaffected, covering the narrowed R13 attribution in scripts/final_reconcile.py per plan: Design 1 (unrequested)

## Phase 8: Convergence

- [X] T013 Bring docs/lab/engineering/rounds/round5/handoff.md and .autonomy/evidence/MG-643/README.md current for the frozen Round 5 scope (31 of 32 pass, owner holds, record-time commands) and prove with a scratch ledger copy that scripts/final_reconcile.py reports complete and scripts/round5_handoff_check.py stays OK once MG-643 is pass per plan: Design 4 (partial)
- [X] T014 Merge main, build Release and run the full Release ctest; save the log under .autonomy/evidence/MG-643/ per plan: Design 4 (partial)
