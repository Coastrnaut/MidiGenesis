# Research: MG-182 MCP protocol research

All pages retrieved 2026-11-30 from the development machine (not from the product). Facts are paraphrased; identifiers, field
names and codes are quoted exactly.

## Sources verified

| Ref | URL | Accessed | Facts relied on |
|---|---|---|---|
| P1 | https://modelcontextprotocol.io/specification/latest | 2026-11-30 | "latest" resolves to revision `2026-07-28`; schema source of truth `schema/2026-07-28/schema.ts`; JSON-RPC 2.0 messages; stateless requests with per-request capability negotiation. |
| P2 | https://modelcontextprotocol.io/specification/2026-07-28/basic/lifecycle (served as "Versioning and Compatibility") | 2026-11-30 | No negotiation handshake in modern revisions; every request declares its version in `_meta`; unsupported version → error `-32022` "Unsupported protocol version" with `data.supported` (array) and `data.requested`; servers MUST implement `server/discover`; terminology Modern (2026-07-28 and later) / Legacy (`initialize` handshake, 2025-11-25 and earlier) / Dual-era; a dual-era server selects legacy semantics when the client opens with `initialize` (scoped to the stdio process) and serves modern `_meta` requests statelessly; official compatibility matrix (9 client/server era combinations). |
| P3 | https://modelcontextprotocol.io/specification/2026-07-28/basic/index | 2026-11-30 | Request id string or integer, MUST NOT be null; notifications have no id and receive no response; result MUST include `resultType` (`"complete"`; absent treated as complete for earlier versions); error codes: JSON-RPC `-32700`, `-32600`..`-32603`; `-32000..-32019` legacy (SHOULD NOT be used); `-32020..-32099` MCP-reserved: `-32020` HeaderMismatch, `-32021` MissingRequiredClientCapability, `-32022` UnsupportedProtocolVersion; `-32002` and `-32042` MUST NOT be emitted; required `_meta` keys `io.modelcontextprotocol/protocolVersion` (string) and `io.modelcontextprotocol/clientCapabilities` (object), optional `io.modelcontextprotocol/clientInfo`, `io.modelcontextprotocol/logLevel`; missing required field → `-32602`; servers SHOULD add `_meta["io.modelcontextprotocol/serverInfo"]` to results; JSON Schema default dialect 2020-12; never auto-dereference network `$ref`; bound composition keywords. |
| P4 | https://modelcontextprotocol.io/specification/2026-07-28/server/discover | 2026-11-30 | `server/discover` takes only `_meta`; `DiscoverResult`: `supportedVersions`, `capabilities`, `_meta["io.modelcontextprotocol/serverInfo"]` (SHOULD), optional `instructions`; caching fields (`ttlMs`, `cacheScope`) shown in example. |
| P5 | https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/stdio | 2026-11-30 | Newline-delimited single JSON-RPC messages, no embedded newlines; server MUST NOT write anything but valid MCP messages to stdout; MAY log UTF-8 to stderr; server MUST NOT write requests to stdout; servers SHOULD exit promptly on stdin EOF; dual-era clients probe with `server/discover` and fall back to `initialize` on any non-modern error (not keyed to one code). |
| P6 | https://modelcontextprotocol.io/specification/2026-07-28/server/tools | 2026-11-30 | `tools` capability; `tools/list` (cursor/nextCursor, deterministic order, MUST NOT vary per connection); Tool fields `name`, optional `title`, optional `description` (required in 2025-11-25), `inputSchema` (MUST be a JSON Schema object, not null; no-parameter recommendation `{"type":"object","additionalProperties":false}`), optional `outputSchema`, `annotations`, `icons`; names SHOULD be 1..128 chars of `[A-Za-z0-9_.-]`, case-sensitive, unique per server; `tools/call` params `name`, `arguments`; result `content`, optional `structuredContent` (MUST conform to `outputSchema`; SHOULD also be serialized in a text block), `isError`; unknown tool / malformed request → JSON-RPC error (example `-32602` "Unknown tool: …"); input validation and business errors → result with `isError: true`; stateful tools use explicit opaque handles with sufficient entropy and bounded lifetime; servers MUST validate inputs, rate limit and sanitize outputs. |
| P7 | https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle | 2026-11-30 | Legacy `initialize` params `protocolVersion`, `capabilities`, `clientInfo`; result `protocolVersion`, `capabilities`, `serverInfo`, optional `instructions`; client then sends `notifications/initialized`; only pings before initialization; negotiation: same version if supported, else another supported (SHOULD be latest); stdio shutdown by closing stdin. |
| P8 | https://modelcontextprotocol.io/specification/2025-11-25/server/tools | 2026-11-30 | Same tool shapes without `resultType`; `description` listed as a field (not marked optional); `structuredContent` is a JSON object; `execution.taskSupport` optional. |
| P9 | https://code.claude.com/docs/en/mcp | 2026-11-30 | `claude mcp add [options] <name> -- <command> [args...]`, `--transport stdio`, `--env KEY=value`, `--scope local|project|user`; project scope stored in `.mcp.json` (`mcpServers` → `command`, `args`, `env`); `MCP_TIMEOUT` startup timeout; output warning at 10,000 tokens, default limit `MAX_MCP_OUTPUT_TOKENS` 25,000 tokens, text results > 50,000 characters saved to a file; v1 client runtime on MCP TypeScript SDK 1.x, v2 runtime on SDK 2.0 adds revision 2026-07-28 and uses it with servers that support it, otherwise connects as v1; `MCP_SDK_GENERATION` selects the runtime; stdio servers slower than 3 s to start may lack the Protocol row. |
| P10 | https://modelcontextprotocol.io/docs/develop/connect-local-servers | 2026-11-30 | Claude Desktop config `%APPDATA%\Claude\claude_desktop_config.json` (Windows), `mcpServers` → `command`, `args`, `env`; restart required; logs in `%APPDATA%\Claude\logs`: `mcp.log` and `mcp-server-SERVERNAME.log` (server stderr). |
| S077 | https://www.jsonrpc.org/specification (register entry, accessed 2026-11-30 by MG-140) | 2026-11-30 | `jsonrpc` MUST be `"2.0"`; notifications; standard codes. |

