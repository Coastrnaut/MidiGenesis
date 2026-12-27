# MG-1337 converge (part 1)

Date: 2026-12-25. Code commit: f935081637 (branch feat/group-22-ai-routes, merged with integ/rolling 635d5b5629).
Outcome: PART. Part 1 (the records) is built and green; part 2 (T020-T025: reconcileKeyRecords, one shared charge rule in
both decorators, ac02, ac05; FR-007, FR-009, FR-015 "truncated = charged", FR-017) is split off by the lead and not
built: no booking, reservation or charge rule changed.

| Id | Entry point | Registered test |
|----|-------------|-----------------|
| FR-001, FR-008 | src/ai/keys/spend_record.cpp spendByTask; budget.cpp recordResult calls the recorder (observes only) | backlog.cap_0051.ac01_usage_per_attempted_task, backlog.cap_0051.ac07_per_task_denominator |
| FR-002, FR-003 | spend_record.cpp makeSpendRecord (counts per class with origin; only usage-report values carry `reported`) | backlog.cap_0051.ac04_cache_write_read_separate, backlog.cap_0051.ac08_reported_label_only_endpoint |
| FR-004, FR-005, FR-016 | spend_record.cpp spendTariffFromPrices, spendCharge (whole micro-USD, fixed point) | backlog.cap_0051.ac03_integer_micro_usd_round_trip |
| FR-006 | spend_record.cpp uncached-equivalent | backlog.cap_0051.ac06_uncached_reference_invariant |
| FR-010, FR-013, FR-014 | tests/tools/real_validation.cpp --spend-records FILE (one line per request, flushed before the next send; a write failure refuses later sends) | test_real_validation_spend_records |
| FR-011, FR-012 | labels, counts, codes and amounts only | backlog.cap_0051.ac08_reported_label_only_endpoint |
| FR-007, FR-009, FR-015 (truncated), FR-017 | part 2, not built | none |
| SC-001..SC-004 | part 1 sub-cases; plants below | the six backlog.cap_0051 tests |

Plants (C:/GIT/MidiGenesis-tmp/spec-handover/, against src/ai/keys/spend_record.cpp): planted-1337-ac01-drop-failed-tasks,
-ac03-double-rounding, -ac03-absent-as-zero, -ac04-read-for-write, -ac06-discounted-reference, -ac07-fixed-denominator,
-ac08-estimate-reported. Run: ac03-double-rounding turned ac03 red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants1-red.log); ac07-fixed-denominator turned ac07 and ac01 red (C:/GIT/MidiGenesis-tmp/spec-handover/group22-plants2-red.log); the other five not run

Acceptance (seven fields):
```
PATH   command: mg_real_run <command> --spend-records FILE (the paid-run driver), mock adapter only
INPUT  a mock aisong run with --spend-records inside its --out folder
SEES   exit 0; a refusal spend_records.path_outside_run or spend_records.exists (exit 2) for a bad path
STORED FILE: one mg.spend_record/1 line per request reaching the budget's checks, then the mg.spend_summary/1 line
KILL   not run in this part: the file is flushed before each next send (FR-010); a kill test belongs with part 2
NOT    no --spend-records: no file and the run as before
TEST   test_real_validation_spend_records (gate tier), runs the driver's command function offscreen
```
Waits for owner (new visible text, kept as built): spend_records.path_outside_run, spend_records.exists,
spend_records.write_failed, spend_records.summary_failed, real.record_write. Deviations: spendTariffFromPrices takes
(prices, model); the 1-hour cache-write class has no price in a PriceTable, so it gives outcome `unpriced`. Checklist
boxes are left to the outside reader.
