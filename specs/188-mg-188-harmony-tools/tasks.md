# Tasks: MG-188 Harmony tools

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-tools.md, quickstart.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Declare `registerHarmonyTools(ToolRegistry&)` in include/midigenesis/mcp/music_tools.h with a stub in src/mcp/harmony_tools.cpp and register it in `builtinRegistry()` (src/mcp/tool_registry.cpp) (FR-007)

## Phase 2: Foundational

- [X] T002 Write failing tests tests/unit/test_mcp_harmony.cpp with hard-coded textbook oracles: C major diatonic spellings of progression steps; authentic/half/plagal/deceptive endings; C→G pivot (common chord, pre-dominant in G, ending D7→G) and C→F# direct (C#7→F#); same-key refusal; substitutions never change locked positions and name rules; voicings contain only chord tones incl. root, within ranges, `total_movement` = sum of movements; determinism; schema negatives; `harmony.apply` (unlocked revision → candidate, project unchanged; plan `LOCK BAR 2` → `mcp.harmony.locked_bar`; score chord lock → `mgl.tx.locked_chord`; stale revision; all-or-nothing with one locked bar); observation of the engine with a compiled plan lock via `candidate.create` recorded with qInfo; MG-188 step in tests/core_standalone/mcp_check.cpp; red log .autonomy/evidence/MG-188/red-phase-build.log (SC-001..SC-003)

## Phase 3: User Story 1 - Theory tools (P1)

- [X] T003 [US1] Implement `harmony.progression` (`style` enum pop|classical|jazz|trance|ambient|modal default pop, `bars` 1..64, `bars_per_chord` 1..8, `cadence` enum default authentic, `exception_rate` 0..1, `seed`; steps with roman, symbol, root, pitch_classes, function, bars, exception, note; cadence requested/formed; provenance) in src/mcp/harmony_tools.cpp (FR-001)
- [X] T004 [US1] Implement `harmony.cadence` (`type` enum authentic|half|plagal|deceptive, `style`, `bars` 2..16, `seed`) reporting `requested` and `formed` in src/mcp/harmony_tools.cpp (FR-005)
- [X] T005 [US1] Implement `harmony.modulation` (`from`, `to` keys; `mcp.harmony.same_key`; method, pivot, before/after chord records in their keys) in src/mcp/harmony_tools.cpp (FR-003)
- [X] T006 [US1] Implement `harmony.substitute` (`romans` 1..64 strings 1..16 validated by `parseRoman` → `mcp.harmony.bad_roman` at `/romans/<i>`; `locked` <= 64 indices, out of range → `mcp.harmony.locked_index`; rule toggles; `probability` 0..1; `seed`) in src/mcp/harmony_tools.cpp (FR-004)
- [X] T007 [US1] Implement `harmony.voicing` (`chords` 1..64, `voices` 2..6 `{low, high}`, `forbid_crossing`, `max_spacing` 1..24, `require_root`; voicings with pitches, names, movement; `total_movement`) in src/mcp/harmony_tools.cpp (FR-002)

## Phase 4: User Story 2 - Harmony revision candidate (P1)

- [X] T008 [US2] Implement `harmony.apply` (session/project/candidate ids, `base_revision`, `harmony` 1..64, `revisions` 1..64 of {`bar` 1..10000, `chords` 1..4}): unknown harmony → `mcp.harmony.unknown_harmony`; plan lock ranges → `mcp.harmony.locked_bar`; one `revise_chord` op per revision in one transaction via `WorkspaceSessions::createCandidate`; result candidate + `chords_changed` + provenance in src/mcp/harmony_tools.cpp (FR-006)

## Phase 5: Polish

- [X] T009 Regenerate and review tools/list golden lines in tests/fixtures/mcp/interop/{legacy_2025-11-25,modern_2026-07-28}.expected.jsonl (harmony tools added only)
- [X] T010 [P] Document harmony tools and lock rules in docs/mcp/protocol.md
- [X] T011 Build Debug/Release, Release CTest `mcp|harmony`, core-only preset; save .autonomy/evidence/MG-188/feature-check.log (SC-003)

## Dependencies

T001 → T002 (red) → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011.

## Implementation Strategy

MVP = US1 known-example tools; US2 adds candidate revisions with lock refusal (acceptance).

## Phase 6: Convergence

- [X] T012 Test that `harmony.progression` with `exception_rate` 1.0 labels its out-of-grammar chords (`exception` true with a note) in tests/unit/test_mcp_harmony.cpp per FR-001 (partial)
