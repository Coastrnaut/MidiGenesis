# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look, clean; all
11 tasks were ticked from earlier gate logs; on 2026-12-24 backlog.r8_096.ac01, ac02 and the mcp.stdio_* / mcp.end_to_end
tests passed again (C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log).

Entry points: `midigenesis mgl validate PLAN --json` (src/cli/mgl_cli.cpp:1417 runMglCommand, :1484 cmdValidate, :432
validateDiagnosticsJson, :205-222 the MCP shape and the 100 cap) and the MCP tools `mgl.validate`
(src/mcp/tools/mgl_tools.cpp:717; cap :53, :99), `score.sections`, `score.notes`, `score.harmony`
(src/mcp/tools/inspection_tools.cpp:547, :570, :583), served by `midigenesis_mcp`.

| Item | Code | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 every diagnostic with severity, code, message, path, line, column (hint, fixes when present) | mgl_cli.cpp:205-222 | backlog.r8_096.ac01 (tier_gate): runs the `midigenesis` binary and compares with MCP for every corpus source |
| FR-001a only validate --json changes | mgl_cli.cpp:427-432 (the `--lint` branch untouched) | cli.mgl_lint cases (tier_gate) |
| FR-002 command-line list capped at 100 | mgl_cli.cpp:207 | backlog.r8_096.ac01 |
| FR-003 stderr, exit codes, other commands unchanged | mgl_cli.cpp:426 printDiagnostics as before | existing cli.mgl_* tests |
| FR-004 MCP result, schema and goldens unchanged | mgl_tools.cpp untouched | governance.r6_mcp_interop_structural; mcp.tool_catalog_current |
| FR-005 ac01 compares every corpus source | tests/mcp/CMakeLists.txt:243-245 | backlog.r8_096.ac01 |
| FR-006 ac02 pages score.notes, score.harmony, score.sections | tests/mcp/CMakeLists.txt:246-247 | backlog.r8_096.ac02 (tier_gate) |
| FR-007 nothing added; offline | | mcp.tool_catalog_current |
| SC-001 0 sources differ | | backlog.r8_096.ac01 |
| SC-002 0 repeated, 0 missing items | | backlog.r8_096.ac02 |
| SC-003 planted faults reported | inside the check (planted shape and paging faults) | backlog.r8_096.ac01, ac02 |
| SC-004 0 MCP goldens change | | governance.r6_mcp_interop_structural |

Acceptance (research template):

```
PATH   command: midigenesis mgl validate PLAN.mgl --json ; MCP tool: mgl.validate {source}
INPUT  every source of tests/r6/mgl_parity/corpus and examples/ (61 sources)
SEES   the same {ok, diagnostics[]} object from both
STORED nothing
KILL   n/a (nothing stored or paid)
NOT    the planted shape (a missing path/line field) is reported as a difference
TEST   backlog.r8_096.ac01 (gate tier) runs the midigenesis binary; the MCP side is the tool registry in process, not the
       midigenesis_mcp server (half of the path; the stdio server is covered by mcp.stdio_* and mcp.end_to_end)
```
