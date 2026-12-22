# Research: MG-2961

## Decision 1: a separate code-execution predicate

- Decision: `containsCodeExecutionToken(text)` with the 15 words, same segment splitting as `containsForbiddenToken`;
  `ToolRegistry::add` refuses a name with `mcp.registry.forbidden_name` and a capability with
  `mcp.registry.forbidden_capability` when either predicate matches.
- Rationale: MG-183's tests apply `containsForbiddenToken` to input property names; a property named `code` (a
  diagnostic code) is legitimate, so the shared set must not grow.
- Alternatives: add words to the shared set (rejected: would refuse property names); a deny list per host (rejected:
  one registry check covers every route).

## Decision 2: words

- Decision: eval, script, scripts, code, python, lua, javascript, js, powershell, pwsh, bash, sh, interpreter, repl,
  wasm. Not compile (mgl.compile_candidate), not run (generator.run), not exec (already refused).
- Rationale: a scan of the shipped names finds no collision (verified by the shipped mode).

## Decision 3: shipped registries

- Decision: built-in (`builtinRegistry()`), song workspace (built-in plus `registerSongWorkspaceTools`), merge grant
  (plus `registerSongMergeTools`), in-app (`inAppRegistry()`); role sets from the orchestration role tool sets.
- Rationale: these are the registries the hosts build (src/cli_ws/mcp_main.cpp, src/mcp/tools/role_tools.cpp).

## Decision 4: evidence for the rest of AC-1

- Song-workspace tools without approve or lock (MG-331): `core.mcp_song_workspace_standalone`.
- Merge and promote only with `--grant-merge` (MG-654, MG-3579): `mcp.r6_promote_merge`.
- Provider factory as sole builder (MG-482): `test_provider_factory`, `test_provider_entrypoints`.
- Extension enable and sandbox (MG-120, MG-096): `test_sandbox`, `platform.extension_isolation`.
- Existing registry refusals and text size limits (MG-183): `test_mcp_registry`.
