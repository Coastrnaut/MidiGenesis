# Tasks: Chord-beat fit, section scale fit and harmony-relative themes (MG-2592)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/relative-follow.md
**Feature CTest regex**: `^backlog\.r8_319\.ac0[1-4]$` (ac01 = US1 chord beat, ac02 = US3 realised melody track,
ac03 = US2 section scale, ac04 = US3 RELATIVE in grammar/JSON/formatter and byte-identity); targeted with
`^core\.mgl_theme_follow$`, `^mgl\.`, `^cli\.r6_studio_adherence$`, `^core\.metric_baseline$`, `^governance\.interface_index$`
**Planted faults** (each must turn a test red):
- PF-1: chord-beat share judged against the old chord -> ac01 fails (1.0 instead of 0.0).
- PF-2: section rows read in the song key -> ac03 fails (section B below 0.7).
- PF-3: RELATIVE realised as TRANSPOSE -> ac02 fails (C instead of C# over A major).
- PF-4: RELATIVE word dropped by the formatter or JSON -> ac04 round trip fails.
- PF-5: MG-620 behaviour (no new fields, no mode) -> all four fail.

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/mg2592_harmony_relative_check.cpp (argument ac01..ac04, prints "mg2592_harmony_relative_check: OK") and register it in tests/core/CMakeLists.txt after `core.mgl_theme_follow` (line ~41): `mg_test_program(mg_core_tests mg2592_harmony_relative_check core_standalone/mg2592_harmony_relative_check.cpp)`, `target_link_libraries(... PRIVATE mg_core)`, `mg_apply_flags(...)`, four `add_test(NAME backlog.r8_319.ac0N ...)` with PASS_REGULAR_EXPRESSION and TIMEOUT 300; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) if governance asks.

## Phase 2: Foundational

- [ ] T002 [P] Declare `ChordBeatFit` and `SectionScaleRow` (data-model.md: "chord_beat_chord_tones (6 decimals | null), chord_beat_changes (int >= 0), chord_beat_reason (null | "no note at any chord change" | "no chord map")"; sections with first_bar/last_bar 1-based, key, key_source) and `chordBeatAndSectionScaleFit(const Composition&, const HarmonicSettings&)` in include/midigenesis/analysis/chord_beat_fit.h (new, Qt-free).
- [ ] T003 [P] Add `Relative` to `enum class FollowMode` in include/midigenesis/mgl/ast.h:197 and document it in the contract comment of include/midigenesis/mgl/theme_follow.h.

## Phase 3: User Story 1 - fit at the chord beat (P1)

- [ ] T004 [US1] Write ac01: chords change on beat 2 of every bar; the melody holds a chord tone of the old chord across each change and plays chord tones on beat 1 -> `chord_beat_chord_tones` 0.0, `strong_beat_chord_tones` 1.0 unchanged; a track with no note at any change -> null "no note at any chord change"; no chord map -> null "no chord map" (PF-1, PF-5).
- [ ] T005 [US1] Implement the chord-beat share in src/analysis/chord_beat_fit.cpp (new): change ticks = start of each chord event after the first whose root or pitch-class set differs from the previous; a change counts when a note starts at or sounds across it; chord tones as `melodyChordFitByTrack` (pitch classes plus root + tension for each `HarmonicSettings` tension); same track set and order as `melodyChordFitByTrack`.
- [ ] T006 [US1] Add `chord_beat_chord_tones`, `chord_beat_changes`, `chord_beat_reason` to each row of the chord_fit block in src/analysis/adherence/adherence_instrument.cpp (~519-556) without touching existing fields; add them to the chord_fit description in src/cli/studio/studio_adherence.cpp (~135).

## Phase 4: User Story 2 - in scale for the section's key (P1)

