# Research: Tool contract audit (MG-692)

## R1 Where the reachable tools come from
- Decision: plain registry `mcp::builtinRegistry()` (midigenesis_mcp, src/mcp/main.cpp); song-workspace registry = builtin + `registerSongWorkspaceTools` (+ `registerSongMergeTools` under `--grant-merge`) (midigenesis_ws_mcp, src/cli_ws/mcp_main.cpp); core song tools `orch::songToolSpecs()`; role sets `orch::roleToolSets()`.
- Rationale: these are the only places a tool becomes callable by an agent (MCP hosts or in-app role sessions).
- Alternatives: parsing `--help`/tool-list output of the hosts (rejected: process launches, slower, same data).

## R2 Independent schema check
- Decision: own recursive walk (root, `properties/*`, `items`, `anyOf/oneOf` members) checking `additionalProperties: false`, `maxLength`, `maxItems`, `required` names.
- Rationale: the registry's `checkSchema` only runs on registration; song tools and injected views never pass it. An independent check is the point of an audit (defence in depth).
- Alternatives: call `mcp::checkSchema` (kept as reference; its first-issue-only use in the registry would hide further findings).

## R3 Role projection rules
- Decision: reuse `mcp::validateRoleToolSets(registry, sets)` and map each issue to `role.contract`.
- Rationale: it already enforces the provider strict-schema subset, identity-field ban and the per-role limits; duplicating it would drift.

## R4 Census format and golden
- Decision: `mg.toolsafety.census` v1, canonical `Json::dump(1)` (sorted keys), schema and description sha256 per tool, golden committed with a `--write` update mode in the test runner.
- Rationale: same pattern as the command catalog page (MG-684); byte comparison gives clear drift review.

## R5 Exit code on failure
- Decision: exit 5 (kExitValidation) with `studio.toolsafety.audit_failed`.
- Rationale: an audit failure is a validation failure of the shipped tables; no new exit code.
