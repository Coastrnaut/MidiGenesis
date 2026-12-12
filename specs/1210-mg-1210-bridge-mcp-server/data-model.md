# Data model: MG-1210

- **Cell tool set**: ordered list of `{name, description, inputSchema}`; fixed for the bridge's life; names unique.
- **Pipe messages** (see contracts/pipe-protocol.md): list request/answer, call request/answer, refusal notice.
- **Call id**: `mcp-<n>`, n from 1 in arrival order; unique per bridge.
- **Bridge state**: Starting (no list) → Serving (list received) → Ended (pipe closed, bound exceeded or stdin closed).
