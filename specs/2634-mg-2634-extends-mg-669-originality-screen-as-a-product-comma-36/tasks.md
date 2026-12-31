# Tasks: MG-2634 Originality screen as a product command, part 2

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/screen-part2.md](contracts/screen-part2.md), [research.md](research.md)

**Feature test regex**: `^backlog\.r8_361\.`
**Regression regex**: `^(core\.r6_screen|mcp\.r6_screen|cli\.r6_studio_screen|cli\.screen_|core\.screen_|cli\.r6_studio_export_originality|backlog\.r8_360\.|core\.r6_studio_catalog_|governance\.interface_index)`

**Splits**: MG-2634a = Phase 3 (US4) + T004; MG-2634b = Phase 4 (US1); MG-2634c = Phase 5 (US2); MG-2634d = Phase 6 (US3). GUI scope picker and comparison table go to the studio window slot as a split.

**Planted faults** (mode `planted`, test `backlog.r8_361.ac01_planted`, PASS `screen_part2_check planted: OK [(]6 rejected[)]`):
1. the conflict flag dropped from a pair with one match and one no_match;
2. an `unknown` verdict counted as no_match;
3. a hit outside the given scope reported;
4. a surface text with `kScreenStatement` removed;
5. a surface text containing "plagiarism-free";
6. an interval whose low end is above its rate.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Record the default outputs before any change: run `studio screen` on `tests/fixtures/screen_modes/` (the cases used by `tests/cli/studio/screen/screen_modes.cmake`) and `score.screen` through `r6_mcp_screen_check`, and keep the reports as files under `tests/fixtures/screen_modes/` that tests/cli/studio/screen/ compares byte for byte (FR-006; reworded 2026-12-31: default_report.json was written by the program of fc642405e1, after the options were built. It guards the default from now on; it does not show that the options left the older output as it was)
- [x] T002 Create `tests/core_standalone/screen_part2_check.cpp` with a mode switch (`conflict`, `scope`, `terms`, `uncertainty`, `planted`) and synthetic material built in code (an exact copy, a re-rhythmed copy, unrelated music, a 32-bar two-track song with the copied phrase in lead bars 9-12); no files read except the source texts of T020
- [x] T003 Register `screen_part2_check` in `tests/originality_screen.cmake` with `mg_test_program(mg_core_tests screen_part2_check core_standalone/screen_part2_check.cpp)`, `target_link_libraries(... PRIVATE mg_studio_cli)` and the five tests `backlog.r8_361.ac01_conflict_observable`, `ac02_selected_scope`, `ac03_surface_terminology`, `ac05_error_uncertainty`, `ac01_planted`, each with PASS `screen_part2_check <mode>: OK`; re-run `cmake --preset windows-msvc-ninja`

## Phase 2: Foundational

- [x] T004 [P] Add `mg_screen_mode_test(backlog.r8_361.ac04 weighted)` to `tests/screen_modes_core.cmake` (AC-4 is met on main by MG-1242; no source change, FR-004)
- [ ] T005 Add to `ScreenOptions` in `include/midigenesis/analysis/originality_screen.h`: `bool uncertainty = false;`, `ScreenScope scope;` (`tracks` names, may be empty = all; `firstBar..lastBar` 1-based inclusive, 0..0 = whole song) and `bool compareDetectors = false;`; defaults leave every report unchanged

## Phase 3: User Story 4 - Error rates with their uncertainty (P3, split MG-2634a)

**Independent test**: `backlog.r8_361.ac05_error_uncertainty`

- [x] T006 [US4] Change `errorRatesJson(ScreenMode mode, double threshold)` to `errorRatesJson(ScreenMode mode, double threshold, bool uncertainty = false)` in `include/midigenesis/analysis/originality_error_rates.h` and `src/analysis/originality_error_rates.cpp`; with `uncertainty` each rate object gains `rate` (count/of), `low`, `high`, `level` 0.95 and `rule` "wilson" (z = 1.959964, formula of plan.md), and the block gains `labelled_set` naming the planted pairs of `originality_error_rates_check`; counts unchanged
- [x] T007 [US4] Pass `options.uncertainty` to `errorRatesJson` in `src/analysis/originality_screen.cpp`
- [x] T008 [US4] Mode `uncertainty` in `screen_part2_check.cpp`: combined false hits 9/100 give 0.0481..0.1623 to 1e-3; every interval equals the formula to 1e-9; 0/n and n/n have intervals with 0 <= low <= rate <= high <= 1; without the request the block equals the T001 literal (gate 4c review 2026-12-25: mode uncertainty runs as backlog.r8_361.ac05_error_uncertainty, passed in gate 4c)

