# Research: MG-1210

## R1 MCP stdio subset
- Decision: newline-delimited JSON-RPC 2.0 on stdin/stdout; methods initialize, notifications/initialized (ignored),
  ping, tools/list, tools/call; anything else -32601. Protocol versions 2025-06-18, 2025-03-26, 2024-11-05 echoed when
  requested, else 2025-06-18. tools/call result `{"content":[{"type":"text","text":...}],"isError":bool}`.
- Rationale: the MCP specification's stdio transport and tools capability; already served by `midigenesis_mcp`
  (src/mcp), whose framing this mirrors without linking its registry.
- Alternatives: reuse midigenesis_mcp itself (it serves the whole registry, not a cell's subset, and runs in-process tool
  handlers the parent must own); HTTP transport (network; refused).

## R2 Pipe transport
- Decision: QLocalSocket (named pipe on Windows, Unix socket on Linux/macOS), name `mgcell-<random hex>`, line framing.
- Rationale: local-only on all three platforms, no TCP port, already in Qt Network which mg_real_validation links.
- Alternatives: stdin/stdout of the parent (taken by the CLI); TCP loopback (a port other programs can reach).

## R3 Where the code lives
- Decision: tests/tools/cli_bridge with library mg_cli_bridge (Qt Core + Network + mg_core), never in mg_core.
- Rationale: the bridge is part of the paid-run client (mg_real_run lives in tests/tools); group C links the library.

## R4 Byte-identical definitions
- Decision: the parent sends each tool as `{"name","description","inputSchema"}` with the schema as a JSON value; the
  bridge stores the received objects and re-serializes them with the same canonical writer (`mg::Json::dump`, sorted
  keys), so the bytes equal the parent's canonical dump.
