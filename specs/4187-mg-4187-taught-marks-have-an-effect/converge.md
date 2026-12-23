# Converge: MG-4187 (2026-12-23, slot agent-alias, branch feat/mg-4187-4188-chart-marks)

State: the code is at 49d0d4dbd2 (rules_used only for rows of several chart versions, the lead's answer 1). It is not built or tested yet: the build stopped at the lead's request before the full
test run (T037, T039), so every test named below is still to be run. Before the first build, a second read found two faults
in chart_rules_versions_check, both fixed: a26d97977b (MG_TEST_MAIN_ARGS) and 4b144beb83 (planted prints OK only with no
failure). Logs will be in C:/GIT/MidiGenesis-tmp/agent-alias-scratch/ (outside the repository): build4187*.log, and the
test logs to come.

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 KIT over names the removed patterns, lanes, counts | src/mgl/chart_expand.cpp:297-320 (lost/lostOrder, "note: KIT over removes"); code src/mgl/chart_codes.cpp:120 | core.chart_marks_remarks (funk.over_kit, over_kit_steps, over_kit_kit fixtures; detailProblem tests/mgl/chart_marks_check.cpp:104), cli.chart_marks |
| FR-002 `!` and `'` on N lines | src/mgl/chart_diagnose.cpp:233 (chart.mark.exact_ignored, in markEffects :207) | core.chart_marks_remarks (exact_marks, exact_marks_v3), core.chart_marks_taught (rows "! on N", "' on N") |
| FR-003 len= that reaches no G or S line | chart_diagnose.cpp:254 (chart.option.len_unused) | core.chart_marks_remarks (len_unused, len_used), core.chart_marks_taught (len= rows) |
| FR-004 vel=/len= on a copy with no lines of its own | chart_diagnose.cpp:246 (chart.option.copy_unused) | core.chart_marks_remarks (copy_unused, copy_own_line), core.chart_marks_taught (copy rows) |
| FR-005 swing in 6/8, 9/8, 12/8 | chart_diagnose.cpp:264 (chart.swing.compound_metre: header, section and PAT swing=) | core.chart_marks_remarks (swing_compound, swing_pat, swing_simple, industrial.swing_compound), core.chart_marks_taught (SWING rows) |
| FR-006 late @ (chart.velocity.late_at); not_carried as on main | chart_diagnose.cpp:319 onwards (lead, late/lateAt/lateLine), :464 (the note) | core.chart_marks_remarks (at_late, at_late_v3; detail "line(s) 8", "last @60 on line 7"), core.chart_marks_taught (@ rows) |
| FR-007 LAYER left out names its line, section and use | src/mgl/chart_expand.cpp:447-462 ("note: LAYER into"); code chart_codes.cpp:121 | core.chart_marks_remarks (layer_skipped fire and clean), core.chart_marks_taught ("LAYER where the lane has a pattern") |
| FR-008 no note, byte or count changes | the remarks are Severity::Note (chart_diagnose.cpp:233-464) and the expander's "note: " lines | core.chart_marks_bytes (24 SHA-256 values of the base drop build-proto-1996e5c352), core.chart_marks_counts, cli.chart_marks (midi-export bytes, warning count, --strict-warnings) |
| FR-009 stable codes, "line N: ", what to write instead; rules versions /10-/15 | the messages in chart_diagnose.cpp and chart_expand.cpp; include/midigenesis/mgl/chart_check.h:23-31 | core.chart_marks_remarks (rowProblem: each finding starts with its line; JSON rules /10 and /12), core.chart_format3 (/11, /12) |
| FR-010 every taught mark compared with and without it | tests/mgl/chart_marks_check.cpp:222 (taughtRows) | core.chart_marks_taught, core.chart_marks_planted (faults 5 and 6) |
| FR-011 stored records stay | no changed code path writes a stored record: factory_reprove.cpp writes only its new report folder (ReproveOptions::out); the notes appear in checks run from now on | core.chart_rules_versions_reprove (each of the twelve versions re-proved without a difference) |
| FR-012 not an unplayed control | chart_diagnose.cpp:504 (unplayedControlCodes as on main), :510 (isMarksNoteCode) | core.chart_marks_remarks (isMarksNoteCode and !isUnplayedControlCode for all seven), core.chart_marks_counts (unplayed counts the same), cli.chart_marks (chart lint) |
| FR-013 one table of twelve versions; re-proof by its own; unknown ids refused | src/mgl/chart_check.cpp:235 (checkRulesVersions), :244 (findCheckRules), :255 (ChartCheck::rules), :282 (marks off drops the expander's notes); src/orchestration/factory_reprove.cpp:559-573; factory_post.cpp:519 | core.chart_rules_versions_table, _reprove (unknown id 'mgchart-check/99' refused as reprove.input_mismatch), _planted |
| FR-014 check-corpus names the rules each row used | chart_check.cpp:407 (side: c.rules()), :487 (checkCorpusRowRules), :495 (checkCorpusRules); src/cli/studio/studio_chart.cpp:614-620, :796-797 (output schema) | core.chart_rules_versions_corpus, _corpus_planted; cli.chart_check_corpus_rules and _planted (the version-1 answer byte for byte against tests/fixtures/chart_rules_corpus/, goldens of build-proto-751711186f with the ids mapped; red on that build for the mixed corpus: red-check-corpus-rules.log); core.chart_check; command reference not yet regenerated (T040) |
| SC-001 seven cases, each with a twin without its mark | as FR-001 to FR-007 | core.chart_marks_remarks (at least 12 fire and 11 clean rows of tests/fixtures/chart_marks/expected.tsv) |
| SC-002 MIDI bytes as on the base revision | as FR-008 | core.chart_marks_bytes (tests/fixtures/chart_marks/midi-golden.tsv), cli.chart_marks |
| SC-003 every row SC-003 lists has an effect or a remark (row "@ later in the line": chart.velocity.late_at) | as FR-010 | core.chart_marks_taught, core.chart_marks_planted (fault 5: 2 rows fail without chart.mark.short_ignored) |
| SC-004 research run folder and song sheet unchanged | nothing under the research run folder or the song sheet is changed by the branch; no stored record is written (as FR-011) | review of the diff; core.chart_rules_versions_reprove |
| SC-005 each check has a planted fault it catches | tests/mgl/chart_marks_check.cpp:369 (planted 1-7), tests/core_standalone/chart_rules_versions_check.cpp:312 (planted 1-4) | core.chart_marks_planted, core.chart_rules_versions_planted, cli.chart_marks_planted |
| SC-006 same acceptance and counts on all test data | chart_marks_check.cpp:160 (countDiffs) | core.chart_marks_counts (at least 100 chart readings, funk and industrial; planted 7 turns a note back into a warning) |
| SC-007 twelve versions and a joined reply re-prove | as FR-013 | core.chart_rules_versions_reprove |
| SC-008 check-corpus corpora | chart_rules_versions_check.cpp:233 (corpusFaults: CHART 3 alone, mixed, version 1 plain and filled, rules_used only for the mixed one); tests/cli/chart_check_corpus_rules.cmake | core.chart_rules_versions_corpus, _corpus_planted (today's summary line fails 2 of the 3 corpora), cli.chart_check_corpus_rules, _planted (3 of 3 planted faults) |
| US1/AC1-AC3 | as FR-001 | core.chart_marks_remarks (over_kit fire, the CONGA after KIT clean, over_kit_kit clean) |
| US2/AC1-AC7 | as FR-002 to FR-006, FR-008 | core.chart_marks_remarks, core.chart_marks_counts (AC7) |
| US3/AC1-AC2 | as FR-007 | core.chart_marks_remarks (layer_skipped fire and clean) |
| US4/AC1-AC2 | as FR-010 | core.chart_marks_taught, core.chart_marks_planted |
| ledger AC-1 | as FR-010 | core.chart_marks_taught |
| ledger AC-2 | gap, by design: whether KIT over should spare the hand drums and whether the sheet asks for CHART 3 are research's and the format owner's choices (Assumptions) | open for research |
| ledger AC-3 | as FR-011 | core.chart_rules_versions_reprove |

Still open: T037, T039 (build and the targeted tests, with cli.chart_check_corpus_rules and _planted), T040 (command reference and interface index), and the reader's
boxes in checklists/design.md and checklists/requirements.md.
