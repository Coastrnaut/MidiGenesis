# Convergence: MG-4114 a damage message names the version and its date

Run 2026-12-23, second reading, on fix/history-damage at 139e58ac9d. Logs in C:/GIT/MidiGenesis-tmp/spec6-logs/history-damage/: hd-r2-ids.log and hd-r2-ids-restore.log (27 of 27 before and after the planted rounds), hd-plantC..F.log with their .summary files (planted faults, each reverted, then a clean rebuild b-hd-restore.log), hd-r2-areas.log (touched areas). The earlier run of the touched areas, hd-areas.log, was 1,105 passed, 1 skipped (fullsong.fsc_qualify_local), 1 failed under load (gui.zoom_frame_budget, passes alone in hd-zoom.log). Tests are backlog.mg_4114.* unless named.

| Item | Where it is met | Test | Gap |
|---|---|---|---|
| FR-001 words beside the hash: command line | src/workspace/damage_context.cpp:112-119 withDamageContext; src/cli_ws/ws_cli.cpp:178 nameDamageLines, :585 (validate), :1020 (guard), :1077 (health), :2497 (command), :1269 and :1819 (candidate, album set the folder) | ac01_command_line, ac03_codes_and_exits, fr001_command_route | none (album records are events, so no album command reads a stored object that can be damaged) |
| FR-001 studio window | src/gui/document.cpp:817 | ac01_studio_window; test_damage_names_version (opened or opened read-only) | none |
| FR-001 MCP | src/mcp/tools/song_workspace_tools.cpp:44 named() on every refusal | ac01_mcp (the real midigenesis_ws_mcp --workspace) | none |
| FR-002 newest and count; none uses it | damage_context.cpp DamageIndex; a missing version makes the list incomplete (:69) | ac02_newest_and_count, core.damage_context (incl. T017, hd-t017.log) | none |
| FR-003 codes, exits, keys, earlier text unchanged | words appended after "; " | ac03_codes_and_exits; core.damage_context ("the existing text first") | none |
| FR-004 only numbers, ids, dates, names, part names | | core.damage_context (no note or score text) | none |
| FR-005 nothing written | | core.damage_context (sequence and events unchanged) | none |
| US1/AC1 validate keeps code and hash, adds words | as FR-001 | ac01_command_line | none |
| US1/AC2 studio window | as FR-001 | ac01_studio_window | none |
| US1/AC3 MCP and studio command | as FR-001 | ac01_mcp, ac01_studio_command, fr001_command_route | none |
| US2/AC1 3 versions: newest and count | as FR-002 | ac02; the planted song of the command-line, window and MCP tests has 3 versions ("3 versions use it") | none |
| US2/AC2 no version uses it | as FR-002 | core.damage_context | none |
| SC-001 3 of 3 places | | ac01_command_line, ac01_studio_window, ac01_mcp | none |
| SC-002 newest and count 3 in 3 places | | as SC-001 (words with "3 versions use it") | none |
| SC-003 0 codes or exits changed | | ac03_codes_and_exits | none |
| SC-004 each scenario fails on hash only | | planted-4114-hash-only (hd-plantE.log, every 4114 test), planted-4114-mcp-hash-only and planted-4114-command-hash-only (hd-plantC.log), planted-4114-missing-version-skipped (hd-plantF.log) | none |

## 2026-12-24, first look by the group-2 builder (the converge that counts is the lead's named reader, 5b)

Commit: the group-2 branch after 79590acdb1. Current lines (the table above names older ones): withDamageContext
src/workspace/damage_context.cpp:112 and :119, nameDamageLines :124; command line src/cli_ws/ws_cli.cpp:178 (the helper that
calls withDamageContext), :630 (validate), :1118 (the write guard), :1169 (health), :2713 (studio command); studio window
src/gui/document.cpp:1163 and :1773; MCP tools src/mcp/tools/song_workspace_tools.cpp:47; the MCP server's own refusals
(T019) src/cli_ws/mcp_main.cpp:288-291 damageText, used at the start (:301-304) and before each request (refusalNow).

Run: the eight backlog.mg_4114.* tests passed (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log).
Plants (spec-handover/MG-4114-plants-run-2026-12-24/):
- planted-4114-mcp-hash-only.patch (the tool reply keeps only the hash): NOT red any more. Since the merge with MG-4036/MG-4303
  the server refuses a damaged song before any tool runs, and with --send-rights-confirmed the client is told nothing about the
  damaged version, so song_workspace_tools.cpp:47 is not reached by any 4114 test on the MCP path. A gap to judge: the line
  is either dead on this path or needs a test that reaches it.
- planted-4114-g2-server-hash-only.patch (the server's damageText keeps only the hash): backlog.mg_4114.ac01_mcp red, the
  other seven green.
