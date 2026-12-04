---
description: "Task list for MG-661 (R6-049) Human-referenced bands and style-band diagnosis"
---

# Tasks: Human-referenced bands and style-band diagnosis

**Input**: Design documents from `specs/661-mg-661-human-referenced-bands-and-style-band-diagnosis/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/style-bands.md, quickstart.md

**Tests**: required (test-first). Named tests: `core.r6_style_bands`, `core.r6_genre_soft_ranges`,
`governance.r6_style_band_sources`. Each test task is written and seen failing (or not compiling) before the
implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Confirm the frozen reference file docs/lab/engineering/rounds/round6/style-bands-sources.json (52 sources, 16 mapping rows, 0 bands; committed in the plan commit) is unchanged since the plan commit (`git log --oneline -- docs/lab/engineering/rounds/round6/style-bands-sources.json`)
- [ ] T002 [P] Create the planted fixture tests/fixtures/r6_style_bands/planted_bands.json (schema mg.style_bands_sources.v1, labelled "planted test data, not a reference": 2 planted sources, mapping rows with definition_match true and false, one valid band "pop_rock"/"harmony.chord_tone_ratio" [0.6, 0.8] quoting "60" and "80" with scale 100, and six defective bands: unlisted source, unmapped measure, mismatched definition, missing locator, low > high, duplicate of the valid band) plus tests/fixtures/r6_style_bands/malformed.json (wrong schema)

## Phase 2: Foundational

- [ ] T003 Declare StyleBand, StyleBandMapping, StyleBandRefusal, StyleBandSet, StyleBandDiagnosisEntry, StyleBandDiagnosis, parseStyleBandSources, builtinStyleBands, findStyleBand, diagnoseStyleBands, styleBandDiagnosisToJson in include/midigenesis/analysis/metric_registry.h (bands "low, high (in the metric's normalized 0..1 scale)"; codes per contracts/style-bands.md)
- [ ] T004 Register core.r6_style_bands and core.r6_genre_soft_ranges (mg_core_tests programs r6_style_bands_check, r6_genre_soft_ranges_check with MG_FIXTURE_DIR and MG_DOCS_DIR definitions) in tests/core/CMakeLists.txt and governance.r6_style_band_sources (`python -I`, PASS "style band sources: OK") in tests/governance/CMakeLists.txt

## Phase 3: User Story 1 - Only cited, measure-matched bands exist (P1)

**Goal**: loader with refusal codes, built-in table equal to the frozen file, governance check against the lit records.
**Independent Test**: core.r6_style_bands (loader part) and governance.r6_style_band_sources.

- [ ] T005 [P] [US1] Write tests/core_standalone/r6_style_bands_check.cpp loader part: frozen file parses and equals builtinStyleBands() (source keys, mapping rows, bands); planted file accepts exactly the valid band with full citation (US1 sc1) and refuses the six defects with style_band.source_not_listed, .unmapped_measure, .measure_mismatch, .missing_citation, .bad_range, .duplicate (US1 sc2-5, 7, 8); malformed file fails with style_band.bad_file and no bands (US1 sc9); findStyleBand returns the valid band and nothing for refused ones
- [ ] T006 [P] [US1] Write tests/governance/r6/style_bands/check_style_band_sources.py (python -I): frozen file vs docs/lab/paper/lit/C13.json, C15.json, C16.json (quote == finding, locator equal, every digit-bearing link listed, mapping sources listed, metric ids in docs/metrics/metric-registry.json, band numbers == quoted / scale and quoted strings inside the quote, status consistency, C++ table counts in src/analysis/metric_style.cpp equal the file); self-test on mutated copies proving a changed band number, an unlisted source and a mismatched-measure band are detected (US1 sc6); prints "style band sources: OK"
- [ ] T007 [US1] Implement parseStyleBandSources (check order: missing_citation, source_not_listed, unmapped_measure, measure_mismatch, bad_range, duplicate; bad_file for invalid JSON/schema), builtinStyleBands (compiled 52 source keys, 16 mapping rows, 0 bands) and findStyleBand in src/analysis/metric_style.cpp
- [ ] T008 [US1] Build windows-msvc-release and run core.r6_style_bands (loader part) and governance.r6_style_band_sources until green; commit WIP

## Phase 4: User Story 2 - Diagnose a song against the bands (P2)

**Goal**: per-band status, deviation, penalty, citation and labels.
**Independent Test**: core.r6_style_bands (diagnosis part).

- [ ] T009 [US2] Extend tests/core_standalone/r6_style_bands_check.cpp: planted band diagnosed for values inside (within, 0), below/above (relative deviation, penalty min(1, d/0.25), advisory), unknown value (unknown, no deviation), style without bands (no entries, note), labels "soft reference, not quality" and "loop-vs-form discrimination: unvalidated" present; refused bands never appear (US2 sc1-5)
- [ ] T010 [US2] Implement diagnoseStyleBands and styleBandDiagnosisToJson in src/analysis/metric_style.cpp
- [ ] T011 [US2] Build and run core.r6_style_bands until green; commit WIP

## Phase 5: User Story 3 - Genre specialist treats every range as soft (P2)

**Goal**: soft deviation/penalty for style-metric targets, band targets, `soft` flag in JSON.
**Independent Test**: core.r6_genre_soft_ranges.

- [ ] T012 [US3] Write tests/core_standalone/r6_genre_soft_ranges_check.cpp: review a song with a style metric slightly outside (deviation > 0, penalty < 1, info finding with "soft target"), far outside (penalty capped at 1, still advisory, no error), inside (0/0, met); every tempo/harmonic_rhythm/metric:/band: target soft and meter/key_mode/role:/engine: not soft in genreReviewToJson; band target present with the planted band's citation via GenreOptions::styleBands, absent with the built-in set (US3 sc1-5)
- [ ] T013 [US3] Add GenreTarget::soft and GenreOptions::styleBands in include/midigenesis/orchestration/genre_specialist.h
- [ ] T014 [US3] Implement soft metric targets (gen::rangeDeviation with 1e-9 tolerance, gen::softRangePenalty), band:<metric id> targets and the "soft" JSON field in src/orchestration/genre_specialist.cpp
- [ ] T015 [US3] Build and run core.r6_genre_soft_ranges and the existing genre suites (`ctest -R "orch|genre"`) until green; commit WIP

## Phase 6: Polish & Cross-Cutting

- [ ] T016 [P] Write docs/lab/engineering/rounds/round6/style-bands.md (reference set, matching rule, mapping table, 0 bands result, refusal codes, soft ranges, labels, follow-up proposal)
- [ ] T017 Merge main into the slot (resolve and commit at once), rebuild windows-msvc-release
- [ ] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges|governance\.r6_style_band_sources)"` reports Total Tests: 3
- [ ] T019 Run the three named tests and the full Release ctest (-j 8, below-normal); core-release build and tests skipped (B6, gate covers)
- [ ] T020 Write evidence under .autonomy/evidence/MG-661/<UTC stamp>/ (commands, exit codes, log sha256, revision) and commit
- [ ] T021 Confirm `grep -c "\- \[ \]" specs/661-mg-661-human-referenced-bands-and-style-band-diagnosis/checklists/*.md` prints 0 for every file; prepare the P9 report

## Dependencies & Execution Order

- Setup (T001-T002) -> Foundational (T003-T004) -> US1 (T005-T008) -> US2 (T009-T011) -> US3 (T012-T015) -> Polish.
- US2 depends on US1 types; US3 depends on US1/US2 (band targets use the diagnosis).
- Parallel: T002 with T001; T005 with T006 (different files); T016 with any US phase.

## Implementation Strategy

MVP = US1 (honest band store with refusals and governance). Then US2 diagnosis, then US3 soft ranges. Commit WIP after
each phase.
