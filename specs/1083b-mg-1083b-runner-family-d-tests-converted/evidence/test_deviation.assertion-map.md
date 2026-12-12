# Assertion map: tests/r6/runner/test_deviation.py -> r6_runner_harness deviation_planted / deviation_report (MG-1083b)

Old file at f905f94db. New: tests/r6/runner/runner_harness.cpp (caseDeviationPlanted, caseDeviationReport).
Expected values: fixture `expect` (planted) or hand-written literals (report); never computed by the code under test.
Mutation ids: evidence/mutation-log.txt (old and new run on the same planted copy; 18 of 18 cases agree).

## planted (governance.r6_deviation_planted)

| Old line | Old assertion | New id | Subject old -> new | Expected source | Caught by |
|---|---|---|---|---|---|
| 33-38 | findings [[class, severity]] == fixture expect, per fixture | DP-001 | pre-MG-963 Python deviation_report (oracle export) -> `mg_evidence deviations <run> --root <planted git root>` (the native report run_experiment.py forwards to) | fixture `expect` | m_dp_expect, m_dp_commit |
| 39-40 | counts == {major, minor} tallied from expect | DP-002 | same | fixture `expect` | m_dp_commit |
| 41-42 | registry statement contains "no third-party registry" | DP-003 | same | hand literal | tool constant (see note) |
| 43-46 | union of expected classes == D1..D10 + X1..X6 | DP-004 | fixture set (unchanged) | hand set | m_dp_expect, m_dp_missing |
| 30 (loop) | every fixture runs (pass detail "12 planted runs") | DP-005 | fixture set | hand count 12 (stricter than the old detail text) | m_dp_missing |
| 47-51 | `--evidence FILE` writes a selftest JSON | - | option not passed by any registration; dropped (no assertion) | - | - |

## report (governance.r6_deviation_report)

| Old line | Old assertion | New id | Subject old -> new | Expected source | Caught by |
|---|---|---|---|---|---|
| 63-69 | stats.CALLS == [spearman, percentile_bootstrap_ci] and rho == 0.8 (in-process import of stats.py) | DR-001 | stats.py in process -> the same stats.py through the runner's analysis host (attempt `stats` lines of a planted analysis, then the contrast's two calls; rho in `secondaries`) | hand list, 0.8 (1e-12) | m_dr_depth, m_dr_stats |
| 75-76 | clean E94 dry run exit 0, outcome support | DR-002 | runner (unchanged) | hand | m_outcome |
| 77-79 | section markers, "none", "Registry: internal. Entry E94", "no third-party registry" | DR-003 | markers from the oracle export -> hand-written marker literals (same text) | hand | tool constant (see note) |
| 80-82 | stats lines == [wilcoxon_signed_rank_exact, percentile_bootstrap_ci] | DR-004 | runner | hand | m_dr_stats |
| 83-84 | attempt seq contiguous 1..n | DR-005 | runner | hand rule | tool behaviour (see note) |
| 85-88 | E90 dry run exit 0 | DR-006 | runner | hand | m_dr_e90 |
| 94-95 | D1 run exit 0, outcome support | DR-007 | runner | hand | m_outcome |
| 96-97 | "- D1 (major) comparison_not_run: arm B declared n 12, achieved 0" | DR-008 | runner -> mg_evidence | hand | m_dr_achieved |
| 98-107 | `deviations --write`: head and tail kept, deleted finding restored | DR-009 | runner -> mg_evidence | the file's own head/tail/section | m_dr_forward |
| 108-110 | report JSON schema and counts {1, 0} | DR-010 | same | hand | m_dr_forward, m_dr_achieved |
| 111-117 | section appended to a file without markers | DR-011 | same | hand literal | m_dr_forward |
| 118-126 | not_checked[:2] names result.json and attempts.jsonl | DR-012 | same | hand literals | m_dr_forward |
| 127-133 | summary rows E90 (regex) and E94, registry statement | DR-013 | same | hand regex/literal | m_dr_forward, m_outcome, m_dr_achieved |
| 134-139 | exit codes deviations 2, deviation-summary 2, missing folder 3 | DR-014 | same | hand | m_dr_forward |
| 140-145 | runner source imports no network client, opens no connection | DR-015 | run_experiment.py text (unchanged rule, line by line) | hand regex | m_dr_network |

Note (tool constants): DP-003, DR-003 and DR-005 guard fixed output of the native tool (the registry sentence, the
section markers and the attempt numbering); no planted input changes them, so no input mutation can trip them. The old
side asserted the same literals; a change of that output fails both sides alike.
