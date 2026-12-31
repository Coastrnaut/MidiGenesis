# Converge: MG-1336 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome then: **gaps** (2; money/privacy refusals only in a `full` test, medium).

**Since then (2026-12-31):** both gaps are closed. `evidence.spend_reconcile_cli` lost its label `full` and runs in the gate (gate 37, run
20261231T091106Z, no. 5095). The text below says so.

Entry point: `mg_evidence spend-reconcile`: tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:77
`spendReconcileCommand()` -> tools/evidence/spend_reconcile.cpp:622 (R); journal reader `journalRequestDetails()` (core,
src/ai/budget_journal.cpp, write- and lock-free).
Tests in the gate (Passed): backlog.cap_0050.ac01_cache_batch_billing_vs_tariff, .ac02_reconcile_billed_booked_held,
.ac03_unanswered_apart_replay_neutral, .ac04_per_lane_sets_subtotals (evidence;tier_gate), all through
mg_evidence_spend_reconcile_test (tests/evidence/spend_reconcile/test_spend_reconcile.cpp, U), which runs the real command
in process (`runCli`, U:373-390) against a hand-written answer key (U:399-402).
Also in the gate now: evidence.spend_reconcile_cli (tests/evidence/spend_reconcile/cli.cmake, C).

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001, FR-002, FR-003 | R:622 | cap_0050.ac01 (tariff, cache, batch) | none |
| FR-004, FR-005, FR-017 | R states and policy booking | cap_0050.ac01/ac02 | none |
| FR-006, FR-009 | R | cap_0050.ac03 (absent-as-zero caught, replay neutral, U:496-531) | none |
| FR-007 | R provider difference | cap_0050.ac02 (U:482-491) | none |
| FR-008 | R set compare | cap_0050.ac04 (U:547-552) | none |
| FR-010 | canonical report | cap_0050.ac03 (byte-identical reruns, U:496) | none |
| FR-011 | exits 0/5 | ac01-ac04; exit 7 and usage only in C:82-95 | none |
| FR-012 | input hashes, tariff date, policy hash | read in R; process-level check only in C | none |
| FR-013 | report holds ids, lanes, amounts, codes only | C:56: no input path in the report | none |
| FR-016 | refuse a policy whose hash differs (exit 7, no report) | C:82; U sees policy *mismatch findings* (U:469), not the refusal | none |
| FR-014 | old journals read unchanged | ac02/ac03 planted journals | none |
| FR-015 | read only; never reserves or sends | by construction | none |
| SC-001..SC-004 | | ac01-ac04 (Passed) | none |

On 2026-12-24 all 28 task boxes were unticked although the code was on main; tasks.md holds today's state. Money: refusing an unregistered
accounting policy and sealed paths before any file is opened is proven only by the CLI test, which now runs in the gate.
