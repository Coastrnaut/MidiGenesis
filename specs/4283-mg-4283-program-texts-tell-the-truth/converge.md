# Analysis and convergence: MG-4283 (2026-12-23)

**Analyze**: 18 of 18 FR and 3 of 3 SC have a task; no conflict with the constitution. One low finding: SC-003 (no byte and no exit code changes)
rests on the old checks of `cli.chart_sound_programs` and `cli.exit_codes`. FR-009 to FR-018 came later; they were added to all files.

**Converge**: the state of the code, read (line numbers as on 4c41c8219a, before the merge of acc3e44409). Nothing was compiled. Three command tests were run once against an older program and fail as they must
(logs `red-4283-*.log` in `C:/GIT/MidiGenesis-tmp/mg4284-logs/`).

| Item | Where | Test |
|------|-------|------|
| FR-001 | `src/cli/main.cpp:231` | `cli.exit_codes` |
| FR-002 | `src/cli_ws/ws_cli.cpp:177` to :179, :213 | `cli.mg4283.ws_help` |
| FR-003 | `src/cli_ws/mcp_main.cpp:46` to :52 | `cli.mg4283.ws_help` (list of the running server) |
| FR-004 | `src/ai/provider/resilience.cpp:123` | `test_resilience` |
| FR-005 | `src/gui/mainwindow.cpp:2949` | `test_transcripts_message` |
| FR-006 | `src/mcp/tools/edit_tools.cpp:24` | `mcp.mg4283.approval_sentence` |
| FR-007 | `src/mgl/chart_reader.cpp:814`, `src/mgl/chart_expand.cpp:112` | `cli.chart_sound_programs` |
| FR-008 | `src/mcp/tools/role_tools.cpp:228` keeps two old texts for the studio's roles; pinned copies in [research.md](research.md) R4 | `mcp.mg4283.role_texts`; `mcp.stdio_modern`, `mcp.stdio_resources` (old) |
| FR-009 | `src/cli/mgl_cli.cpp:80`, `docs/mgl/README.md:135` | `cli.exit_codes`, `backlog.cap_0262.ac02_mgl_usage_equals_readme` |
| FR-010 | `src/workspace/archive_import.cpp:128`, `archive_container.cpp:462`, :507 | `core.workspace_archive_import_standalone`, all three lines |
| FR-011 | `src/mcp/workspace.cpp:36`, used at three places | `mcp.mg4283.full_storage` |
| FR-012 | `src/mcp/tools/song_workspace_tools.cpp:415`, :428; `src/cli_ws/mcp_main.cpp:49` | `mcp.mg4283.ai_texts`; `cli.mg4283.ws_help` |
| FR-013 | `song_workspace_tools.cpp:345`, `export_tools.cpp:315`, `edit_tools.cpp:258`, `workspace_tools.cpp:315`, :322, `mgl_tools.cpp:1159`, `memory_tools.cpp:45` (all in `src/mcp/tools/`) | `mcp.mg4283.ai_texts`; longest description 735 bytes |
| FR-014 | `src/mcp/protocol/server.cpp:47`, used at :263 and :272 | `mcp.mg4283.ai_texts`; `mcp.stdio_modern`, `mcp.stdio_legacy`, `mcp.stdio_resources` |
| FR-015 | `src/mcp/protocol/server.cpp:322` | `mcp.mg4283.ai_texts` |
| FR-016 | `src/ai/factory/factory_run.cpp:221`, used at :226 and :235 | `core.factory_run`, `cli.factory_cli_route` |
| FR-017 | `src/cli/factory_batch_cli.cpp:51` | `cli.mg4283.ws_help` |
| FR-018 | texts only | the old tests of the servers |
| SC-001 | as above | one check for each of the 22 texts |
| SC-002 | as FR-001 | `cli.exit_codes`, 5 names |
| SC-003 | texts only | the old checks named above; `mcp.mg4283.role_texts` for the requests to a model |
| Story 1, 1 to 4 | FR-001, FR-002, FR-003, FR-009 | as there |
| Story 2, 1 to 5 | FR-005, FR-006, FR-004, FR-010, FR-011 | as there |
| Story 3, 1 to 4 | FR-007 | `cli.chart_sound_programs` |
| Story 4, 1 to 5 | FR-012, FR-014, FR-013, FR-015 | as there |
| Story 5, 1 and 2 | FR-016, FR-017 | as there |

**Gap**: no build and no green run yet; `planted-4283-old-texts.patch` (all 22 old texts) applies but was not built. T001 to T039 stay open until a
log shows them. `tools.catalog.txt` and `census.golden.json` must be made anew after the build; until then `mcp.stdio_modern`, `mcp.stdio_legacy`,
`mcp.stdio_resources`, `cli.r6_toolsafety_audit` and `governance.r6_role_subset_census` fail on the nine changed descriptions. The sentence at the approval of a batch waits for the owner's yes.
