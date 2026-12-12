# Assertion map: tests/r6/r7/run_entry_check.py -> mg_core_tests r7_run_harness --case run_entry

Old file at aafa20fd4 (368 lines, 137 checks per run). New: tests/r6/r7/run_harness.cpp. Subjects unchanged: old side
the export's run_experiment.py (MG_R7_ORACLE_RUNNER), new side `mg_evidence run` (with the repository's runner as the
analysis-step host), `mg_evidence equiv compare`. Expected values: hand-written (exit codes, outcome words, reasons, route
kinds, file names) or the oracle's outputs. Reach: `mutant` = an oracle-export mutant can make the check fail (caught by
the mutants named in evidence/mutation-log.txt); `new side` = the check reads only the evidence tool's output or a fixed
input, so no export mutant reaches it (guarded by the side-by-side run of the real tree).

| Old line | Old check | New id | Reach |
|----------|-----------|--------|-------|
| 156 | pair: exit codes equal | RE-001 | mutant |
| 159 | pair: new exit == expected exit | RE-002 | new side |
| 160 | pair: no tree difference under out/ | RE-003 | mutant |
| 167 | pair: outcome line equal | RE-004 | mutant |
| 171 | pair: `equiv compare` identical per run folder | RE-005 | mutant |
| 202 | routes: attempts.jsonl names each of 11 route kinds and refusals | RE-006 | new side |
| 204 | routes: songs index lists u1_s7_2.mid with CRLF | RE-007 | new side |
| 207 | call-log step equals call_log_difference on every case | RE-008 | new side (repository runner) |
| 209 | call-log: at least 2 planted differences seen | RE-009 | new side (repository runner) |
| 214 | planted byte difference reported by the tree comparison | RE-010 | mutant (old tree changes the diff) |
| 219 | planted byte difference reported by equiv compare | RE-011 | self-check (fixed planted input) |
| 232 | oracle refuses the cluster fault (not_run) | RE-012 | mutant |
| 243 | oracle reason names analysis_error | RE-013 | mutant |
| 249 | new only: analysis step death -> exit 7 analysis_step_failed | RE-014 | new side |
| 260 | planted root has frozen.json | RE-015 | fixed input (plant port) |
| 265 | broken frozen.json: oracle exit 1 with Traceback | RE-016 | mutant |
| 266 | broken frozen.json: new exit 5 naming the file | RE-017 | new side |
| 294 | new only: studio answer without ok -> exit 5 technical_failure | RE-018 | new side |
| 297 | new only: studio_key technical_failure line | RE-019 | new side |
| 327 | inputs-read: manifest inputs_read equals the planted list | RE-020 | new side |
| 329 | inputs-read: stats line with sign_test | RE-021 | new side |
| 331 | outside-run: no inputs_read listed | RE-022 | new side |
| 332 | outside-run: reason analysis_error | RE-023 | new side |
| (import) | MG_R7_ORACLE_RUNNER missing: KeyError at import | RE-000 | fixed input (environment) |

Diagnostics kept without an id (printed, not counted, as before): the git status of the planted root when the
clean_tree details differ, the first differing line of up to three differing files.

Declared normalizations kept: attempts.jsonl setup and song.read hash fields set to "volatile" and the line re-serialized
as json.dumps(sort_keys=True) writes it; manifest.json without the run_environment block. Python text-mode writes
(Path.write_text: CRLF on Windows) are kept for every planted file the old test wrote in text mode.

Mutation proof (evidence/mutation-log.txt, mutation-log-2.txt; 15 oracle copies x 3 cases = 45 cases): old and new
agree on every case, with equal failed-check counts on both sides. Caught ids: RE-001 (m_exit_refused, m_cluster_gate),
RE-003 (most mutants), RE-004 (m_outcome_line, m_analysis_error, m_analysis_reason), RE-005 (m_exit_refused,
m_analysis_error), RE-010 (m_hash_mismatch, m_indent, m_note), RE-012 (m_cluster_gate), RE-013 (m_analysis_reason),
RE-016 (m_traceback), RR-010 (m_home), RC-001 (m_note), RC-002/RC-003 (m_context_attr, m_note), RC-005 (m_context_attr,
m_note: the extra name on the old side changes the planted difference). m_cluster and m_analysis_error left RE-012 and
RE-013 passing (the oracle still refused; "analysis_errorX" holds "analysis_error"), hence the second run.
