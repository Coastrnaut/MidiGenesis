# Research: MG-183 Tool registry

Sources: MG-182 record `docs/mcp/protocol.md` (P3 base protocol JSON Schema usage, P6 tools page, both 2026-07-28, accessed
2026-11-30) and register entries S075/S076.

## D1 Name rule
- **Decision**: `^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)*$`, 1..64 chars, unique also case-insensitively.
- **Rationale**: P6 recommends 1..128 chars of `[A-Za-z0-9_.-]`, case-sensitive and unique; a stricter subset avoids
  confusable names (case, hyphen vs underscore) and still satisfies every recommendation.
- **Alternatives**: exactly P6 (allows `Mgl.Validate` vs `mgl.validate` confusion).

## D2 Schema subset and validator
- **Decision**: own bounded validator for a closed keyword subset (clarification list); unknown keywords refuse the schema.
- **Rationale**: P3 says implementations MUST validate per dialect and SHOULD bound composition keywords; refusing anything
  unsupported avoids silently permissive validation. No third-party JSON Schema library (constitution III, no new dependency).
- **Alternatives**: vendoring a JSON Schema library (dependency/licence review, larger attack surface); no validation (violates
  P6 "Servers MUST validate all tool inputs").

## D3 Errors
- **Decision**: argument violations → tool execution error (`isError: true`, `structuredContent.errors`), not a protocol error;
  unknown tool → `-32602` (handled by MG-184).
- **Rationale**: P6 error-handling section.

## D4 Annotations and side effects
- **Decision**: hints derived from the side-effect class; `openWorldHint` always false (no external world). Vendor `_meta` keys
  `io.midigenesis/sideEffect`, `io.midigenesis/capabilities`, `io.midigenesis/version`.
- **Rationale**: P6 annotations are advisory and untrusted by clients, so the server's own enforcement (MG-196 permissions)
  remains authoritative; P3 allows vendor-prefixed `_meta` keys (reverse-DNS label rule).

## D5 Pattern engine
- **Decision**: `std::regex` ECMAScript, compiled once at registration; pattern strings ≤ 256 bytes; patterns only apply to
  strings that already passed `maxLength` (input strings ≤ declared bound), limiting backtracking cost.
- **Alternatives**: no `pattern` support (opaque ids could not be constrained by schema).

## D6 Output validation
- **Decision**: handler output is validated against `outputSchema` (output schemas may omit length bounds); a violation becomes
  an error result `{errors:[...]}` with `isError: true` and is logged by the server (MG-184), never sent as structured content.
