# Tasks: Located harmony and cadence checkers (MG-753)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cadence-checker-api.md, quickstart.md in
`specs/753-mg-753-located-harmony-and-cadence-checkers/`.

**Tests**: required (constitution V, preamble S5). Each test task is written before the code it guards and must fail
(not link, or report FAIL) before that code exists. Named tests: `core.r6_theory_cadence_checker`,
`core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller`.

**Independence rule B5 (binding, spec FR-017)**: no task opens scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) or the reading-decisions or
adjudication sections of MG-728's protocol and spec; the reference is used only through its `check` CLI (T026).

**Gate before T001**: MG-728 and MG-736 reported done; `git merge main` committed; MG-728 contracts/reference-cli.md
and MG-736 contracts/key-estimate-api.md re-read; any difference fixed in spec/plan first (spec divergence note).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge main (finish and commit the merge at once), re-read the two predecessor contracts, record the merge sha and any contract difference in specs/753-mg-753-located-harmony-and-cadence-checkers/plan.md `Known issues`
- [X] T002 Create the declarations-only header include/midigenesis/theory/checkers_harmony.h exactly as contracts/cadence-checker-api.md (SpanLabelOptions with `coverageFloor = 2.0 / 3.0`, SpanLabel, CadenceOptions, CadenceModeReport, CadenceResult, labelSpan, checkCadencesChordMap, checkCadencesRealised, checkCadencesRealisedWithKey, checkCadences, toJson), no definitions yet

## Phase 2: Foundational (test support shared by all stories)

