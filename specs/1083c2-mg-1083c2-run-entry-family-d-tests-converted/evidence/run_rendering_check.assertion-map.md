# Assertion map: tests/r6/r7/run_rendering_check.py -> mg_core_tests r7_run_harness --case run_rendering

Old file at aafa20fd4 (229 lines, 95 checks per run; it reused run_entry_check.Case, so every pair also counts RE-001..005
of the run-entry map). New: tests/r6/r7/run_harness.cpp. Reach as in run_entry_check.assertion-map.md.

| Old line | Old check | New id | Reach |
|----------|-----------|--------|-------|
| (Case.pair) | per pair RE-001..RE-005 | RE-001..005 | mutant (see run-entry map) |
| 146 | wording case: >= 5 wording-guard lines in deviations.md | RR-001 | new side |
| 152 | raw-json: manifest raw_tables lists raw.json | RR-002 | new side |
| 158 | raw-not-representable: raw_tables reason | RR-003 | new side |
| 163 | evidence-dir: runner-run.json written | RR-004 | new side |
| 166 | runner-run.json command starts `mg_evidence run --entry E90` | RR-005 | new side |
| 167 | no written file holds the home folder | RR-006 | new side |
| 168 | runner-run.json --dev-bin is the `<dev-bin>` placeholder | RR-007 | new side |
| 170 | no written file holds an absolute path | RR-008 | new side |
| 180 | home case: command placeholder | RR-009 | new side |
| 183 | home case, old and new: no home or dev-bin path in written files | RR-010 | mutant (old side) |
| 185 | home case: no absolute path | RR-011 | new side |
| 190 | new only: non-finite number -> exit 5 | RR-012 | new side |
| 198 | new only: unwritable evidence dir -> exit 3 | RR-013 | new side |
| 203 | O5: committed result.md files exist | RR-014 | fixed input (git ls-files) |
| 218 | O5: `result wording` findings equal run_experiment.wording_problems per file | RR-015 | fixed input: its old side is the repository's live runner (never edited), not the export |

The home case passes HOME and USERPROFILE to that pair's processes (the old FakeHome changed os.environ, which every
child inherited). Row O5's old side runs in one Python subprocess that imports the repository's run_experiment.py, as the
old test imported it.

Mutation proof (evidence/mutation-log.txt, mutation-log-2.txt; 15 oracle copies x 3 cases = 45 cases): old and new
agree on every case, with equal failed-check counts on both sides. Caught ids: RE-001 (m_exit_refused, m_cluster_gate),
RE-003 (most mutants), RE-004 (m_outcome_line, m_analysis_error, m_analysis_reason), RE-005 (m_exit_refused,
m_analysis_error), RE-010 (m_hash_mismatch, m_indent, m_note), RE-012 (m_cluster_gate), RE-013 (m_analysis_reason),
RE-016 (m_traceback), RR-010 (m_home), RC-001 (m_note), RC-002/RC-003 (m_context_attr, m_note), RC-005 (m_context_attr,
m_note: the extra name on the old side changes the planted difference). m_cluster and m_analysis_error left RE-012 and
RE-013 passing (the oracle still refused; "analysis_errorX" holds "analysis_error"), hence the second run.
