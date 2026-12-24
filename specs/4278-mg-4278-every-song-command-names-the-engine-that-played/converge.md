# Outside converge: MG-4278 (every song command names the engine that played)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged
- Gaps: 0

Gate results: C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv. Every test named below is `tier_gate` and Passed.
Shared list: `mgl::engineSwaps` / `gen::engineSwapNotice|engineSwapText|engineSwapLines` (src/generators/engine_swap.cpp).

| Item | Caller from entry point | Gate test | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001 | every caller below uses `mgl::engineSwaps` and the gen:: texts; table tests/mgl/engine_callers.txt | mgl.engine_callers; core.engine_callers.same_list | n/a | none |
| FR-002 | studio window: plan editor apply src/gui/mgl_editor.cpp:594 (workspace) and :609 (no workspace) via swapNotice :50; workbench load src/gui/composer_workbench.cpp:283, compare :482; composer session start src/gui/composer_session.cpp:403 -> compilePlan :96-119 -> start :588 -> :649; resume :1545-1558 | test_engine_swaps_window; test_composer_resume_run | notice text "another engine" rows (checked by both tests) | none |
| FR-003, FR-018 | session panel line src/gui/composer_session.cpp:997 (`p.engineSwaps` beside the stored summary) | core.engine_callers.staged_change; test_engine_swaps_window | proposal line with notice (checked) | none |
| FR-004 | gen::engineSwapNotice (at most three, then count), used by all window places above | core.engine_callers.texts; test_engine_swaps_window | part, section, asked, played/silent (checked) | none |
| FR-005 | `studio plan diff/apply` src/cli/studio/studio_plan.cpp:462 schema + :552/:569; `studio song create` src/cli/studio/studio_song.cpp:365, :1120; `studio analyze --seeds` src/cli/studio/studio_analyze_seeds.cpp:70; fix preview `mgl fix-preview` src/cli/mgl_cli.cpp:976; MCP song tools src/orchestration/song_tools.cpp, src/mcp/tools/workspace_tools.cpp | cli.engine_swaps_commands; cli.auto_engine_swaps; core.engine_callers.same_list | `engine_swap_count`, `engine_swaps` (checked) | none |
| FR-006 | experiment answers: src/cli/studio/studio_critique_consistency.cpp:102; studio_analyze_seeds.cpp:165 (seeds-compare); src/orchestration/revision_arms.cpp; lab commands in studio_album_export.cpp | cli.engine_swaps_commands; core.engine_callers.experiments | `engine_swaps_by_seed` description says missing = no swap (studio_critique_consistency.cpp:129, studio_analyze_seeds.cpp:100); checked by governance.r6_studio_catalog_docs, governance.r6_studio_cli_reference | none |
| FR-007 | `midigenesis batch`/`reproduce` src/cli/main.cpp:1590; `ws compose` src/cli_ws/ws_cli.cpp:2523; register fix src/orchestration/register_fix.cpp | cli.engine_swaps_commands; core.engine_callers.song_again; core.engine_callers.register_fix | one line per swap (checked) | none |
| FR-008 | `midigenesis generate` src/cli/main.cpp:920 (`played=`) | cli.engine_swaps_commands | `strategy=` / `played=` / `silent` (checked) | none |
| FR-009, FR-013 | model draft check and proposal: src/orchestration/specialists/specialist_util.cpp -> src/orchestration/song_tools.cpp (MCP tool) | core.engine_callers.draft; core.engine_callers.draft_without_notes | list and number, no pitch under statistics-only (checked) | none |
| FR-010, SC-002 | table tests/mgl/engine_callers.txt (incl. src/orchestration/session_locks.cpp told by composer_session.cpp, MG-4262 rows) | mgl.engine_callers | n/a | none |
| FR-011, SC-003 | no-swap answers stay quiet: tests/cli/engine_swaps_commands.cmake expect_quiet/expect_none :132-321 | cli.engine_swaps_commands | 0 / nothing (checked) | none |
| FR-012, SC-004 | no note or record change; stored hashes guarded by the product suite | whole product suite Passed (golden/hash tests) | n/a | none |
| FR-014 | core stays Qt/network-free | governance.qt_free_core; build.qt_free_core_guard | n/a | none |
| FR-015, SC-005 | "asked engine" wording in MCP descriptions (src/mcp/tools/inspection_tools.cpp, arrangement_tools.cpp) | mcp.tool_catalog_current | descriptions (checked against tests/fixtures/mcp/interop/tools.catalog.txt) | none |
| FR-016 | same plan via `studio plan apply` and MCP tool | core.engine_callers.same_list | n/a | none |
| FR-017 | later call of the same song flow reads the recorded list (studio_song.cpp:1141, song status) | cli.engine_swaps_commands; test_composer_resume_run | n/a | none |
| FR-019 | docs/guides/engines.md:156-183 | read (no test of its own; docs check not in the gate) | page text, by reading | none (doc) |
| SC-001 | each place above made to swap the way a person would | test_engine_swaps_window; cli.engine_swaps_commands; core.engine_callers.* | | none |

Open tasks, not FR/SC gaps: T028/T030 (planted-fault patches and red logs) and T032 (old-vs-new byte comparison log) are still open;
T039 (after MG-4262/MG-3947) is met in the code at composer_session.cpp:96-119, :403, :1558 and engine_callers.txt:80, and its three tests
passed on gate 2. T020 is optional. No Convergence phase appended (tasks already name the remaining work).
