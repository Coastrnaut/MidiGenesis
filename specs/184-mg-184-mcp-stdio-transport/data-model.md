# Data model: MG-184

- **ServerOptions**: `toolBudget` (default 10000 ms), `logLevel` (Error | Warning | Info | Debug; default Warning in-process,
  Info in the executable), `log` sink, `workspace` (MG-185, may be null).
- **McpServer state**: `legacyRevision` (unset until a successful `initialize`; then `2025-11-25`), `legacyReady` (after
  `notifications/initialized`), `handled` request counter. Modern requests never change state.
- **Response line**: one JSON object `{"jsonrpc":"2.0","id":…,"result"|"error":…}`, canonical compact JSON, no newline.
- **tools/call result**: `content` = `[{"type":"text","text":…}]`, `structuredContent` (success only), `isError`; modern adds
  `resultType` and `_meta` serverInfo.
- **Interop fixture**: `<name>.in.jsonl` (client lines), `<name>.expected.jsonl` (golden stdout, `@VERSION@` placeholder),
  expected response count, minimum stderr lines.