## Decisions

### D1 Revisions
- **Decision**: dual-era server; supported list `["2026-07-28", "2025-11-25"]` (newest first) in `mg::mcp::kSupportedRevisions`.
- **Rationale**: P2's matrix: a dual-era server works with modern, dual-era and legacy clients; P9 states Claude Code's v1
  runtime (legacy revisions) is still in use alongside v2 (2026-07-28). Claude Desktop's revision is not documented (P10), so
  legacy support is needed for it.
- **Alternatives**: modern-only (fails with legacy clients — P2 row "Legacy/Modern: Fails"); legacy-only (works with dual-era
  clients only through fallback, misses the current revision); also serving 2025-06-18/2025-03-26/2024-11-05 (not verified in
  this research; negotiation offers 2025-11-25 instead — reversible).

### D2 Transport
- **Decision**: stdio only, newline-delimited UTF-8 JSON-RPC, one message per line, stdout reserved for protocol messages,
  diagnostics to stderr; no listener, socket, HTTP, SSE or WebSocket.
- **Rationale**: P5; S076 (local servers should prefer stdio); ADR 0005 (no listening socket); threat_check surface policy.

### D3 Error codes
- **Decision**: `-32700` parse error, `-32600` invalid request (incl. batches, null id, wrong `jsonrpc`), `-32601` method
  not found, `-32602` invalid params (incl. missing modern metadata, unknown tool), `-32603` internal error, `-32022`
  unsupported protocol version. Nothing else.
- **Rationale**: P3 restrictions. `-32021` is not needed because no tool requires a client capability.

### D4 Version selection
- **Modern**: a request whose `params._meta` holds `io.modelcontextprotocol/protocolVersion` is modern. If the value is not a
  supported modern revision → `-32022` with `data.supported` (full list) and `data.requested` (string clipped to 64 bytes, or
  null). `2025-11-25` given as per-request `_meta` is unsupported for modern semantics (legacy revisions require `initialize`),
  so it also yields `-32022`. Missing or non-object `io.modelcontextprotocol/clientCapabilities` → `-32602`.
- **Legacy**: `initialize` with `params.protocolVersion` = `2025-11-25` → `2025-11-25`; any other string (older, newer, unknown)
  → `2025-11-25` (newest supported legacy revision, P7). Non-string or missing → `-32602`.
- **Neither**: before a legacy `initialize`, a request (other than `ping`) without modern metadata → `-32602` with
  `data.supported`.

### D5 Batching
- **Decision**: JSON arrays are refused with `-32600` (id null). Neither pinned revision defines batches (P3/P5 single message per
  line).

### D6 Evidence for "tested"
- Fixture `tests/fixtures/mcp/version_cases.json` holds client message shapes adapted from the official examples (P2, P3, P4,
  P7) with the expected decision; `test_mcp_protocol` and `core.mcp_standalone` run every case. MG-184 adds end-to-end stdio
  fixtures and upgrades matrix rows accordingly.

### D7 Claude Desktop / Claude Code integration
- Documented recipe only (P9, P10). Not run against the real applications here; matrix rows say so.

## Published record

The user-facing record, compatibility matrix and Claude Desktop/Code recipe are in [docs/mcp/protocol.md](../../docs/mcp/protocol.md).

## Limitations

- Web pages are living documents; the record is valid as of the access date. Update procedure: re-fetch P1..P10, compare, adjust
  the constant, fixtures and matrix together.
- The Claude Desktop documentation does not state which MCP revision Desktop speaks; compatibility with Desktop is expected via
  the legacy path but untested here.
