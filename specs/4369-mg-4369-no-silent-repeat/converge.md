# Outside converge: MG-4369 (no silent repeat by Claude Code)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged
- Gaps: 0

Every test below is `tier_gate` and Passed in gate 2 (C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv).
Entry points: `factory run|status` (src/cli/factory_batch_cli.cpp), the factory Run page and Ask view (src/gui/factory_run_page.cpp,
src/gui/factory_ask_view.cpp), studio sends over the CLI route (src/qt/cli_studio_route.cpp -> src/qt/claude_cli.cpp runClaudeCli),
the AI panel and brief panel (src/gui/ai_verb_panel.cpp, src/gui/brief_editor.cpp), and the experiment lane (tests/tools/real_validation.cpp, the lane tool).

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001 | studio send -> runClaudeCli -> src/ai/provider/claude_cli_stream.cpp parseCliStream (api_retry lines); factory -> src/ai/factory/factory_join.cpp streamFacts; tool loop tests/tools/cli_bridge/cli_tool_loop.cpp | test_claude_cli_stream (apiRetriesAreCounted); cli.factory_cli_retries; test_cli_tool_loop | n/a | none |
| FR-002, SC-001 | cell record src/qt/claude_cli_provider.cpp cliCellRecordJson; attempt record src/ai/factory/factory_run.cpp; lane records tests/tools/real_validation.cpp:2478-2494 | test_claude_cli_provider (cellRecordNamesTwoRepeats); cli.factory_cli_retries; test_real_validation_cli (:192, :422) | n/a | none |
| FR-003, SC-005 | records without `repeats` read as "not measured" | cli.factory_cli_retries (old record case, test_factory_cli_retries.cpp:124) | n/a | none |
| FR-004, SC-002 | one function buildCliEnvironment (src/ai/provider/claude_cli_args.cpp, cliRepeatVariables) used by runClaudeCli, studio route version/help (cli_studio_route.cpp:247-255), send (:1126), `/usage` (:1635), tool loop | core.factory_config_dir; test_claude_cli_invoker; test_cli_tool_loop; test_claude_cli_flags | n/a | none |
| FR-005 | parent/caller value never passed, name in `repeats.not_passed` (src/qt/claude_cli.cpp) | test_claude_cli_invoker; core.factory_config_dir | n/a | none |
| FR-006 | lane plan `repeats` and `resumed_on_new_build` (real_validation.cpp:2478, :2494) | test_real_validation_cli | n/a | none |
| FR-007 | `factory status` text (factory_batch_cli.cpp, cliRepeatsSentence); Run page cell table factory_run_page.cpp:567-568; Ask view song list; AI panel ai_verb_panel.cpp reply(); brief panel brief_editor.cpp:721, :821 | cli.factory_cli_retries; test_factory_panel (:718-723); test_ai_verbs_gui (:404); test_proof_e_gui (repeatsAreSaidOnTheBriefPanel); test_verb_reply_kept (codeRepeatsAreSaidInThePanel) | "Claude Code repeated the request N times although 0 repeats were asked for" (checked) | none |
| FR-008, FR-009, SC-004 | claude_cli_stream.cpp:469 and :615 (shapes A and B) -> cliNetworkWords :620-626; unknown class -> `cli.uncertain` :476-479 | test_claude_cli_stream (networkFaultSaysWhatCameBack, shape B); cli.factory_cli_retries | "the connection to Claude broke during the send (...); ... not sent again by itself" (checked by the stream test) | none |
| FR-010 | 429/529 stay rate_limit / overload | test_claude_cli_stream; cli.factory_cli_retries | n/a | none |
| FR-011 | factory_run.cpp:304-309, :1404, :1531-1534 (uncertain, pause, go on; rerun only by "again") | cli.factory_cli_retries | "may have been processed ... sending it again can cost again" (checked); guide docs/cli/README.md:824 (read) | none |
| FR-012 | docs/cli/README.md:801-815 "asked for, not confirmed"; `limit_confirmed` false everywhere | test_real_validation_cli; test_claude_cli_provider | guide by reading | none |
| FR-013 | Ask view approve() and runStep() pass the program sum (src/gui/factory_ask_view.cpp), Run page (factory_run_page.cpp), CLI; consentStale in factory_run.cpp (empty sum = stale "binary") | test_factory_ask (approvalNamesThisProgram, anotherOrEmptyProgramSumIsStale) | consent asked again (checked) | none |
| FR-014 | only "0" in cliRepeatVariables | core.factory_config_dir | n/a | none |
| FR-015 | consent wording unchanged | test_claude_cli_studio_route (consentWordingIsTheApprovedText) | guide makes no such claim (read) | none |
| SC-003 | planted faults P1, P2, P2b, P3 (logs in C:/GIT/MidiGenesis-tmp/mg4119-logs/) | the tests above | n/a | none |

Open tasks met in the code but not ticked (this reader ticks nothing): T021 (cli_studio_route.cpp:255, :1126, :1635), T028 (cliNetworkWords),
T029 (docs/cli/README.md:801-824), T042 (factory_run_page.cpp:567), T044-T046 (tests named above, all Passed). T030 (test-audit row),
T036 (old-record viewing by hand) and T037 (hand-over to another branch) are process tasks. No Convergence phase appended.
