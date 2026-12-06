# Tasks: Located voice-leading checkers (MG-742, R6-216)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/voice-checker-api.md, quickstart.md in
`specs/742-mg-742-located-voice-leading-checkers/`

**Tests**: required (constitution V, preamble S5). Named tests: `core.r6_theory_voice_checkers`,
`core.r6_theory_voice_consistency`. Every test task is written and seen failing before the code it guards.

**Gate for this file**: implementation (T001 onward) starts only when MG-728 is reported done; spec phase only so far.

**Independence (B5, binding for every task)**: never open `tests/r6/theory/reference/**`, MG-728's research.md, the
reading-decision table of its spec, the `blind-v1` copy under its spec directory, or the reading-decisions and
adjudication sections of `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md`. The reference is
used only through its `check` command. Also do not read `scripts/experiments/validity.py` (MG-725 detector).

## Phase 0: Pre-implement gates

- [ ] T000 Write `specs/742-mg-742-located-voice-leading-checkers/redteam-dispositions.md`: one written disposition (accepted with the spec/plan change, or rejected with the reason) for every finding of the research blind red team of this spec, before merge (owner rule 2026-12-05); re-run S4.1 if any spec or plan edit follows
- [ ] T001 Confirm MG-728 is reported done; `git merge main`; re-read only `specs/728-mg-728-reference-theory-checkers-built-from-the-frozen/contracts/reference-cli.md` and its spec requirement text; record any contract change since `695fa545` in plan.md Assumptions A1 and adapt the oracle step (T013)

## Phase 1: Setup

- [ ] T002 Write the baseline generator mode of the consistency test and commit `tests/r6/theory/voice/voice_metrics_baseline.json`: the six voice.* values (raw with 17 significant digits, normalized, known/unknown, reason) for each of the 24 songs in `tests/fixtures/r6/main/songs/` compiled with seed 20261203, produced from main before any source change in `src/` (file `tests/r6/theory/voice/voice_consistency_check.cpp`, mode `--write-baseline`)
- [ ] T003 Register both tests in `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests r6_theory_voice_checkers_check ...)` and `r6_theory_voice_consistency_check`, `add_test(NAME core.r6_theory_voice_checkers ...)` with args dev fixture dir, product source root, and `--python ${Python3_EXECUTABLE} --reference ${PROJECT_SOURCE_DIR}/tests/r6/theory/reference/theory_reference.py` only `if(Python3_EXECUTABLE)`; `add_test(NAME core.r6_theory_voice_consistency ...)` with args songs dir and baseline file; PASS_REGULAR_EXPRESSION on the OK lines; TIMEOUT 300; re-run `cmake --preset windows-msvc` (configure only)

## Phase 2: Foundational (blocks all stories)

- [ ] T004 Declare the public API in `include/midigenesis/theory/checkers.h` per contracts/voice-checker-api.md: `VoicedPassage` (voices in role order, `texture` optional: `two_voice`, `chorale`, `pop`, `song`, other; key optional {tonicPc 0..11, mode major/minor}; chords "sorted, non-overlapping"; Voice notes "sorted by onset, non-overlapping", `duration` > 0, `pitch` 0..127, `low` <= `high` inclusive), `Finding`, `NotApplicable` (reason `no_chord_map`, `no_key`, `no_upper_pair`, `unknown_chord`), `VoiceCheckReport`, `VoiceCheckOptions`, the six functions; stub definitions returning empty reports so the tests link and fail
- [ ] T005 Behaviour-preserving refactor in `src/analysis/metric_voice.cpp` and `src/analysis/metric_families.h`: move `pitchedOnsets`, `soundingAt`, `chordSoundingAt` from the anonymous namespace into `detail::` without any change to their bodies; build Release and run `ctest -R "^(core\.|evaluation\.)"` plus the voice metric unit tests to show no value change

## Phase 3: User Story 1 - each rule reports where it fires (P1) MVP

**Goal**: definitions reading with located findings. **Independent test**: `core.r6_theory_voice_checkers` steps 1-4, 6.

### Tests (write first, see them fail)

