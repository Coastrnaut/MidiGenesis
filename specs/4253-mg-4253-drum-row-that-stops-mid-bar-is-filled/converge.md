# Outside converge: MG-4253 (a drum row that stops in the middle of a bar is filled with rests and named)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps (2, test coverage only; the code paths are all present).

Reading rule: src/mgl/chart_reader.cpp:463-491 (filled row, the warning text "the drum row stops inside a bar: N steps, bars here
have B; [1 step over (maybe a miscount);] filled with ... to N bars"), :200 filledRowWarnings; code severity in chart_codes.cpp.
Entry points and chains (midigenesis CLI src/cli/main.cpp; midigenesis_ws studio/MCP; studio window):
midi-export main.cpp:2811 (warning print) ; kick-lock and the chart-* commands main.cpp:2145, :2435 ; chart lint / chart check
--identity src/cli/chart_identity_cli.cpp:58, :125 ; target src/cli/target_cli.cpp:69 <- src/analysis/v4_target.cpp:293 ;
suggest src/cli/suggest.cpp:519-522 ; MCP chart tools src/mcp/tools/mgl_tools.cpp:1084 ; chart-write src/mgl/chart_writer.cpp:163-166 ;
studio chart patch src/orchestration/chart_patch.cpp:531-532 ; factory post src/cli/factory_post_cli.cpp:173 ->
src/orchestration/factory_post.cpp:594-629 (several replies / join stay strict :594, :890), index note :455-467 ; factory rebuild
src/orchestration/factory_rebuild.cpp:121, :153 ; re-proof src/orchestration/factory_reprove.cpp:593-597, :1083-1091 ; join
src/ai/factory/factory_join.cpp:27, :653 ; studio song page src/gui/factory_panel.cpp:538 ; sentence window src/gui/brief_editor.cpp:945-946.
All tests named below are tier_gate and Passed in gate 2.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 row read as if dots followed | chart_reader.cpp:463-491 via every chain above | core.chart_filled_row, cli.chart_filled_row Passed | n/a | none |
| FR-002 MIDI equal to the filled row | midi-export main.cpp:2811 -> chart_smf | cli.chart_filled_row (recorded hashes), mcp.chart_cli_parity Passed | n/a | none |
| FR-003 one warning, code, line, steps, bar, rests, bars | chart_reader.cpp:488-491 | core.chart_filled_row, cli.chart_filled_row, mcp.chart_cli_parity Passed | `chart.count.bar_steps: line 9: the drum row stops inside a bar: 36 steps, bars here have 16; ...`; checked | none |
| FR-004 "1 step over" | chart_reader.cpp:489 | core.chart_filled_row, cli.chart_filled_row Passed | "1 step over (maybe a miscount)"; checked (33 yes, 36/47 no) | none |
| FR-005 both dialects, every chart version | chart_reader.cpp (dialect-free) | core.chart_filled_row (versions 1-3, both dialects) Passed | n/a | none |
| FR-006 every refusing place accepts and names it | chains above | cli.chart_filled_row part 5 (kick-lock, chart lint, --identity, chart-extract/write/morph/replace, target, suggest), cli.kick_lock_mg3762, mcp.chart_cli_parity, mcp.chart_check, core.chart_patch, core.chart_filled_row (format preview, refresh from score :100-118), core.proof_e_flow Passed | warning lines; checked | `studio chart check` command not tested for the row (its MCP twin chart.check is) |
| FR-007 --strict-warnings refuses, writes nothing | midi-export | cli.chart_filled_row Passed | refusal; checked | none |
| FR-008 factory post holds not, record/event/print | factory_post_cli.cpp:173 -> factory_post.cpp:594-629 | cli.chart_filled_row part 2 Passed | printed remark; checked | none |
| FR-009 deliver index note | factory_post.cpp:455-467 | cli.chart_filled_row part 2 Passed | "; 1 drum row filled with rests (...)"; checked | none |
| FR-010 studio song page row and notes | factory_panel.cpp:538 | test_factory_panel Passed | row count and notes; checked | none |
| FR-011 reply stored as it came | factory_post.cpp (reading only) | cli.chart_filled_row part 2 (bytes equal) Passed | n/a | none |
| FR-012 joins as strict as before | factory_join.cpp:27, :653; factory_post.cpp:594, :890 | core.factory_filled_row (reasons word for word) Passed | held reason unchanged; checked | none |
| FR-013 re-proof uses the record's rule | factory_reprove.cpp:593-597, :1083-1091 | core.factory_filled_row, cli.chart_filled_row (re-proof) Passed | n/a | none |
| FR-014 chart and command references | docs/mgl/chart.md:282, :599; docs/cli/README.md:303 | read | docs text | none |
| FR-015 no provider contacted | offline paths only | n/a (no send in any path) | n/a | none |
| FR-016 rebuild only for one reply; warning with pattern and sections; refusal reason | factory_rebuild.cpp:121, :153; studio rebuild factory_panel.cpp | core.factory_rebuild, cli.factory_rebuild, cli.chart_filled_row part 3, test_factory_panel Passed | warning with pattern/sections, refusal reason; checked | none |
| FR-017 stderr print; JSON lists warnings; exit/score unchanged | as FR-006 | cli.chart_filled_row, mcp.chart_cli_parity, core.chart_patch Passed | checked | none |
| FR-018 no repair request; sentence window lists it | brief_editor.cpp:945-946; proof_e flow | core.proof_e_flow, test_proof_e_gui Passed | window line; checked | none |
| FR-019 AI section edit, global change, AI panel song, studio change keep refusing a new such row | remark comparison in those paths (unchanged) | no test found that plants a new filled row in these four places | n/a | refusal kept but untested |
| SC-001 all exported, MIDI equal | as FR-002 | cli.chart_filled_row Passed | n/a | none |
| SC-002 found in output, record, index, studio | as FR-003, FR-008-010 | cli.chart_filled_row, test_factory_panel Passed | checked | none |
| SC-003 songs without the row unchanged | as FR-017 | cli.chart_filled_row (unchanged song), the other chart and factory tests Passed | n/a | none |
| SC-004 joins and re-proofs as before | as FR-012/013 | core.factory_filled_row Passed | n/a | none |
| SC-005 each command of FR-006 names the row, none for the filled-with-dots chart | as FR-006 | as FR-006 | checked | as FR-006 (studio chart check) |

Gaps
1. FR-019: no gate test shows that an AI section edit, an AI global change, the AI panel's new song and a studio change still refuse a newly brought filled row (MEDIUM: wrong notes could pass silently if a later change loosened it).
2. FR-006/SC-005: `midigenesis_ws studio chart check` is not tested with such a row on the command line (LOW; MCP chart.check is).
Note: T017 (shared build and planted faults) is an open box.
