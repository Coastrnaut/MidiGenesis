# Tasks: MG-187 Generator tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/generator-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerGeneratorTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/generator_tools.cpp; create src/mcp/music_context.h/.cpp stubs (FR-002)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_generators.cpp: all-strategy reachability (catalog fixture context via roman chords `i VI III VII`, D minor, 128 BPM, 8 bars, role range defaults, seed 2026; fingerprint == `registry.run` + `gen::catalogFingerprint`); describe vs `StrategyInfo`; determinism; >= 10 parameter/context negatives with codes; convenience enum/default/equivalence; apply (candidate, unchanged project, region-only change, locked track, stale revision, section override, project not open); 256 KiB bound; MG-187 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-187/red-phase-build.log (SC-001..SC-004)
- [X] T003 Implement the shared context module src/mcp/music_context.h/.cpp: schemas (`key` {`tonic` `^[A-G](#|b)?$`, `scale` 1..32}, `meter` numerator 1..32 / denominator enum 1,2,4,8,16,32, `bpm` 20..400, `start_bar` 1..1000, `bars` 1..64, `chords` <= 64 strings 1..32, `low`/`high` 0..127, `role` enum, `seed` 0..9007199254740991) and `buildContext` (scale lookup `mcp.context.unknown_scale`, tonic `mcp.context.bad_tonic`, chords roman-or-symbol cycled one per bar with `mcp.context.bad_chord` at `/chords/<i>`, default tonic triad, register defaults by role, `mcp.context.register`) (FR-003)

## Phase 3: User Story 1 - Any strategy, with provenance (P1)

- [X] T004 [US1] Implement `generator.describe` (id, name, version, category, roles, description, method_origin, params {name, min, max, default, description}, enabled) in src/mcp/generator_tools.cpp (FR-001)
- [X] T005 [US1] Implement `generator.run`: registry run with `RandomStream(seed)` (substream = strategy id), notes (start, duration, end, bar, tick_in_bar, pitch, velocity; <= 3000 else `mcp.generator.too_many_notes`), provenance (tool, tool_version, strategy, version, category, seed, substream, params with defaults, method_origin <= 512, context, fingerprint) in src/mcp/generator_tools.cpp (FR-002, FR-004, FR-005)

## Phase 4: User Story 2 - Parameter validation (P1)

- [X] T006 [US2] Validate `params` (duplicate → `mcp.generator.duplicate_param`; registry `registry.unknown_param`/`registry.param_range` mapped to `/params`) before running, in src/mcp/generator_tools.cpp (FR-003)

## Phase 5: User Story 4 - Apply as candidate (P1)

- [X] T007 [US4] Implement `generator.apply` (candidate_write; `candidate.write`, `score.read`): region = `section` xor `from_bar`/`to_bar` (`mcp.generator.region`), section-override pre-check (`mcp.generator.section_override`), transaction `adjust_track{engine}` + `regenerate_phrase{seed}` with `base_revision`, `WorkspaceSessions::createCandidate` (optional `candidate_id`), result with diff counts and provenance incl. the transaction JSON, in src/mcp/generator_tools.cpp (FR-007)

## Phase 6: User Story 3 - Convenience tools (P2)

- [X] T008 [US3] Register `generator.melody|bass|drums|chords|arpeggio` with strategy enums from the registry by role set and documented defaults (fallback: first in enum), same output as `generator.run`, in src/mcp/generator_tools.cpp (FR-006)
- [X] T009 Register generator tools in `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-008)

## Phase 7: Polish

- [X] T010 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (generator tools added only)
- [X] T011 [P] Document generator tools, context arguments, provenance and apply semantics in docs/mcp/protocol.md
- [X] T012 Build Debug/Release, Release CTest `mcp|generators`, core-only preset; save .autonomy/evidence/MG-187/feature-check.log (SC-004)

## Dependencies

T001 → T002 (red) → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012.

## Implementation Strategy

MVP = US1 + US2 (generic discover/run with validation and provenance); US4 apply; US3 convenience.

## Phase 8: Convergence

- [X] T013 Test that a strategy failing on its context (`expect_leap_compensation` over 2 bars, `expect.infeasible`) yields a typed error without notes in tests/unit/test_mcp_generators.cpp per Spec Edge Cases (partial)
- [X] T014 Test that `generator.apply` over a locked section is refused with `mgl.tx.locked_section` and stores no candidate in tests/unit/test_mcp_generators.cpp per US4/AC2 (partial)
