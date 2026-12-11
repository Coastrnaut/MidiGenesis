# Contract: bridge host (MG-1211)

Pipe messages as in specs/1210-mg-1210-bridge-mcp-server/contracts/pipe-protocol.md.

| Input | Host behaviour | Answer |
|---|---|---|
| list | cell tools in order | ok, tools |
| call, known tool, valid input | journal savedToolResult / beforeTool / handler / afterTool; clip or bound | ok, content, isError |
| call, invalid input (count ≤ limit) | event "invalid input: <path>: <msg>" | ok, content "Error: <note>. Call the tool again with input that matches its schema.", isError true |
| call, invalid input (count > limit) | stop `tool.invalid_input` | ok:false bridge.stopped |
| call, unknown name | stop `tool.unknown` (should not happen: the bridge refuses first) | ok:false bridge.stopped |
| call number > cap | stop `tool.too_many_calls` | ok:false bridge.stopped |
| refused | event "unknown tool refused"; stop `tool.unknown` | ok |
| anything after a stop | none | ok:false bridge.stopped |
| malformed | none | ok:false bridge.protocol |
