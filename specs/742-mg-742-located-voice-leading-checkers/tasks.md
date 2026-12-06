# Tasks: Located voice-leading checkers (MG-742, R6-216)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/voice-checker-api.md, quickstart.md in
`specs/742-mg-742-located-voice-leading-checkers/`

**Tests**: required (constitution V, preamble S5). Named tests: `core.r6_theory_voice_checkers`,
`core.r6_theory_voice_consistency`. Every test task is written and seen failing before the code it guards.

**Gate for this file**: implementation (T001 onward) starts only when MG-728 is reported done; spec phase only so far.

**Independence (B5, binding for every task)**: never open `scripts/experiments/theory_reference/**` (`tests/r6/theory/reference/**` before the MG-728 move), MG-728's research.md, the
reading-decision table of its spec, the `blind-v1` copy under its spec directory, or the reading-decisions and
adjudication sections of `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md`. Of MG-728 read
only `contracts/reference-cli.md` and its FR text. The reference is used only through its `check` command. Also do not
read `scripts/experiments/validity.py` (MG-725 detector).

**Scoring (every label and oracle comparison)**: the shared exact-multiset scoring rule of MG-728
`contracts/reference-cli.md`, section "Shared exact-multiset scoring rule" (commit `481d4333`), spec FR-015.

## Phase 0: Pre-implement gates

- [x] T000 Keep `specs/742-mg-742-located-voice-leading-checkers/redteam-dispositions.md` complete (one row per red-team finding, no open blocker or major) before merge; re-run S4.1 after any spec or plan edit
- [x] T001 Confirm MG-728 is reported done; `git merge main`; re-read only MG-728 `contracts/reference-cli.md` and its FR text; record any contract change since `695fa545`/`481d4333` in plan.md Assumption A1 and adapt T019; create `specs/742-mg-742-located-voice-leading-checkers/oracle-changes.md` (header, "none" until a change)

## Phase 1: Setup

- [x] T002 Write the baseline generator mode of the consistency test and commit `tests/r6/theory/voice/voice_metrics_baseline.json`: the six voice.* values (raw with 17 significant digits, normalized, known/unknown, reason) for each of the 24 songs in `tests/fixtures/r6/main/songs/` compiled with seed 20261203, produced before any source change in `src/` (file `tests/r6/theory/voice/voice_consistency_check.cpp`, mode `--write-baseline`)
- [x] T003 Register both tests in `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests r6_theory_voice_checkers_check ...)` and `r6_theory_voice_consistency_check`; `add_test(NAME core.r6_theory_voice_checkers ...)` with args dev fixture dir, product source root and, when `Python3_EXECUTABLE` is set, `--python ${Python3_EXECUTABLE} --reference ${PROJECT_SOURCE_DIR}/scripts/experiments/theory_reference/theory_reference.py`; PASS_REGULAR_EXPRESSION `r6_theory_voice_checkers_check: OK .* oracle=ran` (a skipped oracle fails); `add_test(NAME core.r6_theory_voice_consistency ...)` with songs dir and baseline file; TIMEOUT 300; re-run `cmake --preset windows-msvc` (configure only)

## Phase 2: Foundational (blocks all stories)

- [x] T004 Declare the public API in `include/midigenesis/theory/checkers.h` per contracts/voice-checker-api.md: `VoicedPassage` (role-order voices, `keys` per tick, `chords` "sorted, non-overlapping", `texture`, `ppq`, `meter`; Voice notes "sorted by onset, non-overlapping", `duration` > 0, `pitch` 0..127, `low` <= `high` inclusive), `Finding`, `MetricFinding`, `NotApplicable` (reasons `no_chord_map`, `no_key`, `no_upper_pair`, `input_out_of_scope` + cause, `unknown_chord`, `key_change`), `VoiceCheckReport`, `MetricReport`, `VoiceCheckOptions`, the functions; stubs returning empty reports so the tests link and fail
- [x] T005 Behaviour-preserving refactor in `src/analysis/metric_voice.cpp` and `src/analysis/metric_families.h`: move `pitchedOnsets`, `soundingAt`, `chordSoundingAt` from the anonymous namespace into `detail::` without changing their bodies; build Release and run `ctest -R "^(core\.|evaluation\.)"` to show no value change

## Phase 3: User Story 1 - each rule reports where it fires (P1) MVP

**Goal**: definitions reading with located findings. **Independent test**: `core.r6_theory_voice_checkers` steps 1-5, 7, 8.

### Tests (write first, see them fail)

