# Tasks: Round 4 integration and reconciliation (MG-610)

**Input**: Design documents from `specs/610-mg-610-round-4-integration-and-reconciliation/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/round4-summary.md, quickstart.md

**Tests**: test-first (constitution V): each story's tests are written and recorded failing before the implementation.

## Phase 1: Setup

- [ ] T001 Create the evidence folder `.autonomy/evidence/MG-610/` for red/green logs

## Phase 2: Foundational

- [ ] T002 Define the Round 4 owner-check table (key, title, mapped IDs, source; data-model.md OwnerCheck) as a module constant `ROUND4_OWNER_CHECKS` in scripts/final_reconcile.py (shared by the handoff checker)

## Phase 3: User Story 1 - Owner reads where Round 4 stands (P1)

**Goal**: `round4` summary in the reconciliation. **Independent test**: tests/scripts/test_final_reconcile_round4.py.

- [ ] T003 [US1] Write tests/scripts/test_final_reconcile_round4.py on synthetic 611-ID repositories: incomplete while MG-607/609/610 pending (exit 0, not fail); complete when they pass; MG-611 absent -> span MG-582..MG-610; owner-pending sub-gates listed and never counted as passed; owner checks "owner-pending" while a mapped sub-gate is pending and "pass" when all mapped pass; Ableton check always owner-pending; R13 on a mapped ID missing from the ledger; blocked Round 4 feature listed with result incomplete; no round4 section without the Round 4 declaration; markdown section and release hold present
- [ ] T004 [US1] Run T003 and save the failing log to .autonomy/evidence/MG-610/red-final-reconcile-round4.log
- [ ] T005 [US1] Implement `round4_summary()` (fields per data-model.md Round4Summary: "pass only when ids is non-empty and every mapped sub-gate is pass or not_applicable with a note"), R13, and the report/print/markdown sections in scripts/final_reconcile.py; next actions include the Round 4 owner checks
- [ ] T006 [US1] Register `governance.final_reconcile_round4_negative` in tests/CMakeLists.txt (TIMEOUT 900)

## Phase 4: User Story 2 - Readiness gate covers Round 4 (P2)

- [ ] T007 [US2] Add round4-area tests to tests/scripts/test_release_readiness.py (area present with Round 4 declaration, status pending while a member is pending, absent without the declaration, MG-611 included when recorded)
- [ ] T008 [US2] Record the failing run in .autonomy/evidence/MG-610/red-release-readiness.log
- [ ] T009 [US2] Implement the conditional `round4` area in scripts/release_readiness.py

## Phase 5: User Story 3 - Checked Round 4 handoff (P2)

- [ ] T010 [US3] Add self-test cases to scripts/handoff_check.py: Round 4 open item dropped (H10), Round 4 owner sub-gate dropped (H11), owner-check key dropped (H11), Round 3 handoff link removed (H12), checkpoint link to the Round 4 handoff removed (H12)
- [ ] T011 [US3] Implement H10..H12 in scripts/handoff_check.py (fixture copies docs/round4/handoff.md)
- [ ] T012 [US3] Write docs/round4/handoff.md (status, resume, one-shot prompt, what changed, open work, owner actions, real-run results with the dated spend snapshot from .autonomy/evidence/real-runs-20261201/spend.md, known limitations citing evidence paths, future backlog)
- [ ] T013 [US3] Link docs/round4/handoff.md from docs/round3/handoff.md
- [ ] T014 [US3] Write .autonomy/checkpoints/2026-12-02-02.md linking docs/round4/handoff.md with the resume block and a Next action line

## Phase 6: Polish

- [ ] T015 Regenerate docs/release/release-readiness.{json,md} and docs/release/final-reconciliation.{json,md} with their `write` commands (after merging latest main)
- [ ] T016 Run quickstart.md commands and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save green logs under .autonomy/evidence/MG-610/
- [ ] T017 Scoped commit (no attribution text), report the lead's finishing steps

## Dependencies

T002 -> T003..T005; US1 before US3 (handoff checker imports `ROUND4_OWNER_CHECKS`); US2 independent of US1; T015 after all.
Parallel: T007 alongside T003; T012 alongside T005.

## Implementation strategy

MVP is US1 (honest Round 4 reconciliation). US2 and US3 follow; reports are regenerated last.
