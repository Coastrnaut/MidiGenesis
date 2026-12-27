# Outside converge: MG-4274
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (5)
Skill result: tasks_appended (Phase 13, T041..T041)
This replaces the author's converge.md of 2026-12-23 (branch feat/mg-4262-4278-together at 7bd3c24eca); that one stays in Git history.

Read only, no build or run. Product MCP entry: `midigenesis_mcp` builds `mcp::builtinRegistry()` (src/cli_ws/mcp_main.cpp:366, src/mcp/tool_registry.cpp:431-453)
and adds the song workspace tools (src/cli_ws/mcp_main.cpp:367). The studio composer window builds the same registry (src/gui/composer_workbench.cpp:697).
Short names: `ETP.x` = `core.engine_that_played.x` (tier_gate, gate 2 Passed); `auto` = `cli.auto_engine_swaps` (tier_gate, Passed). All tests named below are
tier_gate and Passed in gate 2 unless said otherwise.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | every route below calls gen::addEngineSwaps / addEngineSwapList (src/generators/engine_swap.cpp:49-76); compile list mgl::engineSwaps (include/midigenesis/mgl/compiler.h:209) | yes | ETP.list, ETP.one_section (tier_gate) | Passed | entry `message`, e.g. "BASS in section B (bars 5-8): bass_walking could not write it ([gen.bad_range] ...), so X played" (engine_swap.cpp:11-17) | ETP.* `isBassSwap` checks the sentence (engine_that_played_check.cpp:79-84) | - |
| FR-002 | engine_swap.cpp:54-76 (silent entry has no `played`); locked track taken back in src/mgl/compiler.cpp (T039) | yes | ETP.list, ETP.tools_silent, ETP.locked_track | Passed | "... so it is silent" | ETP.tools_silent (check.cpp:360) | - |
| FR-003 | MCP: workspace.open_project/create_song/revise_song/commit_song/candidate.create (src/mcp/tools/workspace_tools.cpp:354,375,400,421,426 → :174,:198,:260,:298,:310 noteEngineSwaps); edit.preview/apply (edit_tools.cpp:241,256 → :149,:177); generator.apply (generator_tools.cpp:619 → :424,:489); rhythm.apply (rhythm_tools.cpp:657 → :501); mgl.compile_candidate (authoring_tools.cpp:251 → :167,:206); song.compose_draft (song_workspace_tools.cpp:472 → :332); evolve.search (evolution_tools.cpp:1245 → :596,:652) | yes | ETP.tools_song, tools_project, tools_silent, tools_plain, compose_draft, search_tool | Passed | schema text "parts that the asked engine could not write: another engine played, or the part is silent; tell the person" (tool_support.h:268) | ETP.tools_plain checks both fields in every tool's output schema (check.cpp:383-387); mcp.tool_catalog_current Passed | - |
| FR-004 | edit receipt src/mgl/transaction.cpp:364 → edit_tools.cpp:149; draft src/orchestration/full_song_workflow.cpp:765-770 → song_workspace_tools.cpp:332 | yes | ETP.tools_project, ETP.draft_review | Passed | as FR-003 | as FR-003 | partial: a kept review round that changes a swap is not shown through the tool (open T038) |
| FR-005 | CLI `studio auto run --arm best-of-n` (src/cli/studio/studio_auto.cpp:1111 row, :429 arm → :455 each version, :483 winner) | yes | auto (cases narrow, wide, one, none) | Passed | JSON `engine_swaps` / `engine_swap_count` per candidate and in the result | auto | - |
| FR-006 | MCP evolve.search (evolution_tools.cpp:1245 → :594-597 each gene, :652 kept version) | yes | ETP.search_tool | Passed | gene entry keeps `strategy` (asked) beside `engine_swaps` | ETP.search_tool | - |
| FR-007 | CLI `midigenesis campaign` (src/cli/main.cpp:3868 → :1567 runCampaign → src/evolution/campaign.cpp:168 evolve → :225 list); evolve: evolution.cpp:48 (batch), :364-370 (crossing), :378 (change) | yes | ETP.evolution | Passed | campaign record `engine_swaps` | ETP.evolution (check.cpp, records swap/plain/first) | - (a change inside a whole evolution is only tested at function level, open T023; writeOver is tested in ETP.list) |
| FR-008 | lab arm: CLI `studio lab arm` (src/cli/studio/studio_lab.cpp:678 row → :169 labcmd::runArm → src/evolution/lab_commands.cpp:251 generateArm, :269 list). Offline benchmark report: bench::runBenchmark → comparative_benchmark.cpp:873 is called only by the test program tests/tools/compare_tool.cpp:109 (built by tests/evaluation/CMakeLists.txt:19) | lab arm yes; benchmark report **not reached** | ETP.benchmark; benchmark.comparative_report / _reduced (tier_gate) | Passed | `engine_swaps` in cell / arm result | ETP.benchmark | **not reached**: the benchmark's cell writer has no product caller |
| FR-009 | song generator report src/generators/song.cpp:1086, :1165-1167, read by every compile route above | yes | ETP.song_report | Passed | report `engines` per track | ETP.song_report | - |
| FR-010 | engine_swap.cpp:55 (no list when empty) | yes | ETP.tools_plain, ETP.one_section, auto `none` | Passed | - | - | partial: tests show the list is absent and revisions are those of before, but no whole-answer byte comparison with the program of before (open T022) |
| FR-011 | no ranking code changed; best-of-n order studio_auto.cpp:457 | yes | ETP.one_section (revision of the swapped song pinned to 9ad061f557's), auto `one`/`none` | Passed | - | - | - |
| FR-012 | song.cpp:993, :1334 saved text keeps the asked engine | yes | ETP.song_report, ETP.one_section | Passed | - | - | - |
| FR-013 | core files include no Qt/network | n/a (build rule) | governance.qt_free_core, build.qt_free_core_guard | Passed | - | - | - |
| FR-014 | engine_swap.cpp:49-52; tool_support.h:265; studio_auto.cpp:482-485 (number only after best-of-n); evolution_tools.cpp:594-597 (only when carriedOut) | yes | ETP.tools_plain, ETP.search_tool, auto `wide`/`other` | Passed | schema "0: every asked engine played; absent: not looked for" (tool_support.h:273) | ETP.tools_plain (field present in schema; text itself not asserted) | - |
| FR-015 | campaign.cpp:225, comparative_benchmark.cpp:873, lab_commands.cpp:269, staged_campaign.cpp:229 use the list alone | campaign, lab arm yes; staged campaign has no product caller (runStagedCampaign only in src/evolution) | ETP.evolution, ETP.benchmark | Passed | - | - | - (a MUST NOT; an unreached writer cannot break it) |
| FR-016 | all routes read mgl::engineSwaps or the song report through the one conversion | yes | ETP.one_section (check.cpp:224 same words on every route), ETP.locked_track | Passed | - | - | - |
| FR-017 | docs/guides/engines.md:143-181 "Engine limits" | n/a (process: documentation) | - | - | "0 means that every asked engine played, and no number means that nobody looked" (engines.md:158) | none | - |
| SC-001 | as FR-003, FR-005..FR-009 | yes except benchmark report | as above | Passed | - | - | partial: offline benchmark report not reached from a product entry (as FR-008) |
| SC-002 | as FR-010 | yes | ETP.tools_plain, ETP.one_section | Passed | - | - | partial: no whole-answer byte comparison (T022) |
| SC-003 | as FR-005, FR-006 | yes | auto `narrow` (3 of 3 versions), ETP.search_tool | Passed | - | - | - |
| SC-004 | as FR-011 | yes | ETP.one_section (swapped song's revision equals that of the build before) | Passed | - | - | - |
| SC-005 | as FR-014 | yes | auto `other`, ETP.search_tool | Passed | - | - | partial: a refused edit in evolve.search giving no number (evolution_tools.cpp:594 `carriedOut`) is not tested (open T032) |

## Gaps
1. FR-004: a kept review round of song.compose_draft that changes a swap is not shown through the tool; open T038 (full_song_workflow.cpp:765-770).
2. FR-008: the offline benchmark report (bench::runBenchmark, src/evolution/comparative_benchmark.cpp:873) is reached only from the test program tests/tools/compare_tool.cpp:109; no CLI/MCP/studio entry runs it. New task T041.
3. FR-010: no byte-for-byte comparison of whole answers with the program of before; only absence of the list and pinned revisions (open T022).
4. SC-002: as gap 3 (open T022).
5. SC-005: evolve.search with a refused gene edit giving no `engine_swap_count` is untested (evolution_tools.cpp:594; open T032).
No gap is flagged money, privacy, lost-work or wrong-notes: notes and hashes are unchanged (SC-004 Passed); the gaps are about wording of reports.