- [x] T006 [US1] In `tests/r6/theory/voice/voice_checkers_check.cpp` load every dev passage (`kind` `rule` for the eight `vl.*` rules, `worked_example` of sections 3-10, and the 24 cadence passages for their `vl.*` `expected_absent`), build it with `voicedPassageFromNotes` (texture from the label) and score by the shared exact-multiset rule: worked examples `vl.*` multiset == `expected` exactly with no not-applicable comparison; rule passages per scored rule multiset == `expected`, `expected_absent` rules without entries empty, not-applicable dict == `rules_not_applicable` restricted to `vl.*`; cadence passages no `vl.*` finding of their `expected_absent`; a product-side known-label-defects list (passage id + quoted deciding definitions sentence) is the only allowed mismatch, printed `label_defects=<n>`
- [x] T007 [US1] In the same file: schema check of every finding (section 15 types; frozen `definitions_sha256`; `label_source` = `checker`; `tick = (bar - 1) * 1920 + (beat - 1) * 480`; evidence keys = contract table + `reading`, `preprocess`, `scope`, `kind`, `reading_d1` (crossing), `possible_appoggiatura` (leading tone, seventh), nothing else (FR-013)); pop passages: every spacing, crossing and leading-tone finding `convention`/`observation`, all others `sourced`/`verdict`
- [x] T008 [US1] In the same file: refusals and scope: overlapping voice -> `theory.voice_not_monophonic`; each MG-728 exit-5 field and rank != position -> `theory.notes_invalid`; meter 3/4, PPQ 960, an onset at tick 5 and a 10-tick articulation gap -> `input_out_of_scope` with causes `meter`, `ppq`, `off_grid`, `short_gap` for every rule but `vl.range`
- [x] T009 [US1] In the same file: product-side micro-cases built from the definitions text (FR-017): closed window (resolution at tc + 480 resolved, at tc + 481 not); bass at span onset with merged V7 -> V4/3; span merge V|V|I; chord-map gap -> `unknown_chord` (one per rule and tick); crossing runs over E(i, j) with a third voice's onsets between; inner-voice exception not applied to the bass; octave shift in a chorale inner pair and +12/+24; `no_chord_map` over `no_key`; P-RD1 prepared seventh (IV -> ii7 -> V, alto tied) and leading tone tied across V -> V7 into I (no finding under P-RD1); an appoggiatura sets `possible_appoggiatura`; `checkFirstSpecies` unit cases 3a-3d, 4a-4b, crossed pair filtered by rule `parallel-perfect`
- [x] T010 [US1] In the same file: song adapter cases on small constructed compositions: tracks in DRUMS, BASS, KEYS, LEAD order -> role order by register (LEAD, KEYS, BASS; drums excluded); explicit subset `trackOrder`; unknown index -> `theory.notes_invalid`; chord symbols (G7 -> C in C major) -> romans V7, I; a key change between spans -> `key_change`; `keyDeclared` false -> `no_key`; duplicate track names -> `<name>#<track>`; bar/beat from 1 via `tickToBar` + 1
- [x] T011 [US1] In the same file: independence scan (a proxy, B5) of `src/theory/checkers_voice.cpp`, `src/analysis/metric_voice_findings.cpp`, `include/midigenesis/theory/checkers.h` and both test sources for `theory/reference`; determinism (each dev passage twice -> identical `reportToJson` bytes); OK line `r6_theory_voice_checkers_check: OK passages=<n> findings=<m> label_defects=<k> oracle=ran passages=<n>`

### Implementation

- [x] T012 [US1] Implement `voicedPassageFromNotes` and `voicedPassageFromComposition` in `src/theory/checkers_voice.cpp` per plan "API" (register role order, quality table to romans, keys per tick with `KeyChange` and `keyDeclared`, `key_change`, unique names, `tracks` = composition track indexes, profile from `theory::instrumentForTrack`)
- [x] T013 [US1] Implement the definitions reading in `src/theory/checkers_voice.cpp` from definitions sections 2-10 and plan "Product reading decisions" only: input-scope test (FR-016); E(i, j) and D5 transitions; parallel rules via `theory::checkFirstSpecies` filtered by rule `parallel-perfect`, class split, octave-shift removal; hidden outer (D2); crossing runs (D1 onset-count reading, adjacent pairs, `reading_d1`); spacing runs and `no_upper_pair`; range via `theory::checkInstrument` with note ids index + 1; leading tone and seventh (merged spans, bass at onset, closed window, line ends, inner-voice exception for inner voices only, V4/3 -> I6, P-RD1, `possible_appoggiatura`, `no_chord_map` before `no_key`, `unknown_chord` per rule and tick); evidence `reading`, `preprocess`, `scope`, `kind`; order; `findingToJson`, `reportToJson`
- [x] T014 [US1] Run `core.r6_theory_voice_checkers` until steps 1-5, 7, 8 pass; a label mismatch is decided from the definitions text (fix the checker, or list a label defect with its deciding sentence and report it to the lead); commit WIP

