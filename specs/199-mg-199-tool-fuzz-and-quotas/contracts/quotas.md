# Contract: tool quotas and typed errors (MG-199)

Order of checks in `tools/call` (after envelope/version handling): unknown tool (-32602) -> permission (MG-196) ->
argument size (`mcp.quota.arguments_too_large`) -> server bucket and session bucket/total (`mcp.quota.rate_limited`,
`mcp.quota.session_exhausted`) -> registry: argument validation (`mcp.tool.invalid_arguments`), handler (`mcp.tool.internal_error`
on exception), budget (`mcp.tool.timeout`), output contract (`mcp.tool.bad_output`).

Refusal text examples:

- `mcp.quota.rate_limited: too many tool calls for this session (burst 60, 240 per minute); retry after 250 ms. Nothing was run.`
- `mcp.quota.session_exhausted: this session used its 5000 tool calls; close it and open a new session. Nothing was run.`
- `mcp.quota.arguments_too_large: arguments are 600012 bytes; the limit is 524288. Nothing was run.`

Tool `workspace.quota` (read only, capability `workspace.session`): input `{session_id?}`; output per data-model.md.

Every tool error result text matches `^mcp\.[a-z_]+(\.[a-z_]+)+: `.
