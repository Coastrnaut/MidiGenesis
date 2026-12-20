# Contract: plan size refusal (MG-1709)

Applies to `midigenesis mgl validate PLAN`, `midigenesis mgl format PLAN [--check | --out FILE] [--json]`, and the MCP
tools `mgl.validate` and `mgl.format` (argument `source`).

| Plan size (bytes) | Command line | MCP |
|---|---|---|
| <= 262144 | runs as before (no size refusal) | runs as before (no size refusal) |
| > 262144 | stderr `error: <message>`, nothing on stdout, no file written, exit 5 | tool error, text `mgl.plan_too_large: <message>` |

`<message>` = `the MGL plan is N bytes; the limit is 262144 bytes (256 KiB); shorten the plan or split it into sections`.

MCP input schema: `source` keeps `minLength` 1; its `maxLength` becomes 1048576 for these two tools (the schema rules'
bounded-string ceiling), and the descriptions name the 262144-byte limit. A request larger than one MCP message (1 MiB)
is refused by the transport before any tool runs (unchanged).
