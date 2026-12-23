# What every MCP tool gives, changes and claims

Group R80. Plan committed 2026-12-23, 05:33 EST, before the results. By reading only: no MidiGenesis program is run and no provider is asked.

## Plan

- Product: `main` at `c5a5429958`: `src/mcp/tools/`, `src/mcp/studio/`, `src/mcp/permissions.cpp`, `src/cli_ws/mcp_main.cpp`, `src/mcp/main.cpp`,
  `docs/mcp/README.md`, and the title and description of each tool.
- Read before: `false-success-mcp.md` (wrong "done" answers; not repeated) and `what-each-ai-route-sends.md` (row 12).
- One row for each tool: what it returns about the song or the computer, its size limit, and whether a cut is named.
- For each tool that stores something: what it stores, where, and what stands between the assistant and the person's song. Then the same in the description and the guide.
- Text from the song in an answer: is it marked as data? Is there a rule for the assistant? Which tools lack it?
- Repeats in song batches (`src/ai/factory/factory_run.cpp`): what is sent again, who agrees, and what is counted.
- What would prove a fault wrong: a filter, a limit, a question or a sentence on the way that this page does not name. So each fault is followed to the last function before the reply.
- Words used: **read** = seen in the code; **by name** = found by a search for the name only; **inferred** = concluded, not seen.
