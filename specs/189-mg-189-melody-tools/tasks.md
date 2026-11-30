# Tasks: MG-189 Melody tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/melody-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerMelodyTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/melody_tools.cpp registered from `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-009)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_melody.cpp: independent span/register oracle (tick window from meter, PPQ 480, `start_bar`, `bars`) over 5 read-only tools × 5 seeds × 3 settings (4/4 bars 1..2; 3/4 start bar 3, 4 bars; 6/8 start bar 5, 2 bars; wide and one-octave registers); determinism and seed sensitivity; constrained max leap and end pitch class; counterpoint one note per cantus note, range, no violations; variation input validation (`mcp.melody.span`, `mcp.melody.register`); narrow register drop reporting; schema negatives; `melody.apply_motif` (candidate on reference plan theme MAIN, project unchanged; locked LEAD track → `mgl.tx.locked_track`; stale revision; unknown theme; length mismatch; bad pitch/duration); MG-189 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-189/red-phase-build.log (SC-001..SC-004)

## Phase 3: User Story 1 - Exact melodic material (P1)

- [X] T003 [US1] Implement the shared confinement (drop outside [t0, t1), shorten to t1, fold by octaves when `high - low >= 11` else drop; sort; `adjustments` {shortened, folded, dropped}) and result builder (`notes` <= 3000, `span`, `provenance`) in src/mcp/melody_tools.cpp (FR-006, FR-007)
- [X] T004 [US1] Implement `melody.motif` (`length` 2..16 default 4; tonic pitch nearest at/below the register centre; motif degrees/durations, `pitch_names`, `rhythm`) in src/mcp/melody_tools.cpp (FR-001)
- [X] T005 [US1] Implement `melody.phrase` (`type` enum call_response|antecedent_consequent|question_answer, `length` 2..16, `bars_each` 1..8; span 2 × `bars_each`) in src/mcp/melody_tools.cpp (FR-002)
- [X] T006 [US1] Implement `melody.constrained` (`notes_per_beat` 1..4, `max_leap` 1..12, `end_pitch_class`, `chord_tones_on_strong_beats`, `beam_width` 1..256) in src/mcp/melody_tools.cpp (FR-003)
- [X] T007 [US1] Implement `melody.vary` (`notes` 1..512 validated against span/register; amounts 0..1) in src/mcp/melody_tools.cpp (FR-004)
- [X] T008 [US1] Implement `melody.counterpoint` (`cantus` 2..64 pitches 0..127, counterpoint above, `strict`, register default 48..84; counter pitches, notes of both voices, violations) in src/mcp/melody_tools.cpp (FR-005)

## Phase 4: User Story 2 - Motif into a project (P2)

- [X] T009 [US2] Implement `melody.apply_motif` (`theme` 1..64, `motif` 1..64 pitch names or `r`, `rhythm` 1..64 durations, equal lengths; `replace_motif` transaction via `WorkspaceSessions::createCandidate`) in src/mcp/melody_tools.cpp (FR-008)

## Phase 5: Polish

- [X] T010 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (melody tools added only)
- [X] T011 [P] Document melody tools, span/register guarantees and adjustments in docs/mcp/protocol.md
- [X] T012 Build Debug/Release, Release CTest `mcp|melody`, core-only preset; save .autonomy/evidence/MG-189/feature-check.log (SC-004)

## Dependencies

T001 → T002 (red) → T003 → T004..T008 → T009 → T010 → T011 → T012.

## Implementation Strategy

MVP = US1 (exact, seeded melodic material); US2 adds the theme candidate path.

## Phase 6: Convergence

- [X] T013 Test that an infeasible counterpoint (register too narrow for the cantus) is refused with `counterpoint.infeasible` and returns no notes in tests/unit/test_mcp_melody.cpp per Spec Edge Cases (partial)
