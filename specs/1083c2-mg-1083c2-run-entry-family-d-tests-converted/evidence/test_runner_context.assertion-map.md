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

Mutation proof (evidence/mutation-log.txt, mutation-log-2.txt; 15 oracle copies x 3 cases = 45 cases): old and new
agree on every case, with equal failed-check counts on both sides. Caught ids: RE-001 (m_exit_refused, m_cluster_gate),
RE-003 (most mutants), RE-004 (m_outcome_line, m_analysis_error, m_analysis_reason), RE-005 (m_exit_refused,
m_analysis_error), RE-010 (m_hash_mismatch, m_indent, m_note), RE-012 (m_cluster_gate), RE-013 (m_analysis_reason),
RE-016 (m_traceback), RR-010 (m_home), RC-001 (m_note), RC-002/RC-003 (m_context_attr, m_note), RC-005 (m_context_attr,
m_note: the extra name on the old side changes the planted difference). m_cluster and m_analysis_error left RE-012 and
RE-013 passing (the oracle still refused; "analysis_errorX" holds "analysis_error"), hence the second run.