- [X] T003 Write tests/r6/theory/cadence/cadence_support.h: load an MG-725 `mg.theory.notes/1` file (tests/r6/theory/fixtures/dev/*.notes.json) into a Composition (one track per voice in role order, track name = voice name, chord map from `chords` with roman/root/pitch classes, key from `key`, PPQ 480 4/4) plus its `phrase_ends` and declared voice order, and load the paired label.json `expected` findings; helpers: frozen matching (rule id, subtype, voices, tick, iac_reason, none_reason), list of the 31 dev cadence passages (`cd.*`, `hn.cadence_*`, `we-11a`..`we-11g`, failing when the count is not 31), R6-004 song loader (tests/fixtures/r6/main/songs/*.mgl via the MGL compiler, failing when not 24); written only from the MG-725 notes format and label files
- [X] T004 Register the three programs in tests/core/CMakeLists.txt beside core.r6_theory_fixtures_load (`mg_test_program(mg_core_tests ...)`, link mg_core, `add_test` names `core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes`, `core.r6_theory_chord_labeller` with arguments tests/r6/theory/fixtures/dev, tests/fixtures/r6/main/songs and tests/r6/theory/cadence; PASS_REGULAR_EXPRESSION `<program>: OK`), then re-run `cmake --preset windows-msvc`

**Checkpoint**: header and test support exist; the three programs do not link yet.

## Phase 3: User Story 3 - Notes-to-chord labeller that never guesses (Priority: P1) (built first: US1 and US2 need it)

**Goal**: `labelSpan` names the planted roman on every unambiguous span and answers `unlabelled` with a reason otherwise.

**Independent Test**: `core.r6_theory_chord_labeller`.

- [X] T005a [P] [US1] Write tests/r6/theory/cadence/classifier-table.json (FR-021, red-team M4): one constructed passage per frozen §11 row and reason with its expected finding: PAC; IAC `inversion`, `soprano_not_tonic`, `no_top` (tf - 1 fallback and no top at all), `leading_tone_chord` (viio -> I, viio7 -> I), multi-reason `inversion` + `soprano_not_tonic`; V7 -> I; DC V -> vi, V7 -> vi, minor V -> VI; PC IV -> I, iv -> i; HC; none `v7_final`, inverted V7 final (`v7_final`), `inverted_v_final`, `v_to_iv` (V -> IV, V -> iv), `other` (tonic pedal under V -> I, viih7 -> I); final I6; bass none at a span onset; minor v -> i (`unknown_chord`); merged penultimate with a bass change inside; voice crossing at the phrase end
- [X] T005b [P] [US1] Write tests/r6/theory/cadence/realised-spans.json (FR-024, red-team B1): driving eighth-note bass under V -> I; cadential six-four I64 -> V -> I over a held G bass; both with every onset shifted by +-5, +-15 and +-30 ticks; a next-section attack 5 ticks before the section end; each with expected harmonic spans and findings
- [X] T005 [P] [US3] Write tests/r6/theory/cadence/ambiguous-spans.json: planted spans with expected answers (data-model.md shape `{id, key, notes, span, expected {status, roman|null, reason|null}, why}`): empty span (`empty`), open fifth C-G (`no_template`), chromatic cluster of 12 equal pitch classes (`low_coverage`), C fully diminished seventh in C major over an F bass (`tie`), C augmented triad over a D bass (`tie`), an applied dominant D-F#-A-C in C major (status `unknown`), plus labelled controls: cadential six-four G-C-E-G over G bass in C major (`I`), inverted viio7 D-F-Ab-B in C minor over D bass (`viio7`), and the passing-tone controls (red-team M3) I + passing A (`I`, not Am7), IV + passing D (`IV`, not ii7), V + passing F (`V`, not V7)
- [X] T006 [US3] Write tests/r6/theory/cadence/chord_labeller_check.cpp (test-first): for each of the 31 dev passages, the merged chord-map penultimate span (ending at the phrase end) and final span (starting there) labelled with the construction key give the planted roman (62 spans, 100%, no exception list; print each failure); every ambiguous-spans.json entry gives its expected status, roman and reason; the we-11f final span gives I (real non-chord tone; spec US3 scenario 5); the passing-tone controls give the triad (US3 scenario 6); deterministic weights (integer ticks per pitch class, order 0..11); prints `chord_labeller_check: OK`
- [X] T007 [US3] Implement labelSpan in src/theory/checkers_harmony.cpp per FR-007 and plan Labeller: nine qualities x 12 roots, eligibility root + third (+ seventh for seventh chords), the seventh-superset rule (added pitch class sounding more than half the span, or at the span onset for at least one beat; red-team M3), coverage, reason order `empty`, `no_template`, `low_coverage` (floor `coverageFloor`, default 2/3), `tie`; ties within 1e-9 broken by vocabulary then bass; naming table of plan §Labeller, anything else `unknown`; percussion (channel 9) excluded
- [X] T008 [US3] Build Release (build token, below-normal, -j 8) and run `core.r6_theory_chord_labeller` until it passes; commit WIP

**Checkpoint**: US3 passes on its own.

## Phase 4: User Story 1 - Cadences classified at phrase ends in both modes (Priority: P1)

**Goal**: two separate mode reports with one finding or one not-applicable entry per phrase end.

**Independent Test**: `core.r6_theory_cadence_checker`.

- [X] T009 [US1] Write tests/r6/theory/cadence/cadence_checker_check.cpp (test-first): (a) chord-map findings == label `expected` on all 31 passages scored by the shared exact-multiset rule of MG-728 contracts/reference-cli.md (481d4333; FR-020, scenario 13), no other cad.type finding; (n) every classifier-table.json row in both modes (realised with the supplied key) gives its expected subtype, iac_reason and none_reason (FR-021, scenario 11); (o) every realised-spans.json fixture gives its expected harmonic spans and findings (FR-024, scenario 12); (p) declared empty phrase_ends -> `no_phrase_end`; two section ends with the same tick -> `shared_phrase_end`; a tied notes_only key -> `no_key` detail `tied`; finding `tracks` follow the voice order (R21, R26, R25, R22) (scenarios 1, 3, 4); (b) realised findings with the construction key supplied == `expected` on all 31 (scenarios 2, 3, 4); (c) realised with `notes_only`: key source `notes_only`, key == `estimateKeyWith(c, {.mode = KeyMode::NotesOnly})`, findings == `expected` where the keys match, mismatches printed (id, both keys) and counted, never as passes (scenario 7); (d) copy without chord map -> rule-level `no_chord_map` and realised findings unchanged (scenario 5); (e) a copy with the penultimate roman replaced by `V/V` -> `unknown_chord` at that phrase end (scenario 6); (j) scope: dev passages `declared_voices`, a copy with one track made polyphonic (an added overlapping note) -> `diagnostic_polyphonic` with that track listed, and every count printed per texture (chorale, pop, worked example, product song), never pooled (scenario 10, FR-018); realised reports carry `limitations: ["appoggiatura_at_tc"]` (FR-019); (f) an empty-notes copy -> realised `no_key`, a `keyDeclared = false` copy -> chord-map `no_key` (scenario 9); (g) the 24 R6-004 songs: per mode exactly one finding or one location-level entry per section end, `unknown_phrase_end` where no tick is found, two runs byte-identical, run time logged (scenario 8, SC-005); (h) `definitions_sha256` equals tests/r6/theory/fixtures/manifest.json `definitions.sha256`; (k) a copy whose penultimate-span notes sound an applied dominant (D-F#-A-C in C major) -> realised `unknown_chord` at that phrase end (spec US3 scenario 4); (l) realised edge cases: a declared phrase end at tick 0 -> `no_penultimate`, a final span made a C-G open fifth in every voice -> `unlabelled_span` with detail `no_template` (spec Edge Cases, FR-011a); (m) every dev passage checked twice gives byte-identical reports in both modes (SC-005); (i) optional `--compare-reference <dir>` prints `reference agreement: k/31 (oracle n/a: m)` and never changes the exit code; prints `cadence_checker_check: OK`
- [X] T010 [US1] Implement the shared section 11 classifier in src/theory/checkers_harmony.cpp (row order PAC, IAC with sorted `iac_reason`, DC, PC, HC, none with `none_reason` `v7_final`/`inverted_v_final`/`v_to_iv`/`other`; evidence `family` = `cadenceName(classifyCadence(pen, fin))`)
- [X] T011 [US1] Implement checkCadencesChordMap in src/theory/checkers_harmony.cpp (FR-004, FR-010, FR-011, FR-011a): same-chord merge, vocabulary check -> `unknown_chord`, penultimate/final spans, bass and top per section 11, declared key in effect at tf, phrase ends (declared or from section ends via the chord span at E - 1), voice order (declared or mean pitch), finding objects per section 15
- [X] T012 [US1] Implement checkCadencesRealisedWithKey and checkCadencesRealised in src/theory/checkers_harmony.cpp (FR-005, FR-006, FR-009): harmonic segmentation (beat windows labelled by labelSpan, same-label runs merged, cuts at phrase ends and section boundaries, never at bass onsets; FR-006, red-team B1), final and penultimate spans from it, `unlabelled_span`/`unknown_chord`/`no_penultimate`/`no_key`, refusal `cadence.key_not_notes_only`, evidence `spans` and `labels`, `key_estimate` from the MG-736 `toJson`, `key_scope: song`, `scope`/`polyphonic_tracks` (FR-018, bass/top of a polyphonic track = its lowest/highest sounding pitch) and `limitations: ["appoggiatura_at_tc"]` (FR-019); reads only tracks, sections, time map and options
- [X] T013 [US1] Implement checkCadences (calls `estimateKeyWith(c, {.mode = KeyMode::NotesOnly})` then both modes) and canonical toJson for both report types in src/theory/checkers_harmony.cpp (sorted keys; findings by tick; not-applicable rule level first, then by tick and reason)
- [X] T014 [US1] Build Release and run `core.r6_theory_cadence_checker` until it passes; commit WIP

**Checkpoint**: US1 passes; US3 still passes.

## Phase 5: User Story 2 - The realised mode reads only the notes (Priority: P1)

**Goal**: prove chord-map and declared-key independence of the realised mode, with sensitivity checks.

**Independent Test**: `core.r6_theory_cadence_modes`.

- [X] T015 [US2] Write tests/r6/theory/cadence/cadence_modes_check.cpp (test-first against the US1 implementation): first a self-test: the comparison is applied to a test-local stand-in that returns the chord-map report under the realised name, and the test FAILs unless the comparison flags it (so the check can detect a mode that reads the chord map); then for each of the 31 passages and 24 R6-004 songs, chord-map perturbations (romans replaced by another vocabulary chord, spans shifted by one beat, map removed): realised `toJson` byte-identical (scenario 1) and the chord-map report changed at every perturbed phrase end (scenario 2); inner-voice perturbation of the final span on passages with at least three voices: realised finding changes, chord-map report byte-identical (scenario 3); both reports present with mode names and their own key fields (scenario 4); declared-key perturbation: realised report byte-identical with the `notes_only` source (scenario 5); prints `cadence_modes_check: OK`
- [X] T016 [US2] Fix any dependence found by T015 in src/theory/checkers_harmony.cpp; build Release and run `core.r6_theory_cadence_modes` until it passes; commit WIP

**Checkpoint**: all three stories pass.

## Phase 6: Polish and cross-cutting

- [X] T017 [P] Write docs/lab/engineering/rounds/round6/contracts/cadence-checker.md from contracts/cadence-checker-api.md (API, invariants, family-vs-subtype table, not-applicable vocabulary, reversible defaults A1-A5, the M5 and M10 limitations and the pop-texture scope statement)
- [x] T018 Merge main again (commit the merge at once) before the final test run
- [x] T019 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"` reports `Total Tests: 3`; log to .autonomy/evidence/MG-753/count-check.log
- [x] T020 Run the three named tests in windows-msvc-release through the build token (`R6RX='^^(core\.r6_theory_cadence_checker^|core\.r6_theory_cadence_modes^|core\.r6_theory_chord_labeller)'`, below-normal, -j 8); log to .autonomy/evidence/MG-753/release-named.log
- [x] T021 Run the full Release ctest (`ctest --preset windows-msvc-release -j 8 --timeout 900`) through the build token; log to .autonomy/evidence/MG-753/release-full.log (the lead's gate builds and tests the core-release preset; agents do not, rule B6)
- [x] T022 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` (includes governance.qt_free_core); log to .autonomy/evidence/MG-753/governance-docs.log
- [x] T023 Confirm no existing golden, metric value or fixture hash changed (`git diff main --stat` touches only the files in plan §Files); record the file list in .autonomy/evidence/MG-753/files.txt
- [x] T024 Write .autonomy/evidence/MG-753/evidence.md: for each log the command, exit code, log sha256 and revision; the notes_only key mismatch list; the run time per R6-004 song; a privacy scan of every evidence file and of the reports the tests print (no absolute user path such as `C:/Users/`, no credential-like token; FR-016) with its result
- [x] T025 Checklist count: `grep -c "\- \[ \]" specs/753-mg-753-located-harmony-and-cadence-checkers/checklists/*.md` prints 0 for every file; record in evidence.md
- [x] T026 Oracle agreement (B5; evidence only, not a pass condition): run `python -I scripts/experiments/theory_reference/theory_reference.py check <passage>.notes.json` for the 31 dev passages into .autonomy/evidence/MG-753/reference/, then `cadence_checker_check --compare-reference`; record the agreement line in evidence.md as inter-implementation agreement
- [X] T027 Write specs/753-mg-753-located-harmony-and-cadence-checkers/redteam-dispositions.md: one written disposition per research red-team finding on this spec (owner rule 2026-12-05) before merge
- [x] T028 Final report to the lead in the preamble P9 format; slot clean (`git status --porcelain` empty)

## Dependencies and execution order

- Gate (predecessors done) -> Phase 1 -> Phase 2 -> US3 (Phase 3) -> US1 (Phase 4) -> US2 (Phase 5) -> Phase 6.
- US1 needs the labeller (US3) for the realised mode; US2 needs both modes (US1).
- T017 can run any time after T013. T027 waits for the red team.

## Parallel opportunities

- T005 (JSON data) and T003 (support header) are on different files: run together.
- T017 (reader contract) in parallel with T015/T016.

## Implementation strategy

MVP: US3 + US1 (labeller and both modes classified on the dev split). Then US2 (independence proof), then polish and
evidence. Commit WIP after every task phase.

## Phase 7: Convergence

- [X] T029 Add `key_source` (and the key used, already under `key`) to the evidence of every realised finding in src/theory/checkers_harmony.cpp so each finding names the key-module result it used per FR-002 (partial)
