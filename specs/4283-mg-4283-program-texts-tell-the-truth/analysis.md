# Analysis and convergence: MG-4283 (2026-12-23)

**Analyze**: 11 of 11 FR and 3 of 3 SC have a task; no conflict with the constitution. One low finding: SC-003 (no byte and no exit code changes)
rests on the old checks of `cli.chart_sound_programs` and `cli.exit_codes`. FR-009 to FR-011 came later; they were added to all files.

**Converge**: the state of the code, read. Nothing was compiled. Three command tests were run once against an older program and fail as they must
(logs `red-4283-*.log` in `C:/GIT/MidiGenesis-tmp/mg4284-logs/`).

| Item | Where | Test |
|------|-------|------|
| FR-001 | `src/cli/main.cpp:231` | `cli.exit_codes` |
| FR-002 | `src/cli_ws/ws_cli.cpp:177` to :179, :213 | `cli.mg4283.ws_help` |
| FR-003 | `src/cli_ws/mcp_main.cpp:47` | `cli.mg4283.ws_help` (list of the running server) |
| FR-004 | `src/ai/provider/resilience.cpp:123` | `test_resilience` |
| FR-005 | `src/gui/mainwindow.cpp:2949` | `test_transcripts_message` |
| FR-006 | `src/mcp/tools/edit_tools.cpp:24` | `mcp.mg4283.approval_sentence` |
| FR-007 | `src/mgl/chart_reader.cpp:814`, `src/mgl/chart_expand.cpp:112` | `cli.chart_sound_programs` |
| FR-008 | no such text changed; pinned copies in [research.md](research.md) R4 | `mcp.stdio_modern`, `mcp.stdio_resources` (old) |
| FR-009 | `src/cli/mgl_cli.cpp:80`, `docs/mgl/README.md:135` | `cli.exit_codes`, `backlog.cap_0262.ac02_mgl_usage_equals_readme` |
| FR-010 | `src/workspace/archive_import.cpp:128`, `archive_container.cpp:462`, :507 | `core.workspace_archive_import_standalone`; the two lines in `archive_container.cpp` only read |
| FR-011 | `src/mcp/workspace.cpp:36`, used at :263, :369, :479 | `mcp.mg4283.full_storage` |
| SC-001 | as above | one check for each text |
| SC-002 | as FR-001 | `cli.exit_codes`, 5 names |
| SC-003 | texts only | the old checks named above |
| Story 1, 1 to 4 | FR-001, FR-002, FR-003, FR-009 | as there |
| Story 2, 1 to 5 | FR-005, FR-006, FR-004, FR-010, FR-011 | as there |
| Story 3, 1 to 4 | FR-007 | `cli.chart_sound_programs` |

**Gap**: no build and no green run yet; `planted-4283-old-texts.patch` applies but was not built. T001 to T023 stay open until a log shows them.
