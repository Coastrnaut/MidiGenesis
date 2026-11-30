# Data model: MG-182

- **Revision** — string `YYYY-MM-DD`; era Modern (`2026-07-28`) or Legacy (`2025-11-25`). Supported list ordered newest first,
  defined once (`mg::mcp::supportedRevisions()`), mirrored in `docs/mcp/protocol.md` line `Supported revisions:`.
- **ProtocolError** — `code` (one of -32700, -32600, -32601, -32602, -32603, -32022), `message` (ASCII, <= 200 bytes), optional
  `data` (JSON). For -32022: `data = {"supported": [...], "requested": <string clipped to 64 bytes | null>}`.
- **Message** — kind Request (id string|integer, method, params object|absent), Notification (method, no id), Response
  (id + result|error; never accepted from a client). Invalid envelope → ProtocolError with the request id when readable,
  else null.
- **VersionDecision** (modern) — `Modern{revision}` | `NoMeta` (no `_meta` protocol version present) | `Error{ProtocolError}`.
- **LegacyDecision** — `revision` (always `2025-11-25` when valid) | `Error{-32602}` when `protocolVersion` missing/non-string.
- **Compatibility row** — client, era/revision, expected outcome, evidence (CTest name or "documented only").
