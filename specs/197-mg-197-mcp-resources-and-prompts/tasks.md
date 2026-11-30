# Tasks: MG-197 MCP resources and prompts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/resources-prompts.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/resources.h (staticResources, resourceTemplates, readResource, promptList, getPrompt, registerGuideTools, ResourceError) with stub src/mcp/resources.cpp (FR-001, FR-002)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_resources.cpp: `capabilitiesAnnouncedInBothEras` (discover and initialize capabilities; resources/prompts methods served in both eras; modern adds resultType, ttlMs, cacheScope; legacy does not; subscribe/unsubscribe/listen/completion -32601; cursor -32602); `resourcesEqualLibrary` (four static resources equal modelReference, mglSchemaText, registry catalog, workflow; size equals bytes; list stable); `projectSummaryByOpaqueIds` (summary equals the session's score; unknown/closed/other-session ids, file/https/traversal/percent URIs -> -32602 with data.uri; restricted session without score.read -> data.reason mcp.permission.denied); `promptsListAndGet` (three prompts; learn_mgl embeds the guide resource; review_candidate validates id patterns); `promptInjectionStaysInsideDataBlocks` (corpus: closing marker, fake instructions, `&lt;` already-escaped text, 1000/1001 chars, control characters, unknown argument, missing required; markers counted once, fixed text unchanged; no prompt text mentions granting or applying); `guideToolMatchesResources`; MG-197 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-197/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Resources (P1)

- [X] T003 [US1] Implement static resources and the summary template with strict URI parsing and permission checks in src/mcp/resources.cpp (FR-001, FR-003, FR-006)

## Phase 4: User Story 2 - Prompts (P1)

- [X] T004 [US2] Implement the three prompts with argument validation and escaped `<user_data>` blocks in src/mcp/resources.cpp (FR-002, FR-003)

## Phase 5: User Story 3 - Capability detection (P2)

- [X] T005 [US3] Announce capabilities and dispatch resources/* and prompts/* (both eras, modern caching hints, -32601 for subscriptions/completion) in src/mcp/server.cpp; tool `guide.read` registered from builtinRegistry() (FR-004, FR-005)

## Phase 6: Polish

- [X] T006 Add tests/fixtures/mcp/interop/resources_2026-07-28.{in,expected}.jsonl and CTest `mcp.stdio_resources`; regenerate and review legacy/modern goldens (capabilities, legacy resources/list, guide.read only) in tests/CMakeLists.txt and tests/fixtures/mcp/interop/
- [X] T007 [P] Document resources, prompts, injection boundary, error-code deviation and sources in docs/mcp/protocol.md (official sources table rows P11..P15, matrix rows); add a T06 mitigation in docs/security/threat-register.json; `python scripts/threat_check.py --write`
- [X] T008 Build Debug/Release, Release CTest `mcp|export`, core-only preset; save .autonomy/evidence/MG-197/feature-check.log (SC-004)

## Dependencies

T001 -> T002 (red) -> T003 -> T004 -> T005 -> T006 -> T007 -> T008.

## Implementation Strategy

MVP = US1 + US3 (resources served and announced); US2 prompts with injection boundaries.

## Phase 7: Convergence

- [X] T009 Add `key` {`tonic_pitch_class`, `scale`}, `meter` (bar 1, `N/D`) and `tempo_bpm` (start) to the project summary in src/mcp/resources.cpp and assert them against the score in tests/unit/test_mcp_resources.cpp per data-model Template (partial)
