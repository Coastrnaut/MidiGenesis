# Tasks: MG-199 Tool fuzz and quotas

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/quotas.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/quotas.h (QuotaPolicy with defaults maxArgumentBytes 524288, server 600/min burst 120, session 240/min burst 60, sessionTotal 5000, enabled true; QuotaDecision; QuotaTracker; registerQuotaTools) with stub src/mcp/quotas.cpp; add ServerOptions::quotas and ::clock, ToolContext::quotas (FR-005, FR-006)

## Phase 2: Foundational

- [X] T002 Write failing tests: tests/support/mcp_fuzz.h (schema-directed generator, 4 modes, fixed seed); tests/unit/test_mcp_fuzz.cpp `everyToolSurvivesFuzzing` (48 sets per tool, typed-error regex, result bound, budget), `adversarialFixture` (tests/fixtures/mcp/fuzz/adversarial.jsonl), `timeoutFixture` (expired budget -> mcp.tool.timeout; evolve.search with 1 ms budget -> result or timeout); tests/unit/test_mcp_quotas.cpp `burstAndRefill`, `sessionTotal`, `argumentsTooLarge`, `serverBucketAcrossSessions`, `refusalsRunNothingAndAreAudited`, `quotaToolReports`, `deniedCallsConsumeNothing`; MG-199 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-199/red-phase-build.log (SC-001..SC-003)

## Phase 3: User Story 1 - Hostile arguments (P1)

- [X] T003 [US1] Prefix registry errors with mcp.tool.invalid_arguments / internal_error / timeout / bad_output in src/mcp/tool_registry.cpp; fix any untyped tool error texts found by fuzzing in src/mcp/*_tools.cpp (FR-001, FR-002)
- [X] T004 [US1] Create tests/fixtures/mcp/fuzz/adversarial.jsonl (deep nesting, huge numbers, invalid escapes, lone surrogates, duplicate keys, wrong types, oversized strings, extra properties, null arguments, prototype-like keys) with expected outcomes (FR-003)

## Phase 4: User Story 2 - Quotas (P1)

- [X] T005 [US2] Implement QuotaTracker token buckets and totals in src/mcp/quotas.cpp and enforce them in McpServer::toolsCall after the permission decision (audit decision `throttled`) in src/mcp/server.cpp (FR-005)
- [X] T006 [US2] Implement read-only tool `workspace.quota` (capability workspace.session) in src/mcp/quotas.cpp, registered from builtinRegistry() in src/mcp/tool_registry.cpp (FR-006)

## Phase 5: User Story 3 - Documented bounds (P2)

- [X] T007 [US3] Add "Bounds, quotas and fuzzing (MG-199)" section to docs/mcp/protocol.md (table: bound, value, enforcing code, test) (FR-007)

## Phase 6: Polish

- [X] T008 Refresh and review goldens tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (typed invalid-arguments text, workspace.quota in tools/list)
- [X] T009 Replace the planned MG-199 mitigation of T05 in docs/security/threat-register.json with an implemented one citing test_mcp_fuzz/test_mcp_quotas functions and core.mcp_standalone; `python scripts/threat_check.py --write` (SC-004)
- [X] T010 Build Debug/Release, Release CTest `mcp`, core-only preset; save .autonomy/evidence/MG-199/feature-check.log

## Dependencies

T001 -> T002 (red) -> T003, T004 -> T005 -> T006 -> T007 -> T008 -> T009 -> T010.

## Parallel opportunities

T004 (fixture) and T007 (docs) are independent of the code tasks.

## Implementation Strategy

MVP = US1 (typed errors + fuzz harness green), then US2 quotas, then docs and threat register.

## Phase 7: Convergence

- [X] T011 Record in specs/199-mg-199-tool-fuzz-and-quotas/research.md that the slow-call timeout fixture uses a synthetic 60 ms tool under a 10 ms budget (deterministic, independent of machine speed) instead of an evolution search under 1 ms, alongside the expired-budget case on a real tool per Clarifications (timeout fixture) (partial)
