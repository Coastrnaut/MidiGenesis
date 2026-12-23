# Contract: answers of tool calls after a stored change

"Storing tool" means a tool that declares `candidate_write` or `project_mutation` in its `io.midigenesis/sideEffect`. The specification lists
all of them.

## At the time limit

| Tool | Time is over | Answer |
|------|--------------|--------|
| reads or exports | when it finishes | `mcp.tool.timeout: tool exceeded its time budget; retry with a smaller request` (as before) |
| reads or exports | before it starts | it runs all the same; then the same answer as when it finishes late |
| storing | before it starts | `mcp.tool.timeout: the time limit was over before NAME started; nothing was stored` |
| storing | when it finishes with a result | the tool's own result |
| storing | when it finishes with a refusal | the tool's own refusal |

`evolve.search` at the time limit:

- at least one version accepted: its result with `report.stop_reason` "deadline" and every stored candidate in `stored`;
- none accepted: `mcp.tool.timeout: the time limit ended the search before a version was accepted; nothing was stored; retry with a smaller search`.

## When the answer of a storing tool is lost

| What happened | Refusal |
|---------------|---------|
| the answer is larger than 256 KiB | `mcp.inspect.too_large: the result exceeds 256 KiB and was left out` + STORED |
| the answer does not fit its description | `mcp.tool.bad_output: tool output failed its output schema` + STORED, then one line for each problem, as before |
| an unexpected error | `mcp.tool.internal_error: internal tool error` + STORED |
| the tool refuses by itself, and something it stored is still there (also a merge that was stored but could not be read back) | the tool's own words + STORED |
| `chart.patch` answers with the verdict "refused" although the patch was kept | its result, with STORED behind the message of its last reason |
| the tool refuses by itself and stored nothing | the tool's own words, as before |
| the tool refuses by itself, and the server can no longer read what is stored | the tool's own words + the last form of STORED |

STORED is one of these:

- `; stored during this call: ITEM, ITEM; do not send the call again`
- `; no longer there: ITEM; do not send the call again` for a tool that removes; both parts when both happened
- `; nothing was stored`
- `; it is not known whether something was stored: look before you send the call again`

ITEM is one of these: `candidate ID`, `kept candidate ID` (a patch kept by `chart.patch`), `proposal ID of song ID`, `open project ID`, `session ID`,
`song ID at version REVISION (revision token TOKEN)`, `branch NAME at version REVISION (revision token TOKEN)`. A closed session is one item, without its content. After 20 items comes `and N more`.

The same refusals of a tool that only reads or exports stay as they were.
