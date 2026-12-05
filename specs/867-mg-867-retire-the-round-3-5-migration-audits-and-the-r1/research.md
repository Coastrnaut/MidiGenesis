# Research: MG-867 (R6-291)

## R1 Which CTest names are retired

- Decision: the 17 registrations whose command runs one of the seven scripts or a harness that tests only them
  (spec FR-001).
- Rationale: matches the owner decision and the scripts inventory (docs/lab/process/cleanup-2026-12/scripts-inventory.md
  rows benchmark_audit, evidence_map, final_reconcile, research_backlog, round3/4/5_migration_check).
- Alternatives: also retiring governance.ledger_extend_* and governance.reconcile_no_side_effects (rejected: they guard
  live tools; only their retired parts go).

## R2 How the Round 6 audit gets git data without starting a process

- Decision: reuse the R6-277 job protocol and driver (r6_277_jobs.h, tests/repo_check/drivers/r6-277-jobs.cmake).
- Rationale: mg_repo_check starts no process (MG-836); the driver runs `git show` and `git merge-base` through
  execute_process; portable.
- Alternatives: link mg_ledger's popen runner (rejected: breaks the MG-836 rule); a dedicated driver that extracts blobs
  (rejected: cannot know which re-gated pairs need an ancestry answer).

## R3 How to reuse the plan render and amendment logic

- Decision: expose a three-function facade from mg_ledger_lib (round.h) and link it into mg_repo_check.
- Rationale: one C++ port of round6_bootstrap already proven byte-identical (governance.round6_bootstrap).
- Alternatives: port again inside repo_check (rejected: duplication and drift).

## R4 Self-test fixture

- Decision: derive pre/extended/amended ledgers from the repository ledger (plan D2).
- Rationale: independent of the ledger writer; the audit's progress rule accepts the repository's progressed records.
- Alternatives: call mg_ledger extendPlan/planAmend6 in process (rejected: more coupling, same coverage).

## R5 Callers of final_reconcile and baseline helpers

- Found: release_readiness.py (constants and mock_marker), test_ledger_extend{,_round5,_round6}.py (reconciliation cases),
  test_reconcile_no_side_effects.py, handoff.cpp / round5_handoff.cpp (resume text), the lead's ledger helper
  (`final_reconcile.py write`, outside the tree). baseline_check.py stays (ledger.py imports it).
- Decision: plan D5.
