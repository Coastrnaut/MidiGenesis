# Tasks: Rhythm guide, swing and kick/bass accents (MG-1063)

**Input**: Design documents from `specs/1063-mg-1063-rhythm-guide-swing-accents/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/rhythm_guide.md

**Tests**: requested by the spec (hand tables, pinned hashes); written before the product code.

## Phase 1: Setup

- [X] T001 Add the test program registration `core.rhythm_guide` (mg_core_tests runner, PASS regex `rhythm_guide_check: OK`, TIMEOUT 300) in tests/rhythm_guide.cmake and include it from tests/CMakeLists.txt
- [X] T002 Create tests/core_standalone/rhythm_guide_check.cpp with a `--print-baseline` mode that prints SHA-256 of `writeSmf(compositionToSmf(composeSong(req)))` for presets synthwave, progressive_trance, techno, jazz, progressive_rock x seeds 1, 7 (default request otherwise)

## Phase 2: Foundational (blocking)

- [X] T003 Build the slot and run `rhythm_guide_check --print-baseline` BEFORE any product edit; pin the 10 hashes in rhythm_guide_check.cpp (parity section) and record the run in specs/1063-mg-1063-rhythm-guide-swing-accents/evidence/baseline.txt
- [X] T004 Declare RhythmGuide, GuideOnset, GuidedBassControls, makeRhythmGuide, guidedBass, swingNotes and kGuidedBassId/Version ("bi_kick_guided", 1) in include/midigenesis/generators/rhythm_guide.h (data model: span "half-open, 0 <= start < end", controls "0..1", defaults energy 0.5, space 0.25)

## Phase 3: User Story 2 - Swing (P1)

**Independent test**: hand tick table at 480 PPQ.

- [X] T005 [US2] Write the swing section of rhythm_guide_check.cpp: table 0/240/480/720 -> 0/320/480/800 at ratio 2/3, ratio 0.6 -> 288, durations keep ends, refusals `rhythm.swing_ratio` (0.49, 0.76) and `rhythm.bad_tick` (start -1), planted wrong conversion (beat taken as 240) differs from the table
- [X] T006 [US2] Implement swingNotes in src/generators/textures/rhythm_guide.cpp (time-map beat per bar, onset exactly beat/2 into a beat moves to beat start + round(beat x ratio); end kept when after the new start, else duration kept)

## Phase 4: User Story 1 - Guide and guided bass (P1)

**Independent test**: hand kick pattern over 2 bars at 480 PPQ.

- [X] T007 [US1] Write the guide section: accent rule (beat onset or velocity >= 100), refusals bad_span, bad_tick, empty, span_mismatch, bad_control, infeasible (1 bar; register 14)
- [X] T008 [US1] Write the guided-bass section: every accented kick has a bass onset at the same tick, at least one complementary off-beat per bar at default controls, bass onset set != kick onset set, determinism (same seed twice), local response (added kick at bar 2 beat 2 changes only bar-2 bass events, a shared onset appears there); edge cases: kick on the last tick of the span (bass duration >= 1, ends at the span end) and two kicks 60 ticks apart (both shared, no bass overlap)
- [X] T009 [US1] Implement makeRhythmGuide and guidedBass (bi_kick_guided/1) in src/generators/textures/rhythm_guide.cpp, reusing the bass-interaction pitch rules (nearest chord root, chord tone within 7) through helpers exposed in include/midigenesis/generators/bass_interaction.h without changing the six strategies
- [X] T010 [US1] Declare KickBassRelationship and kickBassRelationship in include/midigenesis/analysis/rhythm_relationship.h and implement in src/analysis/rhythm_relationship.cpp (shared, complementary, kickAccents, identical; findings `rhythm.accent_displaced` hard/violated with extra distance_ticks, window 1..(beat/2 - 1); `rhythm.identical_rhythm` advisory)
- [X] T011 [US1] Write the relationship section: hand composition with kick and bass, planted displaced accent (kick 1 tick after the bass accent) -> exactly one displaced finding with bar/beat location; identical rhythms -> one advisory finding; print the paired SMF hashes

## Phase 5: User Story 3 - Energy and space (P2)

- [X] T012 [US3] Write the energy/space section: same guide and seed, (0.2, 0.6) vs (0.9, 0.0): driving has strictly more onsets and higher mean velocity; inputs (kick notes, time map) unchanged

## Phase 6: User Story 4 - Coordinated song route (P1)

- [X] T013 [US4] Add `bool coordinatedKickBass = false;` to ComposeRequest in include/midigenesis/generators/song.h
- [X] T014 [US4] Implement the coordinated branch in src/generators/song.cpp: generation order Drums before Bass when the flag is on (output track order unchanged), per-section guide from the generated drum notes, guidedBass on the `<track>#<si>` substream, fallback to the role engine with report note `section <label>: coordinated bass fell back to <engine> (<code>)`, bass timing humanization off (timing 0, velocity/gate kept), report note `coordinated kick-bass route`; flag off = untouched code path
- [X] T015 [US4] Write the coordinated section: synthwave with the flag, every shared bass onset equals a final kick onset in each section with both roles; track order/names equal to the default; repeated seed byte-identical; explicit sections where the drums are silent in one section (energy below the Drums min energy) -> that section's bass comes from the role engine and the report holds the fallback note; parity section re-checks the 10 pinned hashes with the flag absent

## Phase 7: Polish

- [ ] T016 Build, run `core.rhythm_guide`, `^(governance|docs)\.` and the generator/song/engine areas (`bass|song|engine|golden|generator`) through the tokens; save logs under specs/1063-mg-1063-rhythm-guide-swing-accents/evidence/
- [ ] T017 Run quickstart.md and tick tasks

## Dependencies

T001-T003 first (baseline must precede any product edit). T004 before T006/T009. US2 and US1 independent after T004; US3 after T009; US4 after T009 and T010. Polish last.

## Parallel examples

T005 and T007 (test sections) can be written together; T010 (analysis file) parallel to T006 (generators file).

## Implementation strategy

MVP = US2 + US1 (guide, guided bass, swing, diagnostic); then US3 controls; then the opt-in US4 route with the parity pins.

## Phase 8: Convergence

- [ ] T018 Extend the coordinated case in tests/core_standalone/rhythm_guide_check.cpp to a preset with a non-straight groove (jazz) and assert that every final bass onset placed on a guide onset still equals a final kick onset after groove and humanize, per FR-010 (partial)
