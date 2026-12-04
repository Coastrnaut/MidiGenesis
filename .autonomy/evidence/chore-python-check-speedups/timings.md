# chore/python-check-speedups (RP-172 B, D, F, G; E superseded by main) - timings

Host: shared dev PC under heavy concurrent load (gate + agent builds, CPU ~93%), all runs at BelowNormal priority.
Absolute numbers are noisy; the interleaved A/B column is the fairest comparison.

| test | before: ctest -j1 (fc36fd36) | after: ctest -j1 (post-merge 69c632e9) | A/B old main 529200f6 | A/B new 7e335a37 | RP-172 ceiling |
|---|---|---|---|---|---|
| governance.ledger_validator | 60.2 | 10.0 | 3.0 | 3.2 | - |
| governance.baseline_negative (E, main's version) | 482.3 | 31.6 | 6.4 | 6.2 | 40 |
| governance.round2_audit (B) | 168.1 | 250.0 (load spike; standalone 6.0) | 40.9 | 4.4 | 25 |
| governance.round4_migration_negative (B) | 139.4 | 178.0 (load spike; earlier after-run 26.3) | 30.7 | 4.2 | 30 |
| governance.ledger_extend_negative (B) | 525.8 | 105.4 (earlier after-run 55.4) | 39.8* | 7.3 | 45 |
| governance.round5_migration_negative (B) | 190.8 | 12.0 | 16.7 | 4.0 | 25 |
| governance.ledger_extend_round5_negative (B) | 600.9 TIMEOUT | 132.7 (in-process serial run 30 s with profiler) | 44.3* | 8.0* | 45 |
| governance.final_reconcile_negative (F) | 323.7 | 21.0 | 18.0 | 6.4 | 40 |
| governance.final_reconcile_round3_negative (F) | 285.7 | 31.3 | 48.8 | 48.2 (old already had F via merge) | 70 |
| governance.final_reconcile_round4_negative (F) | 125.6 | 14.8 | 46.1 | 14.5 | 45 |
| governance.final_reconcile_round5_negative (F) | 124.8 | 27.4 | 40.9 | 14.0 | 55 |
| ux.capability_map_negative (G) | 79.0 | 10.0 | 27.3 | 5.9 | 15 |
| governance.quality_gate (D) | 203.4 | 115.1 before D (ctest after D: 8.4) | - | - | 25 |
| governance.quality_gate_negative (D) | 148.0 | 67.8 before D (ctest after D: 10.6, 13/13 cases) | 132.0 (12 cases) | 10.6 (12 cases) | 25 |

\* failing case test_handoff_* : checkpoint 2026-12-04-01.md lacked a "Next action" line (main state, fixed by the lead in a3cd53ee), not a timing problem.
Equivalence: ledger validate output identical old vs new on the real ledger and with 70 seeded revision/spec_path defects (125 identical errors); quality_gate scans identical on the repo and on a seeded tree; every negative suite still passes all its cases.
