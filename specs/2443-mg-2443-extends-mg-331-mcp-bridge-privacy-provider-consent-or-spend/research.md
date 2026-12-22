# Research: MG-2443

- Decision: in-memory song store reopened with `WorkspaceService::open`. Rationale: the consent anchor is a view
  preference kept by the store; reopening from the same store is the step where a lost or rewritten anchor would show, and
  it needs no files. Alternative: a SQLite project directory (rejected: the Qt-free MCP path already uses the memory store
  in mcp.r6_promote_merge, and the anchor is stored the same way).
- Decision: explicit `ConsentStoreFile` path in a fresh temp folder. Rationale: never touch the per-user store.
- Decision: read with `allowImport=false`. Rationale: the read itself must not write.
- Cited, not rebuilt: ledger AC-2/AC-3 by `mcp.r6_promote_merge` (tests/core_standalone/r6_mcp_promote_merge_check.cpp)
  and `cli.r6_ws_promote_merge`.