- [ ] T006 [US1] In `tests/r6/theory/voice/voice_checkers_check.cpp` load every dev passage (`*.label.json` with `kind` `rule` for the eight `vl.*` rules or `worked_example` of definitions sections 3-10), build the passage with `voicedPassageFromNotes` (texture from the label), and score: findings of each `expected` rule equal `expected` as a multiset under (rule_id, subtype, voices, tick); no finding of an `expected_absent` rule not in `expected`; rule-level not-applicable dict `{rule: reason}` equals `rules_not_applicable` restricted to `vl.*`; a product-side known-label-defects list (passage id + quoted deciding definitions sentence, written from the definitions alone) is the only allowed mismatch and is printed as `label_defects=<n>`
- [ ] T007 [US1] In the same file: schema check of every finding (definitions section 15 types; `definitions_sha256` = `c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`; `label_source` = `checker`; `tick = (bar - 1) * 1920 + (beat - 1) * 480`; evidence holds `reading` = `definitions`, `preprocess` = `none`, and `scope` for `pop` passages)
- [ ] T008 [US1] In the same file: negative inputs: a constructed overlapping voice -> `theory.voice_not_monophonic` naming the voice, no findings; note lists violating each MG-728 exit-5 field (schema, ppq 480, meter 4/4, no voice, mistyped field, tick < 0, dur <= 0, pitch outside 0..127, unsorted or overlapping notes, duplicate voice names, low > high, chord spans unsorted or overlapping, phrase end not on a span onset, mode not major/minor) -> `theory.notes_invalid` naming the field
- [ ] T009 [US1] In the same file: independence scan (B5): `src/theory/checkers_voice.cpp`, `src/analysis/metric_voice_findings.cpp`, `include/midigenesis/theory/checkers.h` and both test sources contain no `theory/reference` path fragment (the reference path arrives only as a CMake argument); determinism of the definitions reading (each dev passage checked twice gives identical `reportToJson` bytes, FR-009); privacy (FR-013): every finding's evidence holds only the fields of the MG-728 contract table plus `reading`, `preprocess`, `scope`, `reading_d1` (crossing only) (no paths, no other keys); OK line `r6_theory_voice_checkers_check: OK passages=<n> findings=<m> label_defects=<k> oracle=<ran passages=<n>|skipped>`

### Implementation

- [ ] T010 [US1] Implement `voicedPassageFromNotes` and `voicedPassageFromComposition` (key mapping major / minor family / else no key; chord spans known only for definitions-vocabulary romans; seventh pc root + 10 for V7, ii7, viih7, iih7, root + 9 for viio7; profile from `theory::instrumentForTrack(role, program)`; bar/beat from `TimeMap::tickToBar` for songs) in `src/theory/checkers_voice.cpp`
- [ ] T011 [US1] Implement the definitions reading in `src/theory/checkers_voice.cpp` from definitions sections 2-10 only: E(i, j) and D5 transitions; parallel rules through `theory::checkFirstSpecies` on two-note windows then class split and octave-shift removal; hidden outer (D2); crossing runs (D1 onset-count reading, adjacent pairs, evidence `reading_d1: "onset_count"`); spacing runs (adjacent pairs without the lowest voice, |h| > 12) and `no_upper_pair`; range through `theory::checkInstrument` on a temporary Track; leading tone and seventh (merged spans, change of function, one-beat window, line ends, inner-voice and V4/3 -> I6 exceptions, `no_chord_map`, `no_key`, `unknown_chord`); evidence per the MG-728 contract table plus `reading`, `preprocess`, `scope`; order tick, rule id, voices, subtype; `findingToJson`, `reportToJson` with sorted keys
- [ ] T012 [US1] Run `core.r6_theory_voice_checkers` until steps 1-4 and 6 pass; any label mismatch is resolved from the definitions text (fix the checker, or list a label defect with its deciding sentence and report it to the lead); commit WIP

## Phase 4: User Story 2 - voice.* rates equal rates of located findings (P1)

**Goal**: metric reading. **Independent test**: `core.r6_theory_voice_consistency`.

### Tests (write first, see them fail)

