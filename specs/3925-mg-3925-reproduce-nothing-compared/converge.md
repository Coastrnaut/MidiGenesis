# Outside converge: MG-3925 (a reproduction that compared nothing is never "reproduced")
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (9)
The code is there: `mg_evidence reproduce` reports `nothing_compared` with a reason and a non-zero exit (also with `--track`), and `release check` reports it as a defect. But its tests (evidence.run_all_reproduce_nothing_compared, evidence.run_all_skipped_counts_reported) carry the label `full` and did not run in gate 2, so no FR or SC has a passed gate test.

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | CLI `mg_evidence reproduce`: registered tools/evidence/commands.cpp:34 -> reproduceCommand tools/evidence/reproduce.cpp:441 -> reproduceRun :282 -> outcome :395 | evidence.run_all_reproduce_nothing_compared (evidence, full, tier_gate): not in the gate results. Body: RSK-060/063 tests/evidence/run_all_skips/run_all_skips.cpp:319, :325 | outcome `nothing_compared`, checked by the same test (not in gate) | Not in the gate |
| FR-002 | reproduce.cpp:396-398 (outcome_reason) | same test, RSK-062 run_all_skips.cpp:322 (not in gate) | "0 entries were compared (N skipped); nothing was reproduced" (reproduce.cpp:397), checked :322 (not in gate) | Not in the gate |
| FR-003 | reproduceRun :282 writes compared.entries (unchanged) | same test, RSK-061 :321 (not in gate) | n/a | Not in the gate |
| FR-004 | exit: reproduce.cpp:495 (non-zero unless reproduced), :503 (with --track); release: `mg_evidence release` release.cpp:990 -> releaseAssemble :519 keeps reason :638-639 -> releaseCheck :865 defect :972-974 | RSK-064/065 run_all_skips.cpp:337 (track); RSK-053..056 :212-225 in evidence.run_all_skipped_counts_reported (evidence, full, tier_gate): neither in the gate | defect "reproduce_differs ... nothing_compared: 0 entries were compared (4 skipped)", checked :225 (not in gate) | Not in the gate |
| FR-005 | reproduce.cpp:395 (differs first, then reproduced) | RSK-046/047 run_all_skips.cpp:270-272 in evidence.run_all_skipped_counts_reported; differs in evidence.r7_reproduce (tests/r6/pipeline/reproduce/reproduce.cpp); neither in the gate | n/a | Not in the gate |
| FR-006 | n/a (no file change) | no gate test; reproduction tests' guards not run in gate | n/a | Not in the gate |
| SC-001 | as FR-001/FR-004 | RSK-060 :319 (not in gate) | n/a | Not in the gate |
| SC-002 | as FR-005 | RSK-046/047 :270-272 (not in gate) | n/a | Not in the gate |
| SC-003 | n/a | evidence.r7_reproduce, evidence.run_all_* (full): none in the gate results | n/a | Not in the gate |

## Gaps
- FR-001: test exists but labelled full, not run in gate 2.
- FR-002: same; the reason text is checked only outside the gate.
- FR-003: same.
- FR-004: track exit and release check defect tested only outside the gate.
- FR-005: one-entry and differs cases tested only outside the gate.
- FR-006: no gate test shows no committed file changed.
- SC-001: not in the gate.
- SC-002: not in the gate.
- SC-003: the existing reproduction tests did not run in the gate.