## Phase 4: User Story 1 - See where the detectors disagree (P1, split MG-2634b)

**Independent test**: `backlog.r8_361.ac01_conflict_observable`

- [x] T009 [US1] Create `include/midigenesis/analysis/detector_comparison.h` and `src/analysis/detector_comparison.cpp` (Qt-free; picked up by the `mg_core` glob): `Result<Json> detectorComparisonJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold)`; expose the anonymous `referenceSong` of `src/analysis/originality_screen.cpp` line 66 as `Composition screenReferenceSong(const ScreenSource&)` in `originality_screen.h` (the old helper calls it) and read every reference through it with per-source entries `{subsystem, detector, version, score, verdict, rule, reason}`, verdict one of match | no_match | unknown | not_applicable (gate 4c review 2026-12-25: include/midigenesis/analysis/detector_comparison.h and src/analysis/detector_comparison.cpp (commit bf22827320); backlog.r8_361.ac01_conflict_observable passed in gate 4c)
- [x] T010 [US1] In `detector_comparison.cpp`, one entry per subsystem with its own existing rule: `near_literal_screen` (the source's outcome from the screen), `invariant_fingerprint` (`compareFingerprints` in `include/midigenesis/analysis/diversity.h`, match when `similarity` >= 0.8, unknown when `known` is false), `representation.interval`, `representation.contour`, `representation.onset` (`compareRepresentations` in `include/midigenesis/analysis/similarity_representations.h`, containment >= threshold as `src/analysis/originality_screen.cpp` lines 589-593), `reference_guard_run` (match when `sharesGuardRun` is true, score null; add `bool sharesGuardRun(const Composition& candidate, const Composition& reference)` to `include/midigenesis/analysis/reference_guard.h` and `src/analysis/reference_guard.cpp` over the existing `sortedKeys`/`windowKey`, the same 16-note per-track rule as `runGuard`'s `reference_run`, which stays unchanged), `factory_likeness` (not_applicable, reason "compares with the factory catalogue through a judge profile"); too few notes gives unknown with a reason (gate 4c review 2026-12-25: detector_comparison.cpp:12, :87-88 give each subsystem its own verdict; backlog.r8_361.ac01_conflict_observable passed in gate 4c)
- [x] T011 [US1] Conflict per source: `conflict` true when at least one match and one no_match; `match_side` and `no_match_side` list subsystems; unknown and not_applicable take neither side
- [x] T012 [US1] With `options.compareDetectors` add key `detector_comparison` to the report in `src/analysis/originality_screen.cpp`; otherwise no key
- [ ] T013 [US1] (as built: a reference phrase copied with a changed rhythm matches in the contour representation, but not in the top-line near-literal screen or the guard's note run; the interval steps and the invariant fingerprint keep the rhythm and don't match either) Mode `conflict` in `screen_part2_check.cpp`: exact copy all match, no conflict; re-rhythmed copy conflict with `near_literal_screen` on the no_match side and `invariant_fingerprint`, `representation.interval` on the match side; unrelated all no_match (partial: built and passing, but on the re-rhythmed copy the invariant fingerprint and the interval steps say no_match, since both keep the rhythm; the contour representation and the all_voice and combined screens are the match side; needs a spec wording note)

## Phase 5: User Story 2 - Screen a chosen part of the song (P2, split MG-2634c)

**Independent test**: `backlog.r8_361.ac02_selected_scope`

