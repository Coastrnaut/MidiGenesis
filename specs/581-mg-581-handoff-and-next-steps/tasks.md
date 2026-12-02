# Tasks: MG-581 Handoff and next steps

**Input**: Design documents from `specs/581-mg-581-handoff-and-next-steps/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

Tests requested (constitution V): the checker and its self-test are written and run red before the handoff exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-581/` with `source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write `scripts/handoff_check.py` rules H1..H9 and `--self-test` (planted defects on temp copies)
- [X] T003 Run it before `docs/round3/handoff.md` exists; save `.autonomy/evidence/MG-581/red-phase.log`

## Phase 3: User Story 1 - resume without losing work (P1)

- [X] T004 [US1] Write `docs/round3/handoff.md` sections Status (research preview, HOLD, revision), Resume (fenced commands), One-shot prompt, Open work (every not-pass ledger ID; holds marked), Owner actions (every pending/blocked sub-gate)
- [X] T005 [US1] Write `.autonomy/checkpoints/2026-12-01-01.md` (state, handoff link, resume command, `Next action`)

## Phase 4: User Story 2 - limitations with evidence (P1)

- [X] T006 [US2] Known limitations table in `docs/round3/handoff.md` (CI Qt 6.8.3 vs 6.11.1 and refused verdict, MG-551 misses, MG-568/MG-541 open findings, undocked panels, package contents, owner-only validation, real-provider runs in progress), each with an existing evidence path

## Phase 5: User Story 3 - backlog (P2)

- [X] T007 [US3] Future backlog (numbered, prioritised, traceable) in `docs/round3/handoff.md`

## Phase 6: Polish

- [X] T008 Link the handoff from `README.md` (status table) and `docs/release/packaging.md` (known gaps)
- [X] T009 Register `governance.handoff` and `governance.handoff_negative` in `tests/CMakeLists.txt`
- [X] T010 [P] Research note `docs/round3/research/mg-581-handoff-and-next-steps.md`, feature-map rationale; `python -I scripts/research_check.py`
- [X] T011 Run the checker, self-test, release docs check, final reconciliation verify and governance/docs CTests; save logs and README in `.autonomy/evidence/MG-581/`

## Dependencies

T001 -> T002 -> T003 -> US1 -> US2 -> US3 -> polish.

## Phase 7: Convergence

- [X] T012 Align plan.md Design H8 with the implemented checkpoint rule (newest checkpoint needs a "Next action" line; a checkpoint links the handoff with the resume command, so later lead checkpoints stay valid) and record the reason in research.md per FR-006 (contradicts)
