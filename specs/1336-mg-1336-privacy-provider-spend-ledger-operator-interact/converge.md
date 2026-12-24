# Converge: MG-1336 (feat/group-8-evidence-tools)

Result on 24 December 2026: converged. No task was appended to tasks.md. These tasks are still open, and none of them is a
code gap:
- T001 and T027: RESUME.md
- T024: the honesty run. The run reports defects only for programs not built in the slot.
- T025: regenerating the interface index. It is a generated list; the lead renews it for `mg.spend_tariff/1`.

The spend-reconcile code path is: tools/evidence/main.cpp:21 `main` -> tools/evidence/cli.cpp:116 `runCli` ->
tools/evidence/commands.cpp:21 `builtinCommands` -> tools/evidence/spend_reconcile.cpp:620 `spendReconcileCommand` ->
`reconcileSpend` (:242).

That code also uses three core pieces:
- src/ai/budget_journal.cpp `replayText` (the split)
- include/midigenesis/ai/spend_tariff.h
- `uncachedEquivalentMicros`

Tests (all with LABELS evidence):
- `backlog.cap_0050.ac01_cache_batch_billing_vs_tariff`
- `backlog.cap_0050.ac02_reconcile_billed_booked_held`
- `backlog.cap_0050.ac03_unanswered_apart_replay_neutral`
- `backlog.cap_0050.ac04_per_lane_sets_subtotals`
- `evidence.spend_reconcile_cli` (cmake -P cli.cmake, real binary)
- `core.budget_journal_faults`, unchanged, for the split

Abbreviations in the table:
- R = tools/evidence/spend_reconcile.cpp
- P = tests/evidence/spend_reconcile/test_spend_reconcile.cpp
- L = cli.cmake

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | R:620 command, offline and read-only | L | none |
| FR-002 | R:300-314 billed with per-class ceil (spend_tariff) | P ac01; plant ac01 red 1 of 5 | none |
| FR-003 | R:300, R:383 uncached-equivalent | P ac01 | none |
| FR-004 | R:314 policy booking | P ac01 | none |
| FR-005, FR-017 | state mapping in `reconcileSpend` | P ac02; plant ac02 red 4 of 5 | none |
| FR-006 | absent billed amount is JSON null (R:458 `opt`) | P ac03; plant ac03 red 3 of 5 | none |
| FR-007 | per-lane totals and signed difference | P ac02, ac04 | none |
| FR-008 | R:405-416 set comparison | P ac04; plant ac04 red 4 of 5 | none |
| FR-009 | R:356 replay_dispatched; replays add nothing | P ac03 | none |
| FR-010 | canonical report | P ac03 (byte-identical) | none |
| FR-011 | exit table 0/5/7/2/3 | L | none |
| FR-012 | input SHA-256 values, tariff date, R:522 policy hash | P, L | none |
| FR-013 | ids, lanes, counts, amounts, codes only | P | none |
| FR-014 | journal format unchanged; `replay()` keeps its results | core.budget_journal_faults | none |
| FR-015 | no reserve, send or switch | L (stand-in-free, offline) | none |
| FR-016 | R:550-571 policy SHA-256 check; R:559 forbidden_path | L | none |
| SC-001..004 | as above | cap_0050 4/4, spend_reconcile_cli and budget_journal_faults Passed (testA2) | none |

End-to-end check (brief rule 3b): L runs the real binary on the fixtures. A rerun and a replayed manifest give identical
totals (P ac03), so nothing is counted twice. Nothing is sent or paid.

Constitution:
- The core change (the budget_journal split, spend_tariff) is Qt-free. The configure-time guard passed in the slot build.
- No network, key or spend.
