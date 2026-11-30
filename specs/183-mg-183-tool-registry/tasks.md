# Tasks: MG-183 Tool registry

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tool_registry.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Confirm `mg_mcp` picks up new src/mcp/*.cpp via its glob in src/CMakeLists.txt and that tests/unit/test_mcp_registry.cpp is linked to `mg_mcp` by the `^test_mcp_` rule in tests/CMakeLists.txt (FR-001)

## Phase 2: Foundational

- [X] T002 Declare the contract API in include/midigenesis/mcp/schema_validator.h (`ValidationIssue`, `kMaxIssues = 20`, `SchemaRules`, `checkSchema`, `validate`) and include/midigenesis/mcp/tool_registry.h (`SideEffect`, `sideEffectName`, `capabilitySet`, `isValidToolName` "1..64, ^[a-z][a-z0-9_]*(\.[a-z][a-z0-9_]*)*$", `containsForbiddenToken`, `ToolContext`, `ToolOutcome`, `ToolHandler`, `ToolSpec`, `ToolRegistry`, `builtinRegistry`) with stub sources src/mcp/schema_validator.cpp, src/mcp/tool_registry.cpp, src/mcp/mgl_tools.cpp (FR-001..FR-009)
- [X] T003 Write docs/mcp/tool-registry.schema.json (export document schema in the supported subset: `schema` enum, `version` 1, `tools` array of closed objects with `name` pattern, `title` maxLength 80, `description` maxLength 1024, `version` ≥ 1, `sideEffect` enum, `capabilities` enum items, `inputSchema`/`outputSchema` objects, `annotations` closed object of four booleans) (FR-008)
- [X] T004 Write the oracle fixture tests/fixtures/mcp/registry_cases.json: invalid registrations (duplicate, case-duplicate, ≥ 6 bad names, unknown capability, forbidden capability/name tokens, side-effect mismatches, ≥ 6 bad schemas: open object, unbounded string, unbounded array, `$ref`, `anyOf`, `format`, non-object root, depth > 16) with expected error code; ≥ 15 invalid argument documents for a reference tool with expected issue paths (FR-002..FR-006)
- [X] T005 Write failing tests in tests/unit/test_mcp_registry.cpp (registry export validates against docs/mcp/tool-registry.schema.json; fixture cases; registry unchanged after refusal; deterministic order; annotation derivation; output-schema violation and handler exception become error results; `mgl.validate`/`mgl.format` end to end; no built-in tool name or capability carries a forbidden token) and an MG-183 step in tests/core_standalone/mcp_check.cpp; record the red log in .autonomy/evidence/MG-183/red-phase-build.log (FR-001..FR-009, SC-001..SC-003)

## Phase 3: User Story 1 - Typed, described contracts (P1)

- [X] T006 [US1] Implement the schema-subset checker and validator in src/mcp/schema_validator.cpp (keywords per spec Clarifications; input rules: closed objects, `maxLength` ≤ 1 MiB on strings, `maxItems` ≤ 10000 on arrays, depth ≤ 16, ≤ 64 properties, patterns ≤ 256 bytes compiled with std::regex ECMAScript; issues as JSON pointers, ≤ 20) (FR-005, FR-006)
- [X] T007 [US1] Implement `ToolRegistry` export, `toolListEntry` (annotations from side effect, `_meta` `io.midigenesis/sideEffect`, `io.midigenesis/capabilities`, `io.midigenesis/version`) and `call` (validate args → handler with deadline → validate output) in src/mcp/tool_registry.cpp (FR-001, FR-004, FR-006, FR-007, FR-008)

## Phase 4: User Story 2 - Unsafe registrations refused (P1)

- [X] T008 [US2] Implement `add` refusals in src/mcp/tool_registry.cpp: duplicate and case-insensitive duplicate names, name rule, forbidden tokens in names/capabilities, closed capability set, side-effect consistency, text bounds (title 1..80, description 1..1024, no control characters), version ≥ 1, handler present, input/output schema checks; registry unchanged on error (FR-002, FR-003, FR-004, FR-005)

## Phase 5: User Story 3 - Validated structured results (P2)

- [X] T009 [US3] Implement `mgl.validate` (input `{source: string ≤ 262144}`; output `{ok, diagnostics[≤100]{severity,code,message,path,line,column}}`) and `mgl.format` (input `{source, form: text|json}`; output `{ok, text?, diagnostics}`) as read-only `mgl.read` tools in src/mcp/mgl_tools.cpp and register them in `builtinRegistry()` (FR-007, FR-009)

## Phase 6: Polish

- [X] T010 [P] Add a "Tools" section to docs/mcp/protocol.md (name rule, capability set, side-effect hints, schema subset, error results) (FR-002..FR-005)
- [X] T011 Mark threat T03's MG-183 mitigation implemented in docs/security/threat-register.json citing `test_mcp_registry::noShellFileOrNetworkTools` and `test_mcp_registry::forbiddenCapabilitiesRefused`; regenerate docs/security/threat-model.md with `python -I scripts/threat_check.py --write` and keep the checker clean (FR-003)
- [X] T012 Run Debug/Release/core gates; store raw logs with exit codes and test counts in .autonomy/evidence/MG-183/ (SC-004)

## Dependencies

T001 → T002 → T003/T004 → T005 (red) → T006 → T007 → T008 → T009 → T010/T011 → T012.

## Parallel Examples

T003 and T004 (data files) in parallel; T010 docs alongside T009.

## Implementation Strategy

MVP = US1 + US2 (contract + refusals = acceptance "registry schema and duplicate name checks"); US3 adds the first real tools.

## Phase 7: Convergence

- [X] T013 Align specs/183-mg-183-tool-registry/contracts/tool_registry.md with the implemented API (static `toolListEntry(spec)`, `toolList()`, `addBuiltin` throwing std::logic_error on a refused built-in) per plan: contracts (partial)
