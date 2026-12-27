# Converge: MG-3154 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (3; lost-work promise, medium).

The feature adds tests only (FR-005: the writers do not change), so the "caller" is the test that drives each writer:
- real-model tool: tests/qt/test_real_validation_connect.cpp:362 (index columns by name), :379 (first run's files unchanged)
  -> registered `test_real_validation_connect` (tier_gate;windows_only, **Passed**).
- experiment runner, both versions (routes analysis): tests/r6/r7/run_harness.cpp:452 `checkKeptSongs`, called at :538-539 from
  `caseRunEntry` (:492, case `run_entry`, :1101) -> registered only as `evidence.r7_run_entry` (evidence;**full**;tier_gate):
  not in the gate, absent from join-r1-product.log.
- runner harness: tests/r6/runner/runner_harness.cpp:312 inside `caseRunner` (:237, case `runner`, table :1234). **No
  registered test runs the `runner` case** (ctest-8d6b.json: r6_runner_harness is registered only with raw_p_only,
  null_report, failure_standins, deviation_planted, deviation_report).

| Item | Test code | Registered gate test | Gap |
|------|-----------|----------------------|-----|
| FR-001 | test_real_validation_connect.cpp:379 | test_real_validation_connect (Passed) | none |
| FR-002 | run_harness.cpp:452-539; runner_harness.cpp:312 | evidence.r7_run_entry is `full`; runner case not registered | **gap: not in the gate / not reached** |
| FR-003 | run_harness.cpp:452 (u1_s7.mid and u1_s7_2.mid), run_routes_analysis.py:50 | evidence.r7_run_entry (`full`) | **gap: not in the gate** |
| FR-004 | test_real_validation_connect.cpp:362 (with model); run_harness.cpp (with and without model) | real-model half Passed; runner half only in r7_run_entry (`full`) | (part of the FR-003 gap) |
| FR-005 | no writer changed | n/a | none |
| SC-001 | three writers | 1 of 3 writers in the gate | (FR-002 gap) |
| SC-002 | run_harness.cpp:452 | `full` only | (FR-003 gap) |
| SC-003 | as FR-004 | partial | (FR-003 gap) |

T009 ("run the three tests") is open. Lost work: the never-overwrite/never-delete promise for experiment-runner songs has
no test in the gate (medium); for the real-model tool it is in the gate.
