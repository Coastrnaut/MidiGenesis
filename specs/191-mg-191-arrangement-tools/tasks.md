# Tasks: MG-191 Arrangement tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/arrangement-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerArrangementTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/arrangement_tools.cpp registered from `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-008)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_arrangement.cpp with the seven-role fixture plan (DRUMS drums, BASS bass, PIANO piano, LEAD lead, PAD pad, STRINGS strings, ARP arpeggio; sections A 4 bars, B 4 bars): roles oracle (7 distinct roles, per part notes/low/high/lane/out_of_lane recomputed from the stored score and `gen::defaultLanes()`); density oracle per section; orchestration preview vs `gen::orchestrate` on a copy, revision unchanged, locked part in `skipped_locked`; templates paging and sections contiguity/totals, custom spec, refusals; transition window for fill|pickup|riser|bridge; apply scope (PAD mute + LEAD transpose → changed = {LEAD, PAD}, five parts identical), locked, stale, unknown, duplicate, empty change, transpose out of range; MG-191 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-191/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Understand how a project is arranged (P1)

- [X] T003 [US1] Implement `arrangement.roles` (target; parts with `index`, `name`, `role`, `engine`, `notes`, `low`/`high`, `lane` or null, `out_of_lane`, `muted`, `locked`; `roles`, `role_count`) in src/mcp/arrangement_tools.cpp (FR-001)
- [X] T004 [US1] Implement `arrangement.density` (sections paged `limit` 1..64 default 32; per part `notes`, `notes_per_beat`; `active_roles`; `beats`) in src/mcp/arrangement_tools.cpp (FR-002)
- [X] T005 [US1] Implement `arrangement.orchestrate` (copy of unlocked parts through `gen::orchestrate`; `pitches_moved`, `notes_thinned`, `skipped_locked`, `clashes_before`, `clashes_after`, `changes`, unchanged `revision`) in src/mcp/arrangement_tools.cpp (FR-003)

## Phase 4: User Story 2 - Plan sections and transitions (P1)

- [X] T006 [US2] Implement `arrangement.templates` (`family` enum of live families, `offset`, `limit` 1..50 default 20) and `arrangement.sections` (exactly one of `template` 1..64 / `spec` 1..2048, `tempo` 40..200; sections with 1-based inclusive bars, roles, totals, minutes) in src/mcp/arrangement_tools.cpp (FR-004)
- [X] T007 [US2] Implement `arrangement.transition` (MG-187 context, `kind` fill|pickup|riser|bridge, `boundary_bar` 2..1001, `window_beats` 1..16, `next_key`; window guard and counts) in src/mcp/arrangement_tools.cpp (FR-005, FR-007)

## Phase 5: User Story 3 - Scoped part changes as a candidate (P2)

- [X] T008 [US3] Implement `arrangement.apply` (`changes` 1..16 {`track`, `mute`, `program` 0..127, `channel` 1..16, `transpose` −48..48, `velocity_offset` −126..126}; distinct, non-empty; one `adjust_track` each through `WorkspaceSessions::createCandidate`; scope comparison and discard with `mcp.arrangement.scope`) in src/mcp/arrangement_tools.cpp (FR-006)

## Phase 6: Polish

- [X] T009 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (arrangement tools added only)
- [X] T010 [P] Document arrangement tools, seven-role figures and change scope in docs/mcp/protocol.md
- [X] T011 Build Debug/Release, Release CTest `mcp|arrangement`, core-only preset; save .autonomy/evidence/MG-191/feature-check.log (SC-004)

## Dependencies

T001 → T002 (red) → T003..T005 → T006, T007 → T008 → T009 → T010 → T011.

## Implementation Strategy

MVP = US1 (seven-role analysis); US2 adds planning; US3 adds scoped candidates.

## Phase 7: Convergence

- [X] T012 Test `arrangement.orchestrate` on a candidate whose LEAD part was transposed out of its lane (`arrangement.apply` transpose -24): `pitches_moved` > 0 and equal to the oracle, candidate revision unchanged, in tests/unit/test_mcp_arrangement.cpp per US1/AC3 (partial)
- [X] T013 Test `arrangement.density` paging (`limit` 1: one section, `next_offset` 1; `offset` 1: last page, `next_offset` -1) in tests/unit/test_mcp_arrangement.cpp per data-model density paging (partial)
