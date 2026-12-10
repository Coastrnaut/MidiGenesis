# Assertion map: tests/r6/r7/test_runner_context.py -> mg_core_tests r7_run_harness --case runner_context

Old file at aafa20fd4 (109 lines, 16 checks per run; it reused run_entry_check.Case, so every pair also counts
RE-001..005). New: tests/r6/r7/run_harness.cpp. Reach as in run_entry_check.assertion-map.md.

| Old line | Old check | New id | Reach |
|----------|-----------|--------|-------|
| (Case.pair) | per pair RE-001..RE-005 | RE-001..005 | mutant |
| 84 | attribute note present with root, entry, out_dir, songs_dir, bin_dirs, seq, notes | RC-001 | mutant |
| 86 | attribute names equal | RC-002 | mutant |
| 87 | attribute values equal | RC-003 | mutant |
| 90 | ValueError and RuntimeError routes kept (new deviations.md) | RC-004 | new side |
| 93 | a planted extra attribute name is reported | RC-005 | self-check (fixed planted input) |
| 98 | crash: not_run `analysis_error: RuntimeError` | RC-006 | new side |

The DECLARED_EXTRA set of the planted analysis text is written as `{'state_file', 'tool'}` (the old %r of a set, whose
order varied with the string hash seed; the analysis only tests membership).