- [ ] T007 [US2] Write ac03: C major song, KEY_CHANGE to E major at section B, melody in B uses G# and C# -> `sections[B].tracks[melody].in_scale_time` 1.0 with key "E major" and key_source key_change, the song-level `in_scale_time` field unchanged (its value counts G# and C# as out of the C major scale); a one-key song gives section rows equal to the song-key share; a song without sections gives the 8-bar windows (PF-2).
- [ ] T008 [US2] Implement section rows in src/analysis/chord_beat_fit.cpp from `sectionCadencesLocalKey(c)` (include/midigenesis/analysis/section_cadence.h): per section the key, keySource (via `sectionCadenceKeyName`) and per track the duration share of notes starting inside the section that are in that key's scale; null for a track with no note in the section.
- [ ] T009 [US2] Add the `sections` array to the chord_fit block in src/analysis/adherence/adherence_instrument.cpp and its description in src/cli/studio/studio_adherence.cpp.

## Phase 5: User Story 3 - harmony-relative theme (P2)

- [ ] T010 [US3] Write ac02: theme C-E-G-A, `FOLLOW HARMONY main RELATIVE`, harmony | A | G7 | -> compiled melody bars A C# E F and G B D E; TRANSPOSE on the same plan gives A C E F (diatonic steps C->A) (compared in the test); a seventh role over a triad lands on the root an octave up; a note over no chord stays; a locked note keeps its pitch (PF-3).
- [ ] T011 [US3] Realise `FollowMode::Relative` in `followHarmony` (src/mgl/theme_follow.cpp:95) per plan.md design notes (reference = start-key tonic triad plus diatonic seventh; role -> same role of the sounding chord nearest the role octave; step -> k key-scale steps, or s semitones when out of scale, above the preceding realised role note; fold 0..127; starts, durations, velocities and motif ids kept).
- [ ] T012 [US3] Write ac04: parse `FOLLOW HARMONY main RELATIVE`, JSON round trip `"mode":"relative"`, formatter prints ` RELATIVE`; the MG-620 pre-repair fixture (tests/fixtures/round5/pre-repair/) and every existing plan without RELATIVE compile byte-identically (PF-4).
- [ ] T013 [US3] Accept RELATIVE in src/mgl/parser.cpp (~1419; expected text "SNAP, TRANSPOSE or RELATIVE after the followed harmony name"), src/mgl/ast_json.cpp:637 and :982, src/mgl/format.cpp:271; name RELATIVE beside SNAP and TRANSPOSE in src/mgl/directives.cpp:780-812 and the guide text in src/mgl/examples.cpp:244.
- [ ] T014 [US3] Add RELATIVE to docs/mgl/grammar/mgl-1.ebnf:438 (`follow_mode`), docs/mgl/grammar/mgl-1.grammar.json:1303, the enum in docs/mgl/mgl-1.schema.json:58 and a line in docs/mgl/grammar/versioning.md (additive MGL 1 word).

## Phase 6: Polish

- [ ] T015 Regenerate tests/resources/generated/reference/interfaces/interface-index.json and any MGL grammar golden the governance checks name; run the targeted tests through the test pool (quickstart.md) and `^core\.metric_baseline$`; record no registry row and no metric value changed.

## Dependencies

T001 -> T002/T003. US1 (T004-T006) and US2 (T007-T009) need T002; US3 (T010-T014) needs T003. US1/US2 and US3 are independent (split lines). T015 last.

## Parallel examples

T002 with T003; US1/US2 (analysis files) alongside US3 (mgl files) by two agents if split.

## Implementation strategy

MVP = US1 + US2 (MG-2592a, about 1.5 h). MG-2592b = US3 (about 2.5 h). Nothing needs a research ruling.

## Phase 7: Convergence

- [ ] T016 Name RELATIVE beside SNAP and TRANSPOSE in the MGL guide text (src/mgl/examples.cpp:245-246, still "FOLLOW HARMONY [name [SNAP|TRANSPOSE]]") and in the FOLLOW directive messages (src/mgl/directives.cpp:807, :812), with a test that checks the guide line, per FR-004 and T013 (partial)