## Phase 4: User Story 2 - voice.* rates traced to located metric findings (P1)

**Goal**: metric reading. **Independent test**: `core.r6_theory_voice_consistency`.

### Tests (write first, see them fail)

- [x] T015 [US2] In `tests/r6/theory/voice/voice_consistency_check.cpp`: for each of the 24 songs compute `computeVoiceMetrics` and `checkVoiceLeadingMetric`; for `voice.parallel_perfect_rate` (`metric.voice.parallel_fifths` + `metric.voice.parallel_octaves_unisons`), `voice.crossing_rate` (`metric.voice.crossing`), `voice.spacing_wide_rate` (`metric.voice.spacing_wide`), `voice.unresolved_tendency` (`metric.voice.unresolved_leading_tone` + `metric.voice.unresolved_seventh`): unknown iff observations 0, else `double(findings) / double(observations) == raw` exactly; assert no metric finding uses a `vl.*` id and every one has `scope: "metric"`
- [x] T016 [US2] In the same file: witness check (each finding's witness re-derived from the song at its tick); coverage floor (each metric >= 1 finding over the set, `metric.voice.unresolved_seventh` >= 1; counts printed); all six values equal `voice_metrics_baseline.json`; `voice.assignment_cost`, `voice.outer_contrary_motion` printed as `not derived from findings`; perturbations (remove one finding, add one observation, relabel one finding to another metric's rule id, shift one finding by one tick) each detected; determinism; OK line `r6_theory_voice_consistency_check: OK songs=24 comparisons=96 witnesses=<n> perturbations=4`

### Implementation

- [x] T017 [US2] Implement `checkVoiceLeadingMetric` in `src/analysis/metric_voice_findings.cpp` with the `detail::` helpers from T005 and `detail::sonorityStream`, `detail::skylineLine`, `detail::isPitched`, following the plan's metric-reading table (own rule ids, `mg.theory.metric_finding/1`, observations, voices, tracks, witness, `scope: "metric"`, `kind: "observation"`)
- [x] T018 [US2] Run `core.r6_theory_voice_consistency` until it passes; commit WIP

## Phase 5: User Story 3 - agreement with the reference as a black box (P2)

**Goal**: oracle step. **Independent test**: `core.r6_theory_voice_checkers` step 6.

- [x] T019 [US3] In `tests/r6/theory/voice/voice_checkers_check.cpp`: run `<python> -I <reference> check <notes.json>` per passage of T006 (at most 4 helper processes at once), parse `mg.theory.reference_result/1`, compare by the shared exact-multiset rule (and the not-applicable dicts on rule passages); a non-zero exit (1, 2, 3, 5) is an oracle failure printed with exit code and stderr; a disagreement fails unless the passage is on the known-label-defects list (counted `oracle_label_defects=<n>`); without `--python`/`--reference` or with a missing script print `oracle=skipped` and fail
- [x] T020 [US3] Run the test with the oracle; triage every disagreement from the definitions text only: a product fix is logged in `oracle-changes.md` with passage and deciding sentence; a P-RD1 case is reported as reading-dependent (MG-874); a suspected reference defect stops the task as a blocker to the lead (P8); never weaken the comparison; commit WIP

## Phase 6: Polish and evidence

- [x] T021 Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"` prints `Total Tests: 2`
- [x] T022 `git merge main` (finish and commit the merge before building); build Release through the msvc_env and build-token wrapper (below normal, `-j 8`); run the two named tests; full Release ctest with `--timeout 900`: no metric value or golden changes (SC-004); core-release build and tests are left to the gate (CLAUDE.md B6)
- [x] T023 Write evidence under `.autonomy/evidence/MG-742/` (commands, exit codes, log sha256, revision, the `oracle=ran` line) and finalise `oracle-changes.md`
- [x] T024 `grep -c "\- \[ \]" specs/742-mg-742-located-voice-leading-checkers/checklists/*.md` prints 0 for each file; final report (P9 format) to the lead

## Dependencies

- T000 before merge; T001 before every implementation task.
- T002 before T005 (baseline from unchanged code). T003, T004 before the tests can link.
- US1 (T006-T014) and US2 (T015-T018) are independent after Phase 2; US3 (T019-T020) needs US1.
- Phase 6 after all stories.

## Parallel opportunities

- T006-T011 (one file) and T015-T016 (another file) can be written in parallel.
- T012-T013 (`src/theory/checkers_voice.cpp`) and T017 (`src/analysis/metric_voice_findings.cpp`) touch disjoint files.

## Implementation strategy

MVP = US1 (located findings on the development split). Then US2 (metric traceability on the 24 songs), then US3
(oracle). Each story is committed as WIP when its test passes.
