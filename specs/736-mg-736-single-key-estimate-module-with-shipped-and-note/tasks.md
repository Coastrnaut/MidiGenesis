# Tasks: Single key-estimate module with shipped and notes-only modes (MG-736, R6-177)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-estimate-api.md, quickstart.md
**Tests**: required (preamble S5, test-first). Named tests: `core.r6_key_modes`, `core.r6_key_shipped_equivalence`,
`core.r6_key_notes_only_ignores_chords`.
**Start condition**: implement starts only after MG-728 is reported done; first `git merge main` (resolve and commit at
once), 0 unchecked checklist items. Independence rule B5 (FR-018): never open tests/r6/theory/reference/** or MG-728's
reading-decision notes.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch and commit the merge; confirm `grep -c "\- \[ \]" specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/checklists/*.md` prints 0 for every file
- [ ] T002 Create tests/r6/theory/key/ with the shared test-side loader tests/r6/theory/key/key_test_inputs.h: loads the equivalence set of FR-011 in fixed order (24 songs tests/fixtures/r6/main/songs/*.mgl via MGL parse+compile; 415 tests/r6/theory/fixtures/dev/*.mid via readSmf + smfToComposition, no chord map; the 360 dev passages with .mgl compiled with their chord map; the 7 compositions of tests/support/metric_reference_fixtures.h), each with a stable id `<set>/<name>` (sets `songs`, `dev-mid`, `dev-mgl`, `baseline`) and a count check 24/415/360/7

## Phase 2: Foundational (golden record from the unchanged code; blocks all stories)

- [ ] T003 Write tests/r6/theory/key/key_shipped_equivalence_check.cpp with a `capture <repo root> <out>` mode that writes, from the existing `estimateKey` only, one line per composition and evidence variant: `id=<set>/<name> evidence=<notes_and_final_chord|notes_only> tonic=<0..11> mode=<major|minor> score_bits=<16 hex>` plus `#` header lines (generator, revision, date)
- [ ] T004 Register a build of the capture program in tests/core/CMakeLists.txt (`mg_test_program(mg_core_tests r6_key_shipped_equivalence_check ...)`, linked to mg_core), re-run `cmake --preset windows-msvc`, build Release through the build token, run `capture` on the unchanged src/analysis/analysis.cpp and commit tests/r6/theory/key/shipped_golden.txt alone in its own commit (1612 lines expected: 806 compositions x 2 variants)
- [ ] T005 Add include/midigenesis/analysis/key_estimate.h with the declarations of contracts/key-estimate-api.md only (KeyMode, KeyProfile, KeyMatch, KeyInput, KeyOptions with defaults bassWeight 2.0 and finalRootBoost 1.25, KeyScore, KeyEstimateResult, estimateKeyWith, keyProfileValues, KeyProfileInfo/keyProfileInfo, toJson, keyOptionsFromJson) and a src/analysis/key_estimate.cpp stub that returns error `key.not_implemented`, so the tests compile and fail

## Phase 3: User Story 1 - Shipped mode reproduces today's key estimate exactly (P1)

**Goal**: `shipped` and `notes_only` equal the pre-change estimate bit-for-bit; `estimateKey` is a wrapper.
**Independent test**: `core.r6_key_shipped_equivalence`.

- [ ] T006 [US1] Complete the `check` mode of tests/r6/theory/key/key_shipped_equivalence_check.cpp: for every golden line compare `estimateKeyWith` (mode from the evidence variant, default options) and `estimateKey` (same variant) tonic, mode and score bits; fail on any missing, extra or different line; print `r6_key_shipped_equivalence_check: OK (<n> compositions x 2 modes bit-identical)`
- [ ] T007 [US1] Register `core.r6_key_shipped_equivalence` in tests/core/CMakeLists.txt (args: repo root; PASS_REGULAR_EXPRESSION `r6_key_shipped_equivalence_check: OK`); run it and record that it fails against the stub
- [ ] T008 [US1] Implement the histogram and Pearson path in src/analysis/key_estimate.cpp with the exact operation order of today's `estimateKey` (pitched tracks in order, w = bassWeight for TrackRole::Bass else 1.0, `h[pc] += w * double(duration)`; in `shipped` with a non-empty chord map `h[pc(chords.back().root)] *= finalRootBoost`; k 0..11, major then minor, first strictly greater r from -2.0; `pearson` body copied verbatim)
- [ ] T009 [US1] Make `estimateKey` in src/analysis/analysis.cpp a wrapper (`NotesAndFinalChord` -> Shipped, `NotesOnly` -> NotesOnly, default options; returns `KeyEstimate{key, score}`), remove its profile tables and 24-key loop, and update the comment in include/midigenesis/analysis/analysis.h (signature unchanged); leave both existing call sites unchanged (promptAdherence in src/analysis/analysis.cpp and src/analysis/structure_adherence.cpp keep `KeyEvidence::NotesOnly`, FR-016)
- [ ] T010 [US1] Undefined input: `defined` false with reason `empty` (no contributing note) or `flat_distribution` (zero variance after boost); key C major, score 0.0 for every option combination; not an error (src/analysis/key_estimate.cpp)
- [ ] T011 [US1] Run `core.r6_key_shipped_equivalence`, `core.metric_baseline`, `core.regression_library` and tests/unit/test_analysis.cpp's suite; all pass with no pin or golden file edited (`git diff --stat tests/fixtures` empty)

## Phase 4: User Story 2 - Notes-only mode never reads the chord map (P1)

**Goal**: `notes_only` results are byte-identical across chord-map variants; only `shipped` reads the chord map.
**Independent test**: `core.r6_key_notes_only_ignores_chords`.

- [ ] T012 [P] [US2] Write tests/r6/theory/key/key_notes_only_ignores_chords_check.cpp: for each equivalence composition build variants (chord map removed; last chord root set to each other pitch class; chord map replaced by I-IV-V-I in C over the same length; a chord map added when absent) and compare `toJson(estimateKeyWith(c, {mode=NotesOnly})).dump()` strings; negative self-test: the same comparison in `shipped` mode must find at least one difference across the set (US2-2); a `notes_only` request with finalRootBoost 3.0 reports `final_root_boost` null and `final_root_boost_applied` false (US2-3); print `r6_key_notes_only_ignores_chords_check: OK (...)`
- [ ] T013 [US2] Register `core.r6_key_notes_only_ignores_chords` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION `r6_key_notes_only_ignores_chords_check: OK`); confirm it fails before T014
- [ ] T014 [US2] Implement `toJson` (canonical, sorted keys via `Json::dump`; fields of data-model.md: key, score, runner_up, margin, tied, tied_keys, defined, reason, mode, profile, profile_status, match, input, bass_weight, final_root_boost (null in notes_only), final_root_boost_applied) and the runner-up, margin and D7 tie list (|score - best| <= 1e-9, tonic ascending, major before minor) in src/analysis/key_estimate.cpp; `notes_only` never reads `c.chords`
- [ ] T015 [US2] Run `core.r6_key_notes_only_ignores_chords` and `core.r6_key_shipped_equivalence`; both pass

## Phase 5: User Story 3 - Selectable, cited profile sets and documented parameters (P2)

**Goal**: kk, temperley and as profiles, match, input, bass_weight and final_root_boost options with metadata and refusals; one estimator only.
**Independent test**: `core.r6_key_modes`.

- [ ] T016 [P] [US3] Write tests/r6/theory/key/key_modes_check.cpp: (a) 72 profile values equal section 12.1 of docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, which T019's key-estimate.md reproduces (values copied into the test with the section reference) and `keyProfileInfo` status `agreed_implementations` for kk/temperley, `unverified` for as; (b) worked examples 12a-12d of the frozen theory definitions with bassWeight 1.0, notes_only, duration: best key, score and runner-up to 4 decimals, 12c `tied` with [C major, C minor]; (c) every result's JSON carries all metadata fields; (d) bassWeight 1.0 vs 2.0 on a composition with a bass track changes the histogram weight and the metadata; (e) bassWeight or finalRootBoost NaN, inf, 0 or -1 -> `key.invalid_option` naming the field, unknown names in `keyOptionsFromJson` -> `key.unknown_option`; (f) empty and flat inputs -> `defined` false with reasons `empty`/`flat_distribution`, C major, score 0 for each profile/match/input; (g) source scan of src/ and include/ under the repo root: the profile literal prefixes of research.md R8 occur only in src/analysis/key_estimate.cpp, and a planted copy in a temporary directory is detected (negative self-test); print `r6_key_modes_check: OK (...)`
- [ ] T017 [US3] Register `core.r6_key_modes` in tests/core/CMakeLists.txt (args: repo root; PASS_REGULAR_EXPRESSION `r6_key_modes_check: OK`); confirm it fails before T018
- [ ] T018 [US3] Implement in src/analysis/key_estimate.cpp: temperley and as tables (frozen theory definitions 12.1, as = variant 1, status `unverified`), `keyProfileValues`, `keyProfileInfo` (citation and doi per profile), Euclidean matching on sum-normalised vectors (first strictly smaller distance; default for as), `input` count, option validation (`key.invalid_option`: "bass_weight"/"final_root_boost" must be finite and > 0) and `keyOptionsFromJson` (`key.unknown_option`)
- [ ] T019 [US3] Write docs/lab/engineering/rounds/round6/contracts/key-estimate.md: options and defaults, the profile table with source, provenance and status per set (as GAP carried; verification only from material in the repository, else handed to research), matching, input, bass_weight and final_root_boost as documented deviations, ties and undefined input, JSON fields, the three differences from the frozen definitions (contracts/key-estimate-api.md), callers and their modes (FR-016)
- [ ] T020 [US3] Run `core.r6_key_modes`; passes

## Phase 6: Polish and cross-cutting

- [ ] T021 Re-run `cmake --preset windows-msvc` (new sources), build windows-msvc-release through the build token (below-normal, -j 8); confirm `governance.qt_free_core` passes and no Qt include appears in key_estimate.h/.cpp
- [ ] T022 Merge main again (commit the merge at once), then the test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_key_modes|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)"` prints `Total Tests: 3`
- [ ] T023 Run the three named tests with `R6RX='^^(core\.r6_key_modes^|core\.r6_key_shipped_equivalence^|core\.r6_key_notes_only_ignores_chords)'` (preamble P5) and the full Release ctest through the build token (`--timeout 900`); all pass; core-release build and tests are left to the lead's gate (B6)
- [ ] T024 Write evidence under .autonomy/evidence/MG-736/: `<test>.log` for each named test and `release-full.log`, each with command, exit code, log sha256 and revision; no credentials, personal data or absolute user paths in results (FR-017)
- [ ] T025 Checklist count: `grep -c "\- \[ \]" specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/checklists/*.md` prints 0 for each file; slot clean; final P9 report to the lead

## Dependencies

- Phase 1 -> Phase 2 (T004 golden must be committed before T008/T009 touch the estimator) -> US1 -> US2 and US3.
- US2 needs US1's histogram path (T008) and adds `toJson`; US3 needs T008 and T014 (metadata).
- T012 and T016 are on disjoint files and can be written in parallel once T005 exists.

## Parallel example

- After T005: T012 (key_notes_only_ignores_chords_check.cpp) and T016 (key_modes_check.cpp) in parallel.

## Implementation strategy

MVP = Phase 1-3 (US1: the module exists, `estimateKey` delegates, equivalence proven). Then US2 (non-circular
`notes_only`), then US3 (profiles, options, contract). Commit after every phase.
