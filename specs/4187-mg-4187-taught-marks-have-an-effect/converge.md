# Converge MG-4187
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: converged
Reader: outside converge reader, batch 05

Entry points that run the chart check (all reach `chart::checkChart`, `src/mgl/chart_check.cpp`, which runs the expander
`src/mgl/chart_expand.cpp` and `readerDiagnostics` in `src/mgl/chart_diagnose.cpp`):
(C1) `midigenesis_ws studio chart check FILE --dialect D --json` -> `src/cli/studio/studio_chart.cpp:209` `cmdCheck` -> :243 `checkChart`;
(M) MCP tool chart.check -> `src/mcp/tools/mgl_tools.cpp:450`; (C2) `midigenesis chart lint` -> `src/cli/chart_identity_cli.cpp:88` `chartLint`;
(C3) `studio chart check-corpus` -> `studio_chart.cpp:585` `cmdCheckCorpus` -> :614-629; (C4) `midigenesis factory reprove` ->
`src/cli/main.cpp:3733` -> `src/cli/factory_post_cli.cpp:548,326` `cmdReprove` -> `src/orchestration/factory_reprove.cpp:587-589` ->
`factory_post.cpp:595-599` (`checkOptions.marks`). Every test below is tier_gate and Passed in test-product.log: `core.chart_marks_remarks` #4096,
`core.chart_marks_counts` #4097, `core.chart_marks_bytes` #4098, `core.chart_marks_taught` #4099, `core.chart_marks_planted` #4100, `cli.chart_marks` #2957,
`cli.chart_marks_planted` #2958, `core.chart_rules_versions_table` #581, `_reprove` #582, `_planted` #583, `_corpus` #584, `_corpus_planted` #585,
`cli.chart_check_corpus_rules` #2959, `cli.chart_check_corpus_rules_planted` #2960, `core.chart_check` #4092, `core.chart_format3` #4095.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | C1/M/C2 -> expander `chart_expand.cpp:326` `say(u.line, "note: KIT over removes ...")`; code `chart_codes.cpp:120` `chart.note.over_kit` | `core.chart_marks_remarks` (exact counts, KIT-first and KIT-over-KIT rows), `cli.chart_marks` (`studio chart check --json`), `core.chart_marks_planted` (KIT notes counted) (Passed) | "line N: note: KIT over removes <pattern> (<lane>, n notes) in ..." (detail checked in `core.chart_marks_remarks`) | - |
| FR-002 | `chart_diagnose.cpp:233` `chart.mark.exact_ignored` (Note) | `core.chart_marks_remarks`, `core.chart_marks_taught` ("! on N", "' on N") (Passed) | message via `core.chart_marks_remarks` (starts "line N: ") | - |
| FR-003 | `chart_diagnose.cpp:254` `chart.option.len_unused` | `core.chart_marks_remarks`, `core.chart_marks_taught` (len= rows) (Passed) | as FR-002 | - |
| FR-004 | `chart_diagnose.cpp:246` `chart.option.copy_unused` | `core.chart_marks_remarks`, `core.chart_marks_taught` (copy rows) (Passed) | as FR-002 | - |
| FR-005 | `chart_diagnose.cpp:264` `chart.swing.compound_metre` (header, section, PAT `swing=`) | `core.chart_marks_remarks` (incl. industrial), `core.chart_marks_taught` (SWING 4/4, 3/4, 6/8) (Passed) | names the metres (`core.chart_marks_remarks` detail) | - |
| FR-006 | `chart_diagnose.cpp:464` `chart.velocity.late_at`; `not_carried` unchanged | `core.chart_marks_remarks` (detail "last @60 on line 7"), `core.chart_marks_taught` (@ rows), `core.chart_marks_planted` (late line not listed) (Passed) | "last @60 on line N" (`core.chart_marks_remarks`) | - |
| FR-007 | `chart_expand.cpp:481` `say(l.line, "note: LAYER into ... is left out of section ...")`; `chart_codes.cpp:121` | `core.chart_marks_remarks` (fire and clean rows, LAYER's line, section, use), `core.chart_marks_planted` (played LAYER) (Passed) | "note: LAYER into <lane> on line N is left out of section \"S\" ..." (`core.chart_marks_remarks`) | - |
| FR-012 | `chart_diagnose.cpp:504` `unplayedControlCodes` as on main; :510-512 `isMarksNoteCode` | `core.chart_marks_remarks` (`isMarksNoteCode && !isUnplayedControlCode`, test :336-337), `core.chart_marks_counts`, `cli.chart_marks` (chart lint count) (Passed) | chart lint unplayed count (`cli.chart_marks`) | - |
| FR-008 | all remarks `Severity::Note` (`chart_diagnose.cpp:233-464`) and expander "note: " lines | `core.chart_marks_bytes` (SHA-256 of the base drop), `core.chart_marks_counts`, `cli.chart_marks` (midi-export bytes, warning count, `--strict-warnings`) (Passed) | - | - |
| FR-009 | codes in `chart_codes.cpp:120-121`, `chart_diagnose.cpp`; ids `include/midigenesis/mgl/chart_check.h:29-34` (`/16`-`/21` after MG-4221, as FR-009 says) | `core.chart_marks_remarks` (each finding starts with its line), `core.chart_format3`, `core.chart_check` (Passed) | the "line N: " prefix (`core.chart_marks_remarks`) | - |
| FR-013 | `chart_check.cpp:302-310` one table (eighteen rows with MG-4221, per FR-009); `findCheckRules`; reprove by own version `factory_reprove.cpp:587-589`, `factory_post.cpp:597` | `core.chart_rules_versions_table`, `_reprove` (each version and the held joined reply; unknown id refused by name), `_planted` (Passed) | "post.json names the check rules '<id>', which this build does not know" (`factory_reprove.cpp:589`; `core.chart_rules_versions_reprove`) | - |
| FR-014 | C3 `studio_chart.cpp:614-629` (`rules`, `rules_used`, `marks_notes`), schema :805-807; generated reference holds `rules_used` | `core.chart_rules_versions_corpus`, `_corpus_planted`, `cli.chart_check_corpus_rules` (version-1 answer byte for byte against goldens), `cli.chart_check_corpus_rules_planted` (Passed) | schema descriptions of `rules_used`, `marks_notes` (`cli.chart_check_corpus_rules` checks the JSON fields) | - |
| FR-010 | test-side requirement | `core.chart_marks_taught` (table of SC-003), `core.chart_marks_planted` (short-mark remark dropped) (Passed) | - | - |
| FR-011 | no changed path writes a stored record: reprove writes only its report folder; checks run from now on carry the notes | `core.chart_rules_versions_reprove` (twelve old versions re-prove without a difference) (Passed) | - | - |
| SC-001 | as FR-001..007 | `core.chart_marks_remarks` (fire and clean twin per case) (Passed) | - | - |
| SC-002 | as FR-008 | `core.chart_marks_bytes`, `cli.chart_marks` (Passed) | - | - |
| SC-003 | as FR-010 | `core.chart_marks_taught`, `core.chart_marks_planted` (Passed) | - | - |
| SC-004 | as FR-011 (by reading: no write to records, the research folder or the song sheet) | `core.chart_rules_versions_reprove` (Passed) | - | - |
| SC-005 | planted modes | `core.chart_marks_planted`, `cli.chart_marks_planted`, `core.chart_rules_versions_planted`, `core.chart_rules_versions_corpus_planted`, `cli.chart_check_corpus_rules_planted` (Passed) | - | - |
| SC-006 | as FR-008 | `core.chart_marks_counts` (funk and industrial, every fixture chart) (Passed) | - | - |
| SC-007 | as FR-013 | `core.chart_rules_versions_reprove` (Passed) | - | - |
| SC-008 | as FR-014 | `core.chart_rules_versions_corpus`, `cli.chart_check_corpus_rules` and their planted tests (Passed) | - | - |

## Gaps
None in code or gate tests. Record note (not a gap of FR/SC): every task box in tasks.md (T001-T041) is still unticked although the
code and tests they name are present and passed at fc642405e1; this reader ticks nothing.
