# Contract: tool argument and budget failure codes (MG-1954)

| Situation | Route | Code | Kind |
|-----------|-------|------|------|
| tool arguments do not parse, stop = output limit or context window | compatible, streamed | `tool.arguments_truncated` | LimitExceeded |
| tool arguments do not parse, any other stop | compatible | `response.malformed` (unchanged) | MalformedResponse |
| tool arguments do not parse, any other stop | streamed | `stream.malformed` (unchanged) | MalformedResponse |
| loop: reply at output limit / context window with tool calls | loop | `tool.arguments_truncated` | LimitExceeded |
| loop: reply at output limit / context window without tool calls | loop | `tool.truncated` (unchanged) | MalformedResponse |
| loop: budget set and used up before a send | loop | `tool.budget_exhausted` | LimitExceeded |

Record classes: `tool.arguments_truncated` -> "truncated" (full-song records) and the role truncated fallback.
No MCP tool, CLI command or schema literal changes. No automatic resend for either new code.
