old: tests/scripts/ws_cli_check.py assertions: 24 new: tests/scripts/ws_cli_check.cpp
guard: old=if(Python3_EXECUTABLE) new=if(Python3_EXECUTABLE) (registration left in its block; guard unchanged, T2)

Counting rule (research R6): one site per `check(` call, plus the implicit history parse on line 82 (a missing token
raised and exited 1 in the old test; the new program reports WSCLI-024). Subject: the real midigenesis_ws,
workspace_lock_holder (mg_qt_tests), the legacy midigenesis CLI and midigenesis_ws_mcp, driven as processes only.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 70 | "create on a non-ASCII path: exit <n> <err>" | create | WSCLI-001 | exact |
| 72 | "info on a non-ASCII path" | create | WSCLI-002 | exact |
| 75 | "export to a non-ASCII path: exit <n> <err>" | create | WSCLI-003 | exact |
| 80 | "create exit <n> <err>" | create | WSCLI-004 | exact |
| 82 | history `revisions[0].token` parse (raised on a missing token) | create | WSCLI-024 | equivalent |
| 86 | "lock holder did not start: <line>" | held | WSCLI-005 | exact |
| 90 | "info while held: exit <n> inUse <v>" | held | WSCLI-006 | exact |
| 91 | "holder description fields" | held | WSCLI-007 | exact |
| 94 | "write while held: exit <n>" (exit 7, ws.cli.in_use) | held | WSCLI-008 | exact |
| 96 | "read command while held" | held | WSCLI-009 | exact |
| 99 | "MCP host with propose grant while held: exit <n> <err>" | mcp | WSCLI-010 | exact |
| 107 | "write after release: exit <n>" | write | WSCLI-011 | exact |
| 111 | "noop commit refused (exit <n>)" | write | WSCLI-012 | exact |
| 115 | "export exit <n> <err>" | legacy | WSCLI-013 | exact |
| 117 | "legacy CLI reads the export: exit <n> <err>" | legacy | WSCLI-014 | exact |
| 119 | "legacy CLI version" | legacy | WSCLI-015 | exact |
| 129 | "MCP host exit <n> <err>" | mcp | WSCLI-016 | exact |
| 131 | "song tools listed: <names>" | mcp | WSCLI-017 | exact |
| 132 | "no approval tool listed" | mcp | WSCLI-018 | exact |
| 134 | "song.info answered: <reply>" | mcp | WSCLI-019 | exact |
| 137 | "song.propose refused for the missing grant: <reply>" | mcp | WSCLI-020 | exact |
| 141 | "MCP host with propose grant exit <n> <err>" | mcp | WSCLI-021 | exact |
| 143 | "propose not refused for the grant when granted: <reply>" | mcp | WSCLI-022 | exact |
| 145 | "lock released after the MCP host exits" | mcp | WSCLI-023 | exact |

Equivalent row: JSON parse failures that raised in the old test (empty or non-JSON output) fail the matching check in
the new program instead of ending the run; the verdict (exit 1, no OK line) is the same, and later checks still run and
print their FAIL lines. Planted faults that the cases reach through mg_tool_standin: create (no workspace written),
held (no holder line; a write while held answered with exit 0), write (the write after release refused; the no-op
commit accepted), legacy (exit 1; a wrong version line), mcp (exit 0 while held and no tools; exit 7).
