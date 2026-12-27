# Outside converge: MG-3386

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **converged**

Product entry points: the `midigenesis factory` run and status commands (driven end to end through the real binary by
cli.group1_reply_e2e, tests/cli/CMakeLists.txt:568-573, tests/cli/group1_reply_e2e.cmake), the studio factory run page
(src/gui/factory_run_page.cpp:543) and the ask view (src/gui/factory_ask_view.cpp:302, :327), all reading
`cellStates` (src/ai/factory/factory_run.cpp:715-729) and the end-of-run block (factory_run.cpp:1756-1785).

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result in join-r1-product.log) | (c) user-visible promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 missing/changed reply -> `incomplete`, after existing rules | factory status / factory_run_page.cpp:543 -> factory_run.cpp:715-729 | core.factory_run (tier_gate, Passed); cli.group1_reply_e2e (tier_gate, Passed) | "1 incomplete attempt 1 factory.reply_missing class incomplete" checked group1_reply_e2e.cmake:57 | met |
| FR-002 incomplete counts open; state incomplete, code factory.uncertain, exit 3 | factory run -> factory_run.cpp:1756, :1781-1785; needsPerson factory_watch.cpp:91 | cli.group1_reply_e2e (Passed); core.factory_run (Passed) | "2 cells are pending, uncertain, refused, failed or incomplete; rerun them only with `factory rerun`" checked group1_reply_e2e.cmake:75 | met |
| FR-003 advice text, no automatic resend | factory_run.cpp:722-728 | cli.group1_reply_e2e (Passed) | "the reply file is missing; factory rerun --cell 1 makes a new attempt" checked e2e:58; "was changed" checked in core.factory_run (reply_differs) | met |
| FR-004 restart sends nothing for a cell with an attempt | factory run on the same folder | cli.group1_reply_e2e step 4 (Passed); core.factory_run reopen_no_send (Passed) | n/a | met |
| FR-005 status reads write nothing | cellStates reads only (factory_run.cpp:715-729) | core.factory_run (Passed, file list and mtimes) | n/a | met |
| FR-006 present replies give identical status | same | core.factory_run reply_present (Passed) | n/a | met |
| SC-001 deleted reply incomplete; fault "completed" fails | as FR-001 | core.factory_run, cli.group1_reply_e2e (Passed) | | met |
| SC-002 zero sends on reopen; fault "resend" fails | as FR-004 | same (Passed) | | met |
| SC-003 existing factory tests unchanged | n/a | core.factory_cells, cli.factory_cells, core.take_history_standalone, cli.ws_take_history (all tier_gate, Passed) | | met |

Unticked T001 is a reading step. Gaps: 0.
