# Outside converge: MG-4210 (a planned run reads its songs in the dialect it was planned with)

Date: 2026-12-24. Commit: fc642405e1. Batch: batch-04 (outside converge, decision 446 A3, 5b).
Outcome: converged (0 gaps).

Entry points: `midigenesis factory plan|run|rerun` (src/cli/main.cpp:3701 isFactoryBatchCommand -> :3706
`mg::cli::runFactoryCommand`; the same runner serves `midigenesis_ws` with the cli route) and the studio's factory run page.
Chain: src/cli/factory_batch_cli.cpp:275 runFactoryCommand -> `--dialect` :539-545 (ro.planDialect) -> plan print :602 ->
src/ai/factory/factory_run.cpp planRun :376 (dialect_changed :432, :435; pin dialect :483) / runFactory :785 (kept dialect
:913-914 -> checkKeptDialect :365-373, keptDialect :338-351 with factory.dialect_unreadable :346) -> runDialect :357-358 ->
summary label :1774 -> join src/ai/factory/factory_join.cpp:558-559 (held words).
Tests, all tier_gate and Passed in gate 2: core.factory_run, cli.factory_cli_route, test_factory_panel, core.factory_interleave,
core.factory_songs, core.factory_seam_damage, core.factory_watch, cli.factory_from_cell.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 plan writes and prints the dialect | factory_batch_cli.cpp:543 -> factory_run.cpp:483; print :602 | core.factory_run, cli.factory_cli_route Passed | `dialect funk`; checked (route test) | none |
| FR-002 run/rerun use the plan's dialect (join, check, summary) | factory_run.cpp:357, :1774; factory_join.cpp | core.factory_run, cli.factory_cli_route, test_factory_panel (studio page) Passed | summary names funk; checked | none |
| FR-003 another dialect refused, nothing sent or changed (plan, run, rerun, detached) | factory_run.cpp:432 (plan), :913-914/:370 (run) | core.factory_run, cli.factory_cli_route (with --detach) Passed | "this run was planned and approved with the dialect funk, not industrial ..."; checked | none |
| FR-004 plan without dialect unchanged, same hash | factory_run.cpp:483 adds the key only when given | core.factory_run Passed | none | none |
| FR-005 plan --dialect on an older plan refused, says what to do | factory_run.cpp:435 | core.factory_run Passed | "the plan in this folder names no dialect; give --dialect at factory run or plan a new ..."; checked | none |
| FR-006 held note names the missing dialect and the three values | factory_join.cpp:558-559 | core.factory_run, test_factory_panel Passed | "no dialect was given to read the cut against (funk, industrial or mixed); give --dialect at the next factory run ..."; checked | none |
| FR-007 request text, approvals, guards, sends unchanged | only plan, refusal and join reading changed | core.factory_run and the other factory tests above Passed unchanged | none | none |
| FR-008 brief pool as before | factory_batch_cli.cpp:540 refuses --dialect for a pool | core.factory_run Passed | "--dialect is for a cell list ..." | none |
| FR-009 guide describes the four rules | docs/cli/README.md:3194-3196 | read (docs jargon checks run in CI) | guide text | none |
| FR-010 first run dialect kept; later ones compared; unreadable refused | factory_run.cpp:913-914, :365-373, :338-351 | core.factory_run Passed | factory.dialect_changed / factory.dialect_unreadable texts; checked | none |
| SC-001 delivered, same joined bytes | as FR-002 | core.factory_run Passed | n/a | none |
| SC-002 0 sends, 0 changed files | as FR-003 | core.factory_run Passed | n/a | none |
| SC-003 every held cut names the reason | as FR-006 | core.factory_run Passed | n/a | none |
| SC-004 plan hash unchanged without dialect | as FR-004 | core.factory_run Passed | n/a | none |
| SC-005 planted fault fails the test | planted patches in MidiGenesis-tmp (recorded in tasks.md) | not re-run here | n/a | none |
| SC-006 second dialect in a dialect-less folder: 0 sends | as FR-010 | core.factory_run Passed | n/a | none |

No gaps. Line numbers above are at fc642405e1 (they moved since the inside converge in tasks.md).