- [ ] T013 [US2] In `tests/r6/theory/voice/voice_consistency_check.cpp`: for each of the 24 songs compute `computeVoiceMetrics` and `checkVoiceLeadingMetric`; for `voice.parallel_perfect_rate` (rules `vl.parallel_fifths` + `vl.parallel_octaves_unisons`), `voice.crossing_rate` (`vl.voice_crossing`), `voice.spacing_wide_rate` (`vl.spacing_upper`), `voice.unresolved_tendency` (`vl.unresolved_leading_tone` + `vl.unresolved_seventh`): unknown iff observations 0, else `double(findings) / double(observations) == raw` exactly; print each disagreement (metric id, song, both values)
- [ ] T014 [US2] In the same file: all six voice.* values equal `voice_metrics_baseline.json`; `voice.assignment_cost` and `voice.outer_contrary_motion` printed as `not derived from findings`; perturbations (remove one finding, add one observation, relabel one finding to another metric's rule) each make the comparator report a disagreement; determinism (each reading run twice gives identical `reportToJson` bytes); OK line `r6_theory_voice_consistency_check: OK songs=24 comparisons=96 perturbations=3`

### Implementation

- [ ] T015 [US2] Implement `checkVoiceLeadingMetric` in `src/analysis/metric_voice_findings.cpp` with the `detail::` helpers from T005 and `detail::sonorityStream`, `detail::skylineLine`, `detail::isPitched`, following the plan's metric-reading table (observations and findings per version-1 formula; voices `r<rank>` or track names; tracks; evidence `reading` = `metric.voice/1`, `preprocess` = `none`)
- [ ] T016 [US2] Run `core.r6_theory_voice_consistency` until it passes; commit WIP

## Phase 5: User Story 3 - agreement with the reference as a black box (P2)

**Goal**: oracle step. **Independent test**: `core.r6_theory_voice_checkers` step 5.

- [ ] T017 [US3] In `tests/r6/theory/voice/voice_checkers_check.cpp`: when `--python` and `--reference` are given, run `<python> -I <reference> check <notes.json>` per passage of T006 (at most 4 helper processes at once), parse `mg.theory.reference_result/1`, compare `vl.*` findings as multisets under (rule_id, subtype, voices, tick) and the rule-level not-applicable dicts; a non-zero exit (1, 2, 3, 5) is an oracle failure printed with exit code and stderr and fails the test; a disagreement fails the test unless the passage is on the product's known-label-defects list (then printed, counted as `oracle_label_defects=<n>`); without the arguments print `oracle=skipped`
- [ ] T018 [US3] Run the test with the oracle; any disagreement is decided from the definitions text only: fix the product, or, for a suspected reference defect, stop and report a blocker to the lead with the passage and the deciding sentence (P8); never weaken the comparison; commit WIP

## Phase 6: Polish and evidence

- [ ] T019 Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"` prints `Total Tests: 2`
- [ ] T020 `git merge main` (finish and commit the merge before building); build windows-msvc-release (below normal, `-j 8`, through the build token); run the two named tests with `R6RX='^^(core\.r6_theory_voice_checkers^|core\.r6_theory_voice_consistency)'`
- [ ] T021 Full Release ctest (through the build token, `--timeout 900`): no metric value or golden changes (SC-004); core-release build and tests are left to the gate (B6: agents never build `windows-msvc-core*`)
- [ ] T022 Write evidence under `.autonomy/evidence/MG-742/` (commands, exit codes, log sha256, revision for T019-T021)
- [ ] T023 `grep -c "\- \[ \]" specs/742-mg-742-located-voice-leading-checkers/checklists/*.md` prints 0 for each file; final report (P9 format) to the lead

## Dependencies

- T000 before merge; T001 before every implementation task.
- T002 before T005 (baseline from unchanged code). T003, T004 before the tests can link.
- US1 (T006-T012) and US2 (T013-T016) are independent after Phase 2; US3 (T017-T018) needs US1.
- Phase 6 after all stories.

## Parallel opportunities

- T006-T009 (one file) and T013-T014 (another file) can be written in parallel.
- T011 (`src/theory/checkers_voice.cpp`) and T015 (`src/analysis/metric_voice_findings.cpp`) touch disjoint files.

## Implementation strategy

MVP = US1 (located findings on the development split). Then US2 (metric consistency on the 24 songs), then US3
(oracle). Each story is committed as WIP when its test passes.
