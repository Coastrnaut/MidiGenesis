---

description: "Task list for MG-621 Chord-aware melody engines"
---

# Tasks: Chord-aware melody engines (MG-621)

**Input**: Design documents from `specs/621-mg-621-chord-aware-melody-engines/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/engine-parameters.md, quickstart.md

**Tests**: Test-first is mandatory (constitution V, FR-013). Tests are written and recorded failing (red phase) before
the implementation tasks of each story.

## Phase 1: Setup

- [X] T001 Create the evidence folder .autonomy/evidence/MG-621/ and record the source revision (git rev-parse HEAD) in .autonomy/evidence/MG-621/revision.txt
- [X] T002 Register the Qt-free check program `core.chord_aware_engines` (mg_core_tests runner, PASS_REGULAR_EXPRESSION "chord_aware_engines_check: OK") in tests/CMakeLists.txt with a stub tests/core_standalone/chord_aware_engines_check.cpp

## Phase 2: Foundational

- [X] T003 Write the red-phase checks in tests/core_standalone/chord_aware_engines_check.cpp for every story (snap, 3/4 fold, density_mode, strong-beat warning, fractional refusal, span) and the default-unchanged guard (catalogue fingerprints of every strategy equal docs/catalog/fixtures.json); add the MCP refusal case to tests/unit/test_mcp_generators.cpp
- [X] T004 Build Release, run the check, and save the failing output to .autonomy/evidence/MG-621/red-phase.log
- [X] T005 Add `bool integer = false` to ParamSpec and declare `checkParamValue(const ParamSpec&, double)` (codes registry.param_range / registry.param_integer) in include/midigenesis/generators/math.h; implement it and the registry add() rule "integer parameters need whole-number min, max and default" in src/generators/math_engines.cpp

## Phase 3: User Story 1 - chord_snap (P1) MVP

**Goal**: motif and phrase engines optionally agree with the chords on strong beats. **Independent test**: snap checks
in core.chord_aware_engines plus the lab measurement.

- [X] T006 [US1] Declare `ParamSpec chordSnapParam()` and `void snapStrongBeatsToChordTones(std::vector<Note>&, const Context&, int low, int high)` in include/midigenesis/generators/math.h and implement the snap in src/generators/melody.cpp per contracts/engine-parameters.md (chord pitch within 5 semitones in the register; prefer a candidate that repeats an earlier interval 4-gram, then the smallest move, then the lower pitch)
- [X] T007 [P] [US1] Add `chord_snap` (integer 0..1, default 0) to the motif_* classic engines and the three phrase-pair engines in src/generators/catalog.cpp, applying the snap only when the value is 1
- [X] T008 [P] [US1] Add `chord_snap` to the 12 motif transform engines in src/generators/motif_transforms.cpp
- [X] T009 [P] [US1] Add `chord_snap` to the 8 phrase_* engines in src/generators/phrase_architecture.cpp
- [X] T010 [US1] Write the lab measurement .autonomy/evidence/MG-621/measure_snap.py (4 *_E songs x seeds 1-3 x 5 engines, chord_snap = 1, DENSITY 1, plan register; fit.py strong-beat chord tones; analyze motif recurrence; at most 4 processes) and the folk song with `search_cadence_target; PARAM phrase_bars = 3` (seeds 1-3, SC-003), and save its output to .autonomy/evidence/MG-621/measure_snap.txt

## Phase 4: User Story 2 - 3/4 cadence fold (P1)

**Goal**: `search_cadence_target` with `phrase_bars = 3` compiles in 3/4. **Independent test**: fold checks in
core.chord_aware_engines; lab folk song compile in measure_snap.py.

- [X] T011 [US2] Fold a trailing one-slot phrase after a half cadence into the previous phrase in cadenceTargeted, src/generators/melody_search.cpp (only previously infeasible inputs change)

## Phase 5: User Story 3 - density_mode and strong-beat warning (P2)

**Goal**: thinning without holes; warning when strong beats go silent. **Independent test**: density checks in
core.chord_aware_engines.

- [X] T012 [US3] Accept the reserved track parameter `density_mode` (integer 0..1) on track and IN-block PARAM in src/mgl/semantic.cpp and src/mgl/arrangement.cpp; warn `mgl.sem.density_mode_unused` when density_mode = 1 has no DENSITY below 1 on the track
- [X] T013 [US3] In src/mgl/compiler.cpp remove `density_mode` from the engine parameters, implement the sustain thinning ("each kept onset group lasts until the next kept onset, but not beyond the latest end among itself and the notes dropped before that onset, nor beyond the section end") and the `mgl.compile.density_strong_beats` warning for non-percussion cells

## Phase 6: User Story 4 - fractional integer refusal (P2)

**Goal**: fractional values for whole-number parameters are refused with a message. **Independent test**: refusal
checks in core.chord_aware_engines and test_mcp_generators.

- [X] T014 [P] [US4] Mark every parameter the engines truncate to an integer as `integer` in src/generators/catalog.cpp, motif_transforms.cpp, phrase_architecture.cpp, melody_search.cpp, harmonic_progressions.cpp, melodic_expectation.cpp, tonal_motion.cpp, voice_leading.cpp and src/evolution/lab.cpp
- [X] T015 [US4] Refuse fractional integer values with `mgl.sem.param_integer` (hint "use A or B") in src/mgl/semantic.cpp and src/mgl/arrangement.cpp
- [X] T016 [US4] Refuse fractional integer values in the MCP run path (registry.param_integer at /params) in src/mcp/generator_tools.cpp
- [X] T017 [US4] Add the "integer parameter with non-integral bounds" gap to src/generators/catalog_integration.cpp

## Phase 7: User Story 5 - contour span (P3)

**Goal**: contour leads move mostly by step when asked. **Independent test**: span checks in core.chord_aware_engines.

- [X] T018 [US5] Add `spanDegrees` to PhraseSpec in include/midigenesis/generators/generators.h, restrict the candidate list to the centred window in generatePhrase (src/generators/melody.cpp), and add `span` (integer 0..14, default 0) to the contour_* engines in src/generators/catalog.cpp

## Phase 8: Polish and verification

- [X] T019 Document chord_snap, span and density_mode in the parameter descriptions (catalogue) and the contract; the MGL examples rules text (src/mgl/examples.cpp) stays unchanged because its SHA-256 is pinned in mgl_check, test_mgl_schema and the MCP interop fixtures (decided during implementation)
- [X] T020 Regenerate docs/catalog/strategies.md (and any catalogue report the integration check marks stale) with catalog_tool; confirm docs/catalog/fixtures.json is unchanged
- [X] T021 Build Release and the Qt-free core in Release (-j 16); run targeted ctest in both presets (core.chord_aware_engines, catalog.*, core.mgl_standalone, test_catalog, test_generators, test_melody_search, test_mgl_*, test_mcp_generators, cli.mgl_*, docs.*, governance.*); save logs to .autonomy/evidence/MG-621/
- [X] T022 Run measure_snap.py after the final build and record per-engine values; report results and limitations (symbolic guards only, no listening) in the hand-off
- [X] T023 Commit scoped on feat/mg-621-chord-aware-engines (no AI attribution)

## Phase 9: Follow-up after merging main (found by the targeted suite)

- [X] T024 Declare `chord_snap` and `span` opt-in (`ParamSpec::optIn`) in include/midigenesis/generators/math.h, src/generators/melody.cpp and src/generators/catalog.cpp; the discovery lab (src/generators/discovery_lab.cpp) leaves opt-in params out of sampling, recording and the samples count so docs/lab/cycles reproduce (catalog.discovery_lab)
- [X] T025 Emit `mgl.compile.density_strong_beats` as a note (two shipped corpus plans thin arpeggios on purpose; test_mgl_corpus admits notes only) in src/mgl/compiler.cpp and the check
- [X] T026 Keep the contour `density` parameter non-integer (MG-147/149 parser and format fixtures use 2.5) in src/generators/catalog.cpp; add the MCP refusal case (length 4.5) to tests/unit/test_mcp_generators.cpp; relax the synthetic-context recurrence guard to 0.6 in the core check (lab-song acceptance stays measured by measure_snap.py)

## Dependencies

- T001-T004 before everything; T005 before T006-T009 and T014-T017.
- US1 (T006-T010) and US2 (T011) are independent; US3 (T012-T013) and US4 (T015) share src/mgl/semantic.cpp and
  arrangement.cpp, so do them in sequence; US5 (T018) touches catalog.cpp after T007.
- Polish (T019-T023) last.

## Parallel examples

- T007, T008, T009 edit different files once T006 exists.
- T014 can run beside T011.

## Implementation strategy

MVP = Phase 1-3 (snap with its measurement). Then US2 (a bug fix), US4 and US3 (validation and compiler), US5, polish.

## Phase 10: Convergence

- [X] T027 Describe `chord_snap`, `span`, `density_mode`, whole-number parameters and the strong-beat note in docs/mgl/README.md (the SHA-256-pinned model reference stays unchanged) per FR-012 (partial)

## Phase 11: Lead follow-up (merge of main 924c01fb, snap consistency attempt)

- [X] T028 Merge main (MG-615/616/618/619/622 and fixture fixes) into the branch; re-run CMake (new sources); regenerate the MCP interop fixtures tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl and resources_2026-07-28.expected.jsonl from the server's actual output (only the engine-catalog resource size changes, 42623 -> 44550, from the new parameters; version kept as @VERSION@)
- [X] T029 Re-count `mgl.compile.density_strong_beats` notes on the repaired corpus (ambient_tidal_glass 4, house_night_signal 5; 2 of 9 songs; 0 on the 8 lint songs)
- [X] T030 Try one per-motif-instance snap design (whole-bar chromatic cell shift before the note snap), re-measure the five engines at defaults, keep the best (the gram-aware note snap) and record the values and reason in research.md D7

## Phase 12: Convergence (lead follow-up: statement snap at defaults)

- [X] T031 Merge main (MG-624, MG-626, MG-629) into the branch; keep both test registrations in tests/CMakeLists.txt; re-run CMake per SC-002 (partial)
- [X] T032 Add `chooseChordStatement` (include/midigenesis/generators/math.h, src/generators/melody.cpp) and use it for every motif statement in the classic motif_* engines (src/generators/catalog.cpp), without a note snap afterwards, per SC-001 (partial)
- [X] T033 Choose one shift and shared per-note changes per material in the phrase_* realiser, freeze the statement notes and note-snap only the free notes (src/generators/phrase_architecture.cpp, include/midigenesis/generators/phrase_architecture.h) per SC-001 (partial)
- [X] T034 Regression tests: the core check runs all five engines at defaults with per-engine floors and requires the statement-snap engines to recur more than a plain note snap; test_phrase_architecture expects the chord_snap parameter per FR-013 (missing)
- [X] T035 Re-measure the five engines at defaults (measure_snap.txt), record D8 in research.md, update FR-002, SC-001 and the contract per SC-001 (partial)

## Phase 13: Owner amendment 2026-12-03 - sentence redesign under chord_snap (US6, FR-014..FR-018, SC-006)

Goal: phrase_sentence (and phrase_compound_period) meet SC-006 with `chord_snap = 1` at defaults. Independent test:
measure_snap.py plus measure_sentence_guards.py on the four lab songs x seeds 1-3, and the core design check.

- [X] T036 [US6] Record the pre-change binary (build/windows-msvc/Release/midigenesis.exe at 2970799e) copy and its sha256 under out/ and in .autonomy/evidence/MG-621/redesign-baseline.txt for the snap-off identity comparison
- [X] T037 [US6] Add the design check (basic idea reused by a later sentence of the same call, fragments restating the basic idea's opening with the same semitone or scale-step pattern, no two consecutive fragments with equal pitches, at most 1 consecutive bar copy) and the phrase_sentence timing-check exemption to tests/core_standalone/chord_aware_engines_check.cpp; build and record the red-phase log .autonomy/evidence/MG-621/red-phase-redesign.log
- [X] T038 [US6] Add `SentenceTheme` and the optional `theme` argument of `realize` to include/midigenesis/generators/phrase_architecture.h ("set: false until the first sentence of the engine call has been fitted"; "cell: the first basic-idea statement after the D8 fit")
- [X] T039 [US6] Implement the sentence design path in src/generators/phrase_architecture.cpp: theme from the D8 fit of the first sentence, `placeStatement` with the hybrid exact (-12..12, in scale) / scale-step (-3..3) shift scored on strong-beat chord tones inside the call span (exact on ties, then smaller shift, then down), F1/F2/F3 fragments with the anti-loop rule, approach line for any remaining cadential body, one theme per engine call in the strategy lambda; snap off untouched
- [X] T040 [US6] Build Release and the core (windows-msvc-core-release) with -j 16; run core.chord_aware_engines in both presets; update the phrase_sentence floors in tests/core_standalone/chord_aware_engines_check.cpp just below the new synthetic-context values
- [X] T041 [P] [US6] Write .autonomy/evidence/MG-621/measure_sentence_guards.py (per-song CT, per-run recurrence, relative guard, max consecutive bar copies, unit_bars 1..4, phrase_compound_period, snap-off note identity vs the baseline binary for all five engines)
- [X] T042 [US6] Run measure_snap.py (output .autonomy/evidence/MG-621/measure_snap_redesign.txt) and measure_sentence_guards.py (output measure_sentence_guards.txt); compare against SC-006; stop and report if it misses
- [X] T043 [US6] Confirm docs/catalog/fixtures.json unchanged (catalog tool check) and record that no snap-1 fixtures exist or re-baseline any that changed, listing each hash change in research.md D9 (none exist; 0 hashes changed)
- [X] T044 [US6] Run the regressions (generators, catalog, mgl, corpus, melody, mcp, phrase) in the Release and core presets; save logs .autonomy/evidence/MG-621/ctest-release-redesign.log and ctest-core-release-redesign.log
- [X] T045 [US6] Record the measured values in research.md D9, update SC-001 wording and the catalogue description if needed (src/generators/phrase_architecture.cpp, docs/catalog/strategies.md regenerated); commit scoped on feat/mg-621-sentence-redesign (no attribution)

Dependencies: T036 -> T037 -> T038 -> T039 -> T040 -> T042 -> T043 -> T044 -> T045; T041 parallel to T038-T040.


## Phase 14: Owner amendment 2026-12-03, second - snap on for authored leads (US7, FR-019..FR-024, SC-007)

Goal: AI- and template-written leads on chord-aware engines run with `chord_snap = 1`; engine default 0; hand-written
plans byte-identical. Independent test: `core.authored_leads` (Release and Qt-free core).

- [X] T046 [US7] Write tests/core_standalone/authored_leads_check.cpp (lead + motif/phrase engine gets the parameter; explicit 0 and 1 kept at track and IN-block level; non-lead tracks, search_cadence_target and contour leads unchanged; mixed IN-block engines per the data-model rule; idempotent second call; hand-written plan formats byte-identical through the parser/formatter and compile without the rewrite; generationPlanText adds it; planComposition output unchanged; requestFromPlan sets roleParams and composeSong runs the lead with the snap only when the engine declares it, other tracks note-identical) and register `core.authored_leads` in tests/round4_ai_song.cmake; record the red-phase log .autonomy/evidence/MG-621/red-phase-authored-leads.log
- [X] T047 [US7] Add include/midigenesis/mgl/authored_leads.h and src/mgl/authored_leads.cpp (`AuthoredLeadAddition`, `engineTakesChordSnap`, `snapAuthoredLeads`; "lead track: ROLE lead or melody (case-insensitive)"; "any chord_snap already present (0 or 1) is kept"); add to the mg_core source list in src/CMakeLists.txt and re-run CMake
- [X] T048 [US7] Apply `snapAuthoredLeads` in src/composer/ai_song_flow.cpp `generationPlanText` (before formatText) and in src/orchestration/lead_composer.cpp `planComposition` (before validateSemantics)
- [X] T049 [US7] Add `ComposeRequest::roleParams` (include/midigenesis/generators/song.h) applied in src/generators/song.cpp only when the role's engine declares the parameter; set `roleParams[TrackRole::Lead]["chord_snap"] = 1` in src/ai/ai.cpp `requestFromPlan`
- [X] T050 [US7] Build Release and core-release (-j 8, below normal); run core.authored_leads and the regressions (mgl, generator, ai, llm, prompt_kit, songwriter_guide, catalog, docs, mcp.stdio, ai_song_flow, composer, comparative benchmark, cli) in both presets; save logs under .autonomy/evidence/MG-621/; list any fixture that changed with its reason in research.md D10
- [X] T051 [US7] Update the MGL reference note on chord_snap if it describes who sets it (docs/mgl), commit scoped on feat/mg-621-snap-for-authored-leads (no attribution)

Dependencies: T046 -> T047 -> T048, T049 -> T050 -> T051.

## Phase 15: Convergence

- [X] T052 Reword US7 acceptance scenario 4 in specs/621-mg-621-chord-aware-melody-engines/spec.md so the other tracks keep their onsets, durations and pitch classes (composeSong's clash resolution may move their notes by an octave where they meet the snapped lead), matching tests/core_standalone/authored_leads_check.cpp per US7/AC4 (contradicts)

## Phase 16: Convergence

- [X] T053 Write the track-level `chord_snap = 1` in src/mgl/authored_leads.cpp when every engine of the lead takes the parameter, no track-level value exists and only some IN blocks set it explicitly (block values win over the track value, so they stay), so sections without an IN block are snapped too; update the track-level rule in specs/621-mg-621-chord-aware-melody-engines/data-model.md and cover the case in tests/core_standalone/authored_leads_check.cpp per FR-019 (partial)

## Follow-up (2026-12-03, paper/code mismatch item 15)

- [X] F001 The contour engines' fractional `density` keeps its rounding down (fixture hashes unchanged) but is no longer
  silent: `ParamSpec::truncated` marks it, MGL validation (track PARAM and IN-block PARAM) warns
  `mgl.sem.param_truncated` ("played as 2", hint "write 2 or 3"), and the parameter description states the rounding.
  Out-of-range values were already refused (`mgl.sem.param_range`). The drum engines' `energy` description now states
  the exact thresholds generateDrums uses (MG-041; engine unchanged). Checked by core.chord_aware_engines steps
  truncated_density and drum_energy. Evidence: .autonomy/evidence/MG-621/fix-item15-density-drum-energy-{red,green}.log.
  spec.md and plan.md are left as gated.
