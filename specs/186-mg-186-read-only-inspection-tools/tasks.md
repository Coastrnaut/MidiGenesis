# Tasks: MG-186 Read-only inspection tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/inspection.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create include/midigenesis/mcp/music_tools.h declaring `registerInspectionTools(ToolRegistry&)` and a stub src/mcp/inspection_tools.cpp (empty registration) picked up by the `mg_mcp` glob (FR-001, FR-009)

## Phase 2: Foundational

- [X] T002 Create private src/mcp/tool_support.h: id schema fragments (`^s_[0-9a-f]{32}$`, `^p_â€¦$`, `^c_â€¦$`), `pageArgs(maxLimit, defaultLimit)` (offset 0..10 000 000, limit 1..max), `pageResult` (`offset`, `limit`, `total`, `next_offset` = -1 at end, `items`), `clip512` (text cut to 512 bytes with "..."), `kMaxResultBytes = 262144` guard (`mcp.inspect.too_large`), target resolution (session, project must be open â†’ `mcp.inspect.not_open`; candidate of same project â†’ else `mcp.inspect.candidate_mismatch`) (FR-002, FR-004, FR-005, FR-008)
- [X] T003 Write failing tests tests/unit/test_mcp_inspection.cpp: temporary root with tests/fixtures/mgl/text/reference_plan.mgl; independent oracle `mgl::compile(parseAny(text), seed 1)`; summary/sections/harmony/motifs field equality; notes paging concatenation for limits 1, 7, 500; candidate (BASS transpose +2) view; >= 12 schema negatives; 256 KiB bound on every response; revision and candidate count invariance; typed errors (not open, mismatch, unknown track, bar range, closed session); engine search and metric catalog vs registries; add MG-186 step to tests/core_standalone/mcp_check.cpp; record red log in .autonomy/evidence/MG-186/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Understand an opened project (P1)

- [X] T004 [US1] Implement `score.summary` in src/mcp/inspection_tools.cpp: revision, title, key {tonic name, scale}, bpm at tick 0, meter at bar 0, ppq, bars, end_tick, seed, counts, tracks[] {name, role, channel 1..16, program, engine, notes, low/high (-1 when empty), locked, muted}, candidate flag (FR-001..FR-003)
- [X] T005 [US1] Implement `score.sections` (index, label, type, start_bar 1-based, bars, energy, tension, locked), `score.harmony` (index, start, duration, bar, symbol, roman, root, pitch_classes, bass, locked; optional `from_bar`/`to_bar`) and `score.motifs` (score motifs paged + plan themes <= 200 with `themes_truncated`) in src/mcp/inspection_tools.cpp (FR-001, FR-004)
- [X] T006 [US1] Implement `score.notes` (track 1..64 bytes, `from_bar`/`to_bar` 1..100000 inclusive by note start, `mcp.inspect.unknown_track`, `mcp.inspect.bar_range`; items id, start, duration, end, bar, tick_in_bar, pitch, velocity, articulation, locked; order start then pitch) in src/mcp/inspection_tools.cpp (FR-006)

## Phase 4: User Story 2 - Bounded pages (P1)

- [X] T007 [US2] Apply the paging contract and the 256 KiB result guard to every list tool; page maxima notes 500 (default 100), others 200 (default 50) in src/mcp/inspection_tools.cpp (FR-004, FR-005)

## Phase 5: User Story 3 - Discover metrics and engines (P2)

- [X] T008 [US3] Implement `engines.search` (query 1..64 case-insensitive over id/name/category/description, `category` exact, `role` enum of 13 role names; records id, name, version, category, roles, description <= 512, params names; registry order) and `metrics.catalog` (`family`, `kind` enum descriptor|conformance; records id, family, category, kind, units, direction <= 512, scope, target_low, target_high, baseline; `schema_version`) in src/mcp/inspection_tools.cpp (FR-007)
- [X] T009 [US3] Register the seven tools from `builtinRegistry()` in src/mcp/tool_registry.cpp (FR-001, FR-009)

## Phase 6: Polish

- [X] T010 Regenerate and review the tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (inspection tools added; nothing else may change) (FR-009)
- [X] T011 [P] Document the inspection tools, paging contract and bounds in docs/mcp/protocol.md (FR-001, FR-004, FR-005)
- [X] T012 Build Debug/Release (/W4 /WX), run Release CTest `mcp|inspection` and the core-only preset; save output with exit codes in .autonomy/evidence/MG-186/feature-check.log (SC-004)

## Dependencies

T001 â†’ T002 â†’ T003 (red) â†’ T004 â†’ T005 â†’ T006 â†’ T007 â†’ T008 â†’ T009 â†’ T010 â†’ T011 â†’ T012.

## Parallel Examples

T011 can run in parallel with T010.

## Implementation Strategy

MVP = US1 + US2 (score views with bounded pages); US3 adds catalog discovery used by MG-187.

## Phase 7: Convergence

- [X] T013 Unit-test the 512-byte text cut (UTF-8 boundary, `...` marker) and the 256 KiB result guard (`mcp.inspect.too_large`) of src/mcp/tool_support.h in tests/unit/test_mcp_inspection.cpp per FR-005 (partial)
