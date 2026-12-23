# Contract: answers of tool calls at the time limit

"Storing tool" means a tool that declares `candidate_write` or `project_mutation` in its `io.midigenesis/sideEffect`.

| Tool | Time is over | Answer |
|------|--------------|--------|
| reads or exports | when it finishes | `mcp.tool.timeout: tool exceeded its time budget; retry with a smaller request` (as before) |
| storing | before it starts | `mcp.tool.timeout: the time limit was over before NAME started; nothing was stored` |
| storing | when it finishes with a result | the tool's own result |
| storing | when it finishes with a refusal | the tool's own refusal |

`evolve.search` at the time limit:

- at least one version accepted: its result with `report.stop_reason` "deadline" and every stored candidate in `stored`;
- none accepted: `mcp.tool.timeout: the time limit ended the search before a version was accepted; nothing was stored; retry with a smaller search`.