- [x] T014 [US2] In `src/analysis/originality_screen.cpp`, before screening, copy the candidate keeping only the named tracks and the notes whose onset lies in bars [first, last]; add `scope` {tracks, bars [first, last]} only when a scope was given; a scope with no notes gives outcome `not_screened` with a reason
- [x] T015 [US2] Refusals in `src/analysis/originality_screen.cpp`: a track name not in the song or bars outside the song raise `[screen.scope]`, nothing screened
- [x] T016 [US2] In `src/cli/studio/studio_screen.cpp` (`cmdScreen`, `screenCatalog` lines 121-170) add params `compare_detectors`, `tracks`, `bars`, `uncertainty`; malformed `--bars` text or first > last gives `studio.usage.bars` exit 2; `[screen.scope]` maps to `studio.validation.source` exit 3 (contract) (gate 4c review 2026-12-25: src/cli/studio/studio_screen.cpp:148-159 and the bars row at :206; backlog.r8_361.ac02_selected_scope passed in gate 4c)
- [ ] T017 [US2] In `src/mcp/tools/inspection_tools.cpp` (`screen` line 464, tool row line 628) add the same optional fields to `score.screen`
- [x] T018 [US2] Mode `scope` in `screen_part2_check.cpp`: hit for "lead, bars 9-12", clear for "bass" and "bars 1-8"; refusal for track "nope" and bars 40-50 on the 32-bar song; reports without scope equal the T001 literals for CLI and MCP (gate 4c review 2026-12-25: mode scope runs as backlog.r8_361.ac02_selected_scope, passed in gate 4c)
- [ ] T019 [US2] Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, the MCP tool reference and `tests/cli/studio/parity/parity-map.json` with their existing generators

## Phase 6: User Story 3 - Every surface says what the screen is and is not (P2, split MG-2634d)

**Independent test**: `backlog.r8_361.ac03_surface_terminology`

- [ ] T020 [US3] Mode `terms` in `screen_part2_check.cpp`: collect the `studio screen` catalog description and a `cmdScreen` report (in process, as `tests/cli/studio/parity/parity_check.cpp`), the `score.screen` tool row description and a report, a bundle `originality_screen.json` written with the originality screen option, and the `tr("...")` literals of `src/gui/originality_panel.cpp` read as source text (no Qt linked) (partial: every surface but the score.screen report, which is built by the same report code)
- [ ] T021 [US3] In the same mode require: reports, bundle file and panel contain `kScreenStatement`; descriptions contain "near-literal" and "not a judgement"; no surface contains any of plagiarism-free, plagiarism free, safe to release, legally, cleared, guaranteed original, copyright-free, no infringement (case-insensitive); a failure names the surface
- [x] T022 [US3] If a surface fails on main, fix only its wording in that source file (no behaviour change) and note it in the commit (the `studio screen` summary did not say "not a judgement"; fixed in bf22827320)

## Phase 7: Polish

- [ ] T023 Mode `planted` in `screen_part2_check.cpp`: apply the six planted faults above to in-memory copies and print `screen_part2_check planted: OK (6 rejected)` only when each is rejected (partial: faults 1, 2, 4 and 5 are in mode `planted` and as code plants outside the repository; 3 and 6 stay in modes `scope` and `uncertainty`)
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; box left open for a re-read): planted: 4 of 4 rejected; faults 3 and 6 are rejected in modes scope and uncertainty.
- [ ] T024 Build through the build token and run `ctest -R "^backlog\.r8_361\."` (6 pass) and the regression regex (green); run `ctest --preset agent-ninja-product` because tests/ and CMake files changed
- [ ] T025 Update `docs/cli/README.md` (screen options) and the ledger notes through the lead; no metric, registry row or CHART input changes

## Dependencies

T001-T005 first. US4 (T006-T008), US1 (T009-T013), US2 (T014-T019) and US3 (T020-T022) each depend only on T005 and touch `originality_screen.cpp` in separate places; run them in the split order a, b, c, d on one branch, or as separate split branches merged in that order. T023-T025 last.

## Parallel examples

- T004 beside T005.
- T009 (new files) beside T014 (screen filter); `reference_guard.cpp` is touched only by T010.
- T020 beside T016-T017 once T016 lands the catalog text.

## Implementation strategy

MVP = MG-2634a (AC-4 test name and AC-5 intervals, about 1 h), then MG-2634b (AC-1), MG-2634c (AC-2), MG-2634d (AC-3).

## Gate 4c review (2026-12-25)

- T017 stays open: src/mcp/tools/inspection_tools.cpp's score.screen has no compare_detectors, bars or uncertainty fields.
- T001, T005, T013, T019-T021, T023-T025 stay open: no before-change byte baseline, ScreenScope type replaced by firstBar/lastBar without an amendment, the conflict/terms/planted modes carry partial notes (4 of 6 plants), references and docs not regenerated for the new options; converge.md is a writer's draft, not an outside verdict. Checklist items left for an outside reader.
