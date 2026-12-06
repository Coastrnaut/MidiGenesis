# Tasks: Single key-estimate module with shipped and notes-only modes (MG-736, R6-177)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/key-estimate-api.md, quickstart.md,
redteam-dispositions.md
**Tests**: required (preamble S5, test-first). Named tests: `core.r6_key_modes`, `core.r6_key_shipped_equivalence`,
`core.r6_key_notes_only_ignores_chords`.
**Start condition**: implement starts only after MG-728 is reported done; first `git merge main` (resolve and commit at
once), 0 unchecked checklist items. Independence rule B5 (FR-018): never open scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) or MG-728's
reading-decision or adjudication notes.

## Phase 1: Setup

- [x] T001 Merge main into the slot branch and commit the merge; confirm `grep -c "\- \[ \]" specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/checklists/*.md` prints 0 for every file
- [x] T002 Create tests/r6/theory/key/ with the shared test-side loader tests/r6/theory/key/key_test_inputs.h: loads the equivalence set of FR-011 in fixed order (24 songs tests/fixtures/r6/main/songs/*.mgl via MGL parse+compile; 415 tests/r6/theory/fixtures/dev/*.mid via readSmf + smfToComposition, no chord map; the 360 dev passages with .mgl compiled with their chord map and roles; the 7 compositions of tests/support/metric_reference_fixtures.h), each with a stable id `<set>/<name>` (sets `songs`, `dev-mid`, `dev-mgl`, `baseline`) and a count check 24/415/360/7

## Phase 2: Foundational (golden record from the unchanged code; blocks all stories)

- [x] T003 Write tests/r6/theory/key/key_shipped_equivalence_check.cpp with a `capture <repo root> <out>` mode that writes, from the existing `estimateKey` only, one line per composition and evidence variant: `id=<set>/<name> evidence=<notes_and_final_chord|notes_only> tonic=<0..11> mode=<major|minor> score_bits=<16 hex>` plus `#` header lines (generator, revision, date, preset)
- [x] T004 Register the program in tests/core/CMakeLists.txt (`mg_test_program(mg_core_tests r6_key_shipped_equivalence_check ...)`, linked to mg_core), re-run `cmake --preset windows-msvc`, build Release through the build token, run `capture` on the unchanged src/analysis/analysis.cpp and commit tests/r6/theory/key/shipped_golden.txt alone in its own commit (1612 lines expected: 806 compositions x 2 variants)
- [x] T005 Add include/midigenesis/analysis/key_estimate.h with the declarations of contracts/key-estimate-api.md only (KeyMode, KeyProfile {Kk, Temperley}, KeyInput, KeyOptions with defaults bassWeight 2.0 and finalRootBoost 1.25, KeyScore, KeyEstimateResult with optional key/score/runnerUp/margin and legacyKey/legacyScore, estimateKeyWith, keyProfileValues, KeyProfileInfo/keyProfileInfo, toJson, keyOptionsFromJson) and a src/analysis/key_estimate.cpp stub that returns error `key.not_implemented`, so the tests compile and fail

## Phase 3: User Story 1 - Today's key estimate stays available bit-for-bit (P1)

**Goal**: legacy fields in `shipped` and `notes_only` equal the pre-change estimate bit-for-bit; `estimateKey` is a wrapper.
**Independent test**: `core.r6_key_shipped_equivalence`.

- [x] T006 [US1] Complete the `check` mode of tests/r6/theory/key/key_shipped_equivalence_check.cpp: for every golden line compare `legacyKey`/`legacyScore` of `estimateKeyWith` (mode from the evidence variant, default options) and `estimateKey` (same variant) tonic, mode and score bits; also check that an empty and a flat composition give legacy C major, 0 (US1-5); fail on any missing, extra or different line; print `r6_key_shipped_equivalence_check: OK (<n> compositions x 2 modes bit-identical)`
- [x] T007 [US1] Register `core.r6_key_shipped_equivalence` in tests/core/CMakeLists.txt (args: repo root; PASS_REGULAR_EXPRESSION `r6_key_shipped_equivalence_check: OK`); run it and record that it fails against the stub
- [x] T008 [US1] Implement the histogram, the 24 Pearson scores and the legacy argmax in src/analysis/key_estimate.cpp with the exact operation order of today's `estimateKey` (pitched tracks in order, w = bassWeight for TrackRole::Bass else 1.0, `h[pc] += w * double(duration)` or `w * 1.0` for count; in `shipped` with a non-empty chord map `h[pc(chords.back().root)] *= finalRootBoost`; k 0..11, major then minor, legacy = first strictly greater r from {C major, -2.0}; `pearson` body copied verbatim)
- [x] T009 [US1] Make `estimateKey` in src/analysis/analysis.cpp a wrapper (`NotesAndFinalChord` -> Shipped, `NotesOnly` -> NotesOnly, default options; returns `KeyEstimate{legacyKey, legacyScore}`), remove its profile tables and 24-key loop, and update the comment in include/midigenesis/analysis/analysis.h (signature unchanged); leave promptAdherence's call in src/analysis/analysis.cpp unchanged (FR-016, plan A8)
- [x] T010 [US1] Run `core.r6_key_shipped_equivalence`, `core.metric_baseline`, `core.regression_library` and tests/unit/test_analysis.cpp's suite; all pass with no pin or golden file edited (`git diff --stat tests/fixtures` empty)

## Phase 4: User Story 2 - Notes-only mode never reads the chord map (P1)

**Goal**: `notes_only` results are byte-identical across chord-map variants; only `shipped` reads the chord map.
**Independent test**: `core.r6_key_notes_only_ignores_chords`.

- [x] T011 [P] [US2] Write tests/r6/theory/key/key_notes_only_ignores_chords_check.cpp: for each equivalence composition build variants (chord map removed; last stored chord root set to each other pitch class; chord map replaced by I-IV-V-I in C over the same length; a chord map added when absent) and compare `toJson(estimateKeyWith(c, {mode=NotesOnly})).dump()` strings; negative self-test: the same comparison in `shipped` mode must find at least one difference across the set (US2-2); a `notes_only` request with finalRootBoost 3.0 reports `final_root_boost` null and `final_root_boost_applied` false (US2-3); print `r6_key_notes_only_ignores_chords_check: OK (...)`
- [x] T012 [US2] Register `core.r6_key_notes_only_ignores_chords` in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION `r6_key_notes_only_ignores_chords_check: OK`); confirm it fails before T013
- [x] T013 [US2] Implement in src/analysis/key_estimate.cpp: the D7 key (`tied_keys` = keys with |r - best| <= 1e-9 sorted by tonic then major first; `key` = first; `tied` = size > 1), the runner-up (first in D7 order among the best-scoring keys other than `key`, within 1e-9 of that second score; margin = score - runner-up score, 0 on a first-place tie), undefined input (`empty` iff sum of the final vector == 0; `flat_distribution` iff sum > 0 and all 12 equal; key/score/runner_up/margin null, tied_keys empty), and `toJson` (canonical, sorted keys; fields of data-model.md; `final_root_boost` null in notes_only); `notes_only` never reads `c.chords`
- [x] T014 [US2] Run `core.r6_key_notes_only_ignores_chords` and `core.r6_key_shipped_equivalence`; both pass

## Phase 5: User Story 3 - Frozen-definition results with cited profiles and documented parameters (P2)

**Goal**: kk and temperley profiles, input and bass_weight/final_root_boost options, D7 key and null key, metadata, refusals, the adherence guard; one estimator only.
**Independent test**: `core.r6_key_modes`.

- [x] T015 [P] [US3] Write tests/r6/theory/key/key_modes_check.cpp: (a) 48 profile values equal section 12.1 of docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (copied into the test with the section reference) and `keyProfileInfo` status `agreed_implementations`; (b) worked examples with bassWeight 1.0, notes_only, duration: 12a kk C major 0.9061 / A minor 0.7142 / margin 0.1919; 12a temperley C major 0.8618 / F major 0.6065; 12b temperley A minor 0.6490 / C major 0.6065; 12c temperley C major tied [C major, C minor], runner-up C minor, margin 0; 12d kk G major 0.9061 / E minor 0.7142 (all to 4 decimals); (c) augmented triad C, E, G# equal durations, kk: key C major, tied [C major, E major, Ab major], legacy_key Ab major; (d) every result's JSON carries all FR-009 fields; (e) the `.mid`/`.mgl` pair of every dev passage whose `.mgl` declares a Bass-role track: same key and scores within 1e-12 at bassWeight 1.0, print the count that differ at 2.0; (f) bassWeight or finalRootBoost NaN, inf, 0 or -1 -> `key.invalid_option` naming the field; `keyOptionsFromJson` with an unknown name, profile `as` or match `euclidean` -> `key.unknown_option`; (g) empty (no notes; only zero-duration notes) and flat (all 12 pcs equal duration; and a case made flat only by the bass weight) inputs -> key null, reason `empty`/`flat_distribution`, tied_keys empty, for both profiles and inputs; (h) structure adherence: a section with a flat chromatic distribution and a requested C major key gives a failed `section.key_estimate` item with "flat pitch-class distribution"; (i) source scan of src/ and include/ under the repo root (whitespace and trailing `.0` normalised): the first five values of each profile vector and the 24-key rotation idiom occur only in src/analysis/key_estimate.cpp, and a planted copy in a temporary directory is detected; print `r6_key_modes_check: OK (...)`
- [x] T016 [US3] Register `core.r6_key_modes` in tests/core/CMakeLists.txt (args: repo root; PASS_REGULAR_EXPRESSION `r6_key_modes_check: OK`); confirm it fails before T017
- [x] T017 [US3] Implement in src/analysis/key_estimate.cpp: the temperley table (section 12.1), `keyProfileValues`, `keyProfileInfo` (citation, doi, provenance, status per profile), option validation (`key.invalid_option`: "bass_weight"/"final_root_boost" must be finite and > 0) and `keyOptionsFromJson` (`key.unknown_option`; accepts profile kk|temperley, mode shipped|notes_only, input duration|count, match pearson only)
- [x] T018 [US3] FR-019 in src/analysis/structure_adherence.cpp: in the `section.key_estimate` branch call `estimateKeyWith(part, {mode=NotesOnly})`; if `key` is null add the item failed with "flat pitch-class distribution"; otherwise compare `legacyKey` and print `legacyScore` exactly as today (no change for defined input)
- [x] T019 [US3] Write docs/lab/engineering/rounds/round6/contracts/key-estimate.md per spec FR-015: options and defaults; kk and temperley tables with source, provenance and status; Pearson matching; input; bass_weight (Bass role only, SMF GM programs 32-39, no-op on the MG-725 .mid fixtures, E52 ablation null on .mid, reference comparisons at 1.0 with input format stated) and final_root_boost (stored order, applied flag) as documented deviations; D7 key, runner-up, margin, undefined input with key null; legacy fields and the callers that read them; major/minor-only output; bit-exactness conditions (/fp:precise, mismatch elsewhere is a finding); `as` not implemented (MG-876) and the AS 2013 first/last-eight-measures caveat
- [x] T020 [US3] Run `core.r6_key_modes` and the existing structure-adherence tests; all pass

## Phase 6: Polish and cross-cutting

- [x] T021 Re-run `cmake --preset windows-msvc` (new sources), build windows-msvc-release through the build token (below-normal, -j 8); confirm `governance.qt_free_core` passes and no Qt include appears in key_estimate.h/.cpp
- [x] T022 Merge main again (commit the merge at once), then the test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_key_modes|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)"` prints `Total Tests: 3`
- [x] T023 Run the three named tests with `R6RX='^^(core\.r6_key_modes^|core\.r6_key_shipped_equivalence^|core\.r6_key_notes_only_ignores_chords)'` (preamble P5) and the full Release ctest through the build token (`--timeout 900`); all pass; core-release build and tests are left to the lead's gate (B6)
- [x] T024 Write evidence under .autonomy/evidence/MG-736/: `<test>.log` for each named test and `release-full.log`, each with command, exit code, log sha256 and revision; no credentials, personal data or absolute user paths in results (FR-017)
- [x] T025 Checklist count: `grep -c "\- \[ \]" specs/736-mg-736-single-key-estimate-module-with-shipped-and-note/checklists/*.md` prints 0 for each file; slot clean; final P9 report to the lead

## Dependencies

- Phase 1 -> Phase 2 (T004 golden must be committed before T008/T009 touch the estimator) -> US1 -> US2 and US3.
- US2 needs US1's histogram path (T008) and adds the D7 fields and `toJson`; US3 needs T008 and T013.
- T011 and T015 are on disjoint files and can be written in parallel once T005 exists.

## Parallel example

- After T005: T011 (key_notes_only_ignores_chords_check.cpp) and T015 (key_modes_check.cpp) in parallel.

## Implementation strategy

MVP = Phase 1-3 (US1: the module exists, `estimateKey` delegates, legacy equivalence proven). Then US2 (non-circular
`notes_only`, D7 key, null key), then US3 (profiles, options, adherence guard, contract). Commit after every phase.
