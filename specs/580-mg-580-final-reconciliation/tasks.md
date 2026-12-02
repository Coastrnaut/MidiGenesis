# Tasks: MG-580 Final reconciliation

**Input**: Design documents from `specs/580-mg-580-final-reconciliation/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md, quickstart.md

Tests requested (constitution V): the extended-scope suite is written and run red against the MG-301 tool first.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-580/` with `source-revision.txt`

## Phase 2: Foundational (tests first)

- [X] T002 Write `tests/scripts/test_final_reconcile_round3.py`: fixture builder (three plans: archive 1..136, archive 137..301, `autocreator.md` 302..581; ledger 581 records with a `round3` block; spec directories 137..581; evidence index listing all IDs; passes with logs)
- [X] T003 Run it against the unchanged tool; save `.autonomy/evidence/MG-580/red-phase.log`

## Phase 3: User Story 1 - 581-ID reconciliation (P1)

- [X] T004 [US1] Tests: scope 581 and incomplete with pending Round 3 IDs as next actions; all passed -> complete; missing/duplicate/out-of-order/renamed Round 3 ledger ID (R2); Round 3 heading duplicated or in an archive (R1); Round 3 pass without checks, stale revision, changed log (R4); spec directory missing for a passed Round 3 feature (R3); mock real-validation evidence on a Round 3 gate (R7); inconsistent `round3` count (R2 unexpected)
- [X] T005 [US1] Implement ledger-declared scope (`self.last`, `self.expected`, `self.extended`) and the Round 3 plan in `scripts/final_reconcile.py`

## Phase 4: User Story 2 - MG-301 contract (P1)

- [X] T006 [US2] Keep rendering and messages identical without the `round3` block; run `tests/scripts/test_final_reconcile.py` unchanged (53 cases)

## Phase 5: User Story 3 - report additions (P1)

- [X] T007 [US3] Tests: per-round summaries and source revision counts in JSON; evidence index missing an ID (R11) and missing file (R11); stale index/owner review as next actions when the generators exist; readiness unavailable reported; readiness integrity errors (R12); write/check round trip; Markdown title names MG-580 and the scope
- [X] T008 [US3] Implement rounds, evidence index (R11), owner review freshness, readiness (R12), next actions and Markdown/printout sections in `scripts/final_reconcile.py`

## Phase 6: Polish

- [X] T009 Register `governance.final_reconcile_round3_negative` in `tests/CMakeLists.txt`
- [X] T010 [P] Write `docs/release/final-reconciliation-scope.md` (scope rule, rules R1..R12, lead procedure, expected "incomplete" until the last gate)
- [X] T011 [P] Research note `docs/round3/research/mg-580-final-reconciliation.md` and feature-map rationale; `python -I scripts/research_check.py`
- [X] T012 Run both suites, the live verify and the governance/docs CTests; save logs and README under `.autonomy/evidence/MG-580/`; do NOT run `write` (lead)

## Dependencies

T001 -> T002 -> T003 -> US1 -> US2 -> US3 -> polish.
