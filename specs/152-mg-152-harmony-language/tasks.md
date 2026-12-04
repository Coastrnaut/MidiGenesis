# Tasks: MG-152 Harmony language

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-language.md
**Tests**: required (test-first; red phase recorded before implementation)

## Phase 1: Setup

- [X] T001 Create fixture directory tests/fixtures/mgl/harmony/ and register nothing new in CMake (unit tests are globbed from tests/unit/test_mgl_*.cpp) (FR-010)

## Phase 2: Foundational (AST, JSON, lexer, parser)

- [X] T002 Declare `CadenceGoal`, `Modulation`, `LockRange` and HarmonyStmt fields `voicing`, `cadences`, `modulations`, `locks`, plus `isRomanNumeral` in include/midigenesis/mgl/ast.h (FR-001, FR-002)
- [X] T003 Declare public API (`expandHarmonyBars`, `checkHarmony`, `ChordSpan`, `HarmonyRealization`, `realizeHarmony`, `transposeHarmony`, `toChordEvents`, `applyHarmony`) in include/midigenesis/mgl/harmony.h (FR-003, FR-007, FR-008)
- [X] T004 Write failing tests in tests/unit/test_mgl_harmony.cpp (JSON/text roundtrip of the new fields, fixture-vs-oracle spans, transposition -11..+11, lock boundaries, negative manifest, locked-chord refusal, fuzz) and record the red build to .autonomy/evidence/MG-152/red-phase-build.log (all FRs)
- [X] T005 [P] Write independent fixtures tests/fixtures/mgl/harmony/{common_time,mixed_meter,pickup_compound}.mgl with hand-computed tests/fixtures/mgl/harmony/oracle.json and negative manifest tests/fixtures/mgl/harmony/cases.json (SC-001..SC-003)
- [X] T006 Implement `isRomanNumeral` in src/mgl/notation.cpp; accept roman strings in harmony bars and load/dump `voicing` (enum close|open|drop2|drop3|spread), `cadences` [{type enum authentic|half|plagal|deceptive, bar?}], `modulations` [{key {tonic,mode}, bar}], `locks` [{from,to}] in src/mgl/ast_json.cpp, omitted when empty (FR-001, FR-002, FR-009)
- [X] T007 Add keywords CADENCE, LOCK, MODULATE, VOICING and roman word rules ('#' + I/V/i/v starts a word, '/' + I/V/i/v continues one) in src/mgl/lexer.cpp (FR-001)
- [X] T008 Parse harmony items after the bars (`; VOICING v; CADENCE t [AT BAR n]; MODULATE K AT BAR n; LOCK BARS a..b | LOCK BAR n`) and roman bar items in src/mgl/parser.cpp (FR-001, FR-002, FR-005)

## Phase 3: User Story 1 - roman numerals and absolute chords (P1)

**Independent test**: D-minor roman and absolute fixtures resolve to the same chords and spans.

- [X] T009 [US1] Implement `expandHarmonyBars`, `checkHarmony` (`mgl.harm.roman_without_key`, `mgl.harm.unknown_roman`) and call it from the harmony pass in src/mgl/semantic.cpp, which must accept roman numerals (FR-004, FR-005)
- [X] T010 [US1] Implement `realizeHarmony` placement (sections, cycling, no-section fallback, equal bar split with `mgl.harm.inexact_split`) in src/mgl/harmony.cpp (FR-003)

## Phase 4: User Story 2 - locked segments (P1)

**Independent test**: locked spans align with timeline bar boundaries under mixed meter; applyHarmony refuses and leaves the composition equal.

- [X] T011 [US2] Implement lock ranges (`mgl.harm.lock_range`, merging overlaps) and lock flags on spans in src/mgl/harmony.cpp (FR-002, FR-003)
- [X] T012 [US2] Implement `toChordEvents` and transactional `applyHarmony` (`mgl.harm.locked`) in src/mgl/harmony.cpp (FR-008)

## Phase 5: User Story 3 - transposition (P1)

**Independent test**: every fixture transposed by -11..+11 keeps spans, roman text, qualities and locks; roots shift by the interval.

- [X] T013 [US3] Implement `transposeHarmony` (key, modulation keys, absolute chord roots and slash basses; romans unchanged) in src/mgl/harmony.cpp (FR-007)

## Phase 6: User Story 4 - cadences, voicings, modulations (P2)

- [X] T014 [US4] Implement modulations (key in force, `mgl.harm.duplicate_modulation`, `mgl.harm.bar_range`) in src/mgl/harmony.cpp (FR-002, FR-004)
- [X] T015 [US4] Implement cadence check (`mgl.harm.cadence_mismatch`) and voicings (close/open/drop2/drop3/spread) in src/mgl/harmony.cpp (FR-002, FR-006)

## Phase 7: Polish

- [X] T016 [P] Add the MG-152 Qt-free smoke step to tests/core_standalone/mgl_check.cpp (FR-010)
- [X] T017 [P] Append §9 "MG-152 additions" to specs/147-mg-147-mgl-design-contract/contracts/mgl-ast-v1.md (FR-009)
- [X] T018 Run Debug/Release/core gates and store raw logs with exit codes and test counts in .autonomy/evidence/MG-152/ (SC-005)

## Dependencies

T002-T003 → T004 (red) → T005-T008 → US1 → US2 → US3 → US4 → Polish. US2-US4 share src/mgl/harmony.cpp so run sequentially; T005, T016, T017 are parallel.

## Implementation Strategy

MVP = US1 + US2 (resolvable progressions with exact lock boundaries); US3 delivers the acceptance criterion; US4 completes scope.

## Phase 8: Convergence

- [X] T019 Record the measured 1024-bar realization time against the plan's 50 ms Debug target in .autonomy/evidence/MG-152/performance.log and justify the lenient 2000 ms test threshold (shared-machine jitter) per plan: Performance Goals (partial)

## Follow-up 2026-12-03: research mismatch item 10 (C08), MODULATE writes song key changes

- [x] T020 The MGL compiler turns the realized key in force into the song key map: a `Composition::keyChanges` entry at
  the score bar of each chord span whose key differs from the one before (the return to the plan KEY when a
  progression cycles included; a change at score bar 0 sets the song key). It runs after generation, so notes never
  depend on it; MIDI key signature meta, MusicXML `<key>` and the project key map follow from `keyChanges`. The
  `mgl.compile.unrealized` note for modulations is gone. Plans without MODULATE are byte-identical; the one moved pin
  is corpus exercise ex04_modulation (previous hash and reason kept in corpus.json; the previous bytes are reproduced
  without the key change by core.mgl_modulate_key). Tests: test_mgl_compiler (modulateWritesScoreKeyChanges,
  unrealizedHarmonyIntents), core.mgl_modulate_key, test_mgl_corpus. Evidence:
  .autonomy/evidence/MG-152/fix-item10-rest-red.log, fix-item10-rest-green.log. spec.md/plan.md unchanged (follow-up
  note only).
