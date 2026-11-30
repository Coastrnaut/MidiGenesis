# Tasks: MG-190 Rhythm tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rhythm-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerRhythmTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/rhythm_tools.cpp registered from `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_rhythm.cpp: independent passage oracle (bar = numerator Ã— 4/denominator Ã— 480; t0 = (start_bar âˆ’ 1) Ã— bar; t1 = t0 + bars Ã— bar) over `rhythm.drums|polyrhythm|fill|groove|accent` Ã— 3 seeds Ã— meters 4/4, 3/4, 6/8, 5/4 with start bars > 1 (every note inside, `passage.bars`, `passage.meter`, `end_tick âˆ’ start_tick == bars Ã— ticks_per_bar`); determinism; accent start/duration/pitch identity; template groove count, bar and pitch kept; feel pitch/duration kept, `added` count; polyrhythm onsets t0 + c Ã— cycle + i Ã— cycle / r and inexact refusal `gen.inexact_poly`, `mcp.rhythm.cycle`; fill window [t1 âˆ’ w Ã— beat, t1) and `mcp.rhythm.window`; groove `mcp.rhythm.span`, `mcp.rhythm.groove_choice`, feel with 1 bar `groove.infeasible`; accent euclidean `mcp.rhythm.grid`; `rhythm.apply` (candidate on a 3/4 plan with DRUMS + BASS over sections A 4 bars and B 4 bars; `preservation` meters/sections unchanged, bars 8 â†’ 8; project unchanged; locked DRUMS â†’ `mgl.tx.locked_track`; stale revision; melody strategy refused by schema); MG-190 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-190/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Rhythmic material with meter and duration preserved (P1)

- [X] T003 [US1] Implement the passage record (`meter`, `start_tick`, `end_tick`, `bars`, `ticks_per_bar`), the guard (drop outside [t0, t1), shorten to t1) and the preservation record (`meter_unchanged`, `span_ticks`, `notes_in`, `notes_out`, `dropped`, `shortened`, `added`, `max_onset_shift`, `bar_changes`) with the result builder (`notes` <= 3000, `provenance`) in src/mcp/rhythm_tools.cpp (FR-006, FR-007)
- [X] T004 [US1] Implement `rhythm.drums` (`style` enum of live drum styles, `energy` 0..1, `ghost_notes` 0..1, `fill_at_end` boolean, seed) in src/mcp/rhythm_tools.cpp (FR-001)
- [X] T005 [US1] Implement `rhythm.polyrhythm` (`ratios` 2..4 Ã— 1..16, `cycle_bars` 1..4, `pitches` same length 0..127, `gate` 0.05..1; layers record) in src/mcp/rhythm_tools.cpp (FR-004)
- [X] T006 [US1] Implement `rhythm.fill` (`window_beats` 1..16 inside the passage; velocities clamped 1..127; `window` record) in src/mcp/rhythm_tools.cpp (FR-005)

## Phase 4: User Story 2 - Feel and accents on an existing line (P1)

- [X] T007 [US2] Implement shared line input (`notes` 1..1024 {start, duration, pitch, velocity} inside the passage, else `mcp.rhythm.span` at `/notes/<i>`) in src/mcp/rhythm_tools.cpp (FR-002, FR-003)
- [X] T008 [US2] Implement `rhythm.groove` (exactly one of `template` enum / `feel` enum of live `gv_*` ids, `amount` 0..1 default 1, seed; counts of shortened, added, bar changes, max onset shift) in src/mcp/rhythm_tools.cpp (FR-002)
- [X] T009 [US2] Implement `rhythm.accent` (`pattern` metric|backbeat|euclidean, `pulses` 1..32, `steps` 1..32, `rotation` 0..31, `strong|medium|weak` 1..127 defaults 112/92/68, `amount` 0..1; velocity only) in src/mcp/rhythm_tools.cpp (FR-003)

## Phase 5: User Story 3 - Drum region as a candidate (P2)

- [X] T010 [US3] Implement `rhythm.apply` (`strategy` enum of live Drums/Percussion strategies, `track`, `seed`, `section` | `from_bar` + `to_bar`; `adjust_track` + `regenerate_phrase` via `WorkspaceSessions::createCandidate`; section override refusal; preservation comparison of meters, sections and total bars with candidate discard and `mcp.rhythm.meter_changed`) in src/mcp/rhythm_tools.cpp (FR-008)

## Phase 6: Polish

- [X] T011 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (rhythm tools added only; existing tools byte-identical)
- [X] T012 [P] Document rhythm tools, passage and preservation records in docs/mcp/protocol.md
- [X] T013 Build Debug/Release, Release CTest `mcp|rhythm`, core-only preset; save .autonomy/evidence/MG-190/feature-check.log (SC-004)

## Dependencies

T001 â†’ T002 (red) â†’ T003 â†’ T004..T006 â†’ T007 â†’ T008, T009 â†’ T010 â†’ T011 â†’ T012 â†’ T013.

## Parallel Opportunities

T012 (docs) can be written alongside T011; tools within one source file are implemented sequentially.

## Implementation Strategy

MVP = US1 (passage-exact generated rhythm); US2 adds transformations of existing lines; US3 adds the candidate path.

## Phase 7: Convergence

- [X] T014 Test that `rhythm.apply` on a region whose section override selects another engine is refused with `mcp.generator.section_override` and stores no candidate in tests/unit/test_mcp_rhythm.cpp per US3/AC2 (partial)
- [X] T015 Test that a polyrhythm exceeding 3 000 notes (ratios 16,16,16,16 over 64 bars) is refused with `mcp.rhythm.too_many_notes` in tests/unit/test_mcp_rhythm.cpp per plan Constraints (partial)