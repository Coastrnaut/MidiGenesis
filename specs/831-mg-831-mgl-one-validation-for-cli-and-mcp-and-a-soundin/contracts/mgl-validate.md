# Contract: one MGL validation (MG-831)

## CLI `midigenesis mgl validate PLAN [--lint [--json]]`
Unchanged surface. Diagnostics = `mgl::checkPlan(text)` (load + generator-free compile stages), printed to stderr as
`PLAN: <formatDiagnostic>`. Exit 0 when no error, 4 when the plan does not load (parse/lex/schema), 5 for validation errors.

## MCP tool `mgl.validate` (midigenesis_mcp, midigenesis_ws_mcp)
Input unchanged (`source`, 1..262144 characters). Output `{ok, diagnostics[]}`; each diagnostic
`{severity, code, message, path, line, column, hint?}`; same list, order and bound as the CLI. `ok` is false exactly when the
CLI exits non-zero on the same text. Empty sources and sources over the bound return `isError: true`
(`mcp.tool.invalid_arguments`); not-valid-UTF-8 sources are refused or answered `ok: false`; never `ok: true`. `mgl.format` diagnostics gain the same optional `hint`.

## Diagnostic `mgl.compile.pickup_empty` (warning)
Emitted by compile, preview/validate (CLI, MCP, studio) when `PICKUP` is set and no `PATCH ... { NOTE ... AT BAR 0 ... }`
exists. Message names the pickup; hint shows `PATCH TRACK <name> BAR 0 { NOTE <pitch> AT BAR 0 BEAT <b> LENGTH <d> }`.
Never changes exit codes or `ok`.
