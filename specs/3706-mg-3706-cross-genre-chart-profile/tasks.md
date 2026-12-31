# Tasks: Cross-genre CHART profile from human-song ranges (MG-3706)

**Input**: Design documents from `specs/3706-mg-3706-cross-genre-chart-profile/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**Predecessor**: MG-3705 (statistics). T001-T031 may be implemented on synthetic inputs before MG-3705 lands; T032-T035
need the real statistics and run only after MG-3705 passes. T009 (declaration resource) must land before MG-3705
computes its statistics.

**Tests**: requested by the spec (independent tests per story, SC-001..SC-009); all inputs synthetic, none read the
Lakh dataset.

**Story order**: all three P1 stories are needed; they are implemented in dependency order US3 (operators) → US2
(screen) → US1 (build), then US4 (P2, scoring and guard).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Create `tests/resources/analysis/range/` with a README line stating "synthetic inputs only; no Lakh content" and register check executables `analysis.range_profile`, `analysis.edit_operators` and `analysis.range_migration` in `tests/analysis/CMakeLists.txt` (labels as the neighbouring analysis checks; not `history`/`full`)
- [x] T002 [P] Add empty headers `include/midigenesis/analysis/edit_operators.h` and `include/midigenesis/analysis/range_profile.h` and sources `src/analysis/edit_operators.cpp`, `src/analysis/range_profile.cpp` to the mg_core target in `src/analysis/CMakeLists.txt` (or the core source list that holds `profile_calibration.cpp`)

## Phase 2: Foundational (blocking)

- [x] T003 Capture pre-feature goldens: run analyze and chart analysis with `funk`, every other built-in profile, `industrial` and `industrial-v2` on the funk and industrial fixtures of the MG-3683 migration pins (`tests/analysis/profile_calibration_check.cpp`) and store the outputs under `tests/resources/analysis/range/goldens/` BEFORE any change to `src/analysis/analysis.cpp`
- [x] T004 Write `tests/analysis/range_migration_check.cpp`: re-run T003's commands and compare byte for byte (SC-001, FR-017)
- [x] T005 Add the counter-based generator (research.md R2: block i = sha256("mg3706|<file sha256>|<op>|<seed>|" + i), 64-bit words, rejection sampling for choice, Fisher-Yates permutation) in `src/analysis/edit_operators.cpp` with its declaration in `include/midigenesis/analysis/edit_operators.h`
- [x] T006 Extend `WeightProfile` in `include/midigenesis/analysis/analysis.h` with `sides`, `bounds`, `widths` maps and `rangeProfile(p)`; existing profiles leave them empty
- [x] T007 Add the range branch to `termFit` and `compositeScore` in `src/analysis/analysis.cpp`: lower `v >= b ? 1 : max(0, 1 - (b - v)/w)`, upper `v <= b ? 1 : max(0, 1 - (v - b)/w)`, unknown → 0 and listed, composite = mean over all terms; built-in and banded branches untouched (FR-012, FR-013)
- [x] T008 Make `profileVersion` return the resource version for range profiles (`range-<genre>`) in `src/analysis/analysis.cpp`
- [x] T009 Convert research's side declaration (research/paper 8dab39e11a `docs/lab/research-review-audit/lakh-range-sides-v1.tsv`, sha256 205798698a477698d1dd7de9166ad575371e5f4e2993b5aee6f2fb30ea08cc62, declared 2026-12-18T16:44Z) into `resources/analysis/range/declaration-v1.json` (`mg.range_declaration/1`: low → "lower", high → "upper", excluded/none recorded but never terms, "reason non-empty" verbatim, family by id prefix per research-lakh.md section 12, terms in row order, `declared_utc`, source sha256 and commit) with manifest entry `analysis.range.declaration-v1` in `resources/MANIFEST.json`; refuse the conversion when the source sha256 differs (FR-001, FR-003)

**Checkpoint**: migration test passes; range arithmetic available.

## Phase 3: User Story 3 - Produce the damaging-edit variants (P1)

**Goal**: C0-C10 variants of a MIDI list, with eligibility rows. **Independent test**: planted MIDI vs hand-derived notes; byte-identical reruns.

- [x] T010 [P] [US3] Planted MIDI fixtures and hand-derived expected notes for each operator in `tests/resources/analysis/range/ops/` (one lead lane, one other pitched lane, one drum lane; a lane with one velocity; a lane at the genre median; a drum-only file)
- [x] T011 [US3] Call MG-3704's shared lead-lane function (rule `mg3706-highest-median-30pct-v1`: highest-median pitched track with at least 30% bar coverage; ties go to the lower index; else "no lead lane") from `src/analysis/edit_operators.cpp`; add no second implementation (FR-021)
- [x] T012 [US3] Implement C0-C10 per FR-019 on the lead lane as a (chunk, channel) unit (format 0: one channel of the chunk; other channels byte-identical) and research.md R3 (out-of-range notes kept; C6 tick-0 rule; C7 four bars from the first note's bar on the meter map; C8 pitch classes sounding in other pitched non-drum tracks at the onset; C9 P5/P95 ±10 within 1..127; C10 round-half-away-from-zero((G - m)/2)) in `src/analysis/edit_operators.cpp`
- [x] T013 [US3] Implement the variant writer (one process for a list, `--jobs`, rows sorted by source sha256, op, seed; status ok|failed|no_lead; eligible = at least one note changed; header comments naming R2, R3, R4 and G) in `src/analysis/edit_operators.cpp`
- [x] T014 [US3] Add `studio range variants` (contracts/cli.md; C10 without `--genre-median` → exit 2 `studio.usage.range`) in `src/cli/studio/studio_range.cpp` and register the command group with the studio dispatcher
- [x] T015 [US3] Write `tests/analysis/edit_operators_check.cpp`: each operator vs expected notes, C0 identity, not-eligible rows, failed row for a truncated MIDI, byte-identical reruns, a lead-rule tie resolved by the shared function, a format-0 file whose lead is one channel of the single chunk (other channels byte-identical after every operator)
- [x] T016 [US3] Time 6,600 synthetic variants at `--jobs 8` and record the result in `specs/3706-mg-3706-cross-genre-chart-profile/evidence/timing.md` (SC-008)

## Phase 4: User Story 2 - Screen candidate metrics (P1)

**Goal**: one aggregate screen record per genre. **Independent test**: planted inputs where each metric fails exactly one rule.

- [x] T017 [P] [US2] Planted inputs in `tests/resources/analysis/range/screen/`: a statistics file with the FR-002 fields (one genre, metrics each built to fail one of S1..S9), a planted E-41 subset, a determinism table, scored variant tables for sets `funk` and `lakh0` (synthetic rows only)
- [x] T018 [US2] Implement the statistics reader (FR-002 fields for rotation 0; missing → `range.statistics_field` naming genre, metric, field) in `src/analysis/range_profile.cpp`
- [x] T019 [US2] Implement rules S1, S8 and S9 (FR-004, FR-005: excluded list, velocity-dependent = E-41 velocity_scale not "invariant"+"holds", time_shift "fails", transpose and tempo_scale must be "holds") and S7 (FR-007 preconditions) in `src/analysis/range_profile.cpp`
- [x] T020 [US2] Implement S2, S3 (unknown share <= 10%, IQR > 0, mode share <= 80%) and S4 (determinism) in `src/analysis/range_profile.cpp`
- [x] T021 [US2] Implement S5 edit robustness (FR-009: C0 noise floor = max |diff| over C0 reruns, floor 1e-6; destructive C1/C2/C5/C7/C8 toward the good side on > 5% → fail; C3/C4/C9 beyond floor on any eligible file → fail; C6 beyond floor on > 5% → fail; unknown-after-edit counts as moved, never as toward the good side; denominators = eligible files with known original; per set and seed) in `src/analysis/range_profile.cpp`
- [x] T022 [US2] Implement S6 (section 12 order: rounds over form, groove, development, texture, tension/harmony, melody, each taking the next metric of each family in sides-file row order, skipping empty families; connected components of |Spearman| > 0.8 among survivors, keep the earliest in that order; missing pair = no edge, listed), then the section 12 order over the cluster survivors with the cap of 8 and the floor of 3 (`no_profile` with reason) in `src/analysis/range_profile.cpp`
- [x] T023 [US2] Write the `mg.range_screen/1` record (aggregate only; sorted keys; every declared metric once in declaration order; input pins) and add `studio range screen` in `src/cli/studio/studio_range.cpp`
- [x] T024 [US2] Write the screen cases in `tests/analysis/range_profile_check.cpp`: each planted metric fails its intended rule with the right first_failure (operator, seed, set, count/denominator), byte-identical rerun, the section 12 round-robin order (a planted case with 12 survivors over 4 families giving the hand-derived 8 and cluster winners), screen time under 1 minute (SC-008)

## Phase 5: User Story 1 - Build a genre profile (P1)

**Goal**: pinned `mg.range_profile/1`. **Independent test**: planted declaration + statistics + screen → hand-computed bounds, byte-identical.

- [x] T025 [P] [US1] Planted declaration (early and late `declared_utc`), statistics (eligible and descriptive-only genres) and expected profile golden in `tests/resources/analysis/range/build/`
- [x] T026 [US1] Implement the builder (FR-012..FR-015: bound = P5 lower / P95 upper, width = P75 - P25 > 0, terms 3..8 from the screen's kept_order, attribution, disclaimer, input sha256 pins, quantile rule copied; refusals `range.declaration_late`, `range.genre_ineligible`, `range.too_few_terms`, `range.screen_pins`, `range.declaration`) in `src/analysis/range_profile.cpp`
- [x] T027 [US1] Implement `readRangeProfileDocument` and lookup by name `range-<genre>` from manifest resources `analysis.profile.range-<genre>` in `src/analysis/range_profile.cpp` and `weightProfileFor` (`src/analysis/analysis.cpp`), malformed → `score.unknown_profile` naming the reason
- [x] T028 [US1] Add `studio range build` in `src/cli/studio/studio_range.cpp` (exit codes per contracts/cli.md)
- [x] T029 [US1] Write the build cases in `tests/analysis/range_profile_check.cpp`: bounds vs hand values, every refusal, non-declared metric never a term, byte-identical rerun, and the `studio range` exit codes 2, 3, 5, 6 and 7 of contracts/cli.md (SC-009)

## Phase 6: User Story 4 - Score with a range profile, existing numbers unchanged (P2)

**Goal**: analysis reports range terms; suggest refuses. **Independent test**: planted profile term values; migration test.

- [x] T030 [US4] Report range terms in analysis and chart analysis (`src/analysis/chart_analysis.cpp`, the analyze composite writer): per term metric, side, bound, width, value or null, unknown, score; composite; version; sha256; genre mapping (funk → range-rnb; industrial → range-electronic, Metal descriptive only; research-lakh.md section 13); disclaimer "outside the human range of transcriptions in this genre; not a quality measure" (FR-016); selection only by name (FR-018a)
- [x] T031 [US4] Refuse range profiles in `src/cli/suggest.cpp` with "Range profiles unsupported" (FR-018); write the scoring cases in `tests/analysis/range_profile_check.cpp`: hand values to 1e-12 (SC-002), half-width outside → 0.5, 1,000-move "toward the median" sweep with 0 rises (SC-003), unknown → 0, suggest refusal; rerun `analysis.range_migration`

## Phase 7: Real data (after MG-3705 passes; outputs in MidiGenesis-tmp, aggregates committed)

- [ ] T032 Write variants of the funk 200 (v3-best frame, status.tsv sha256 ad54fd92…) and the genre's 200 fold-0 Lakh files (lowest sha256("3706:" + md5)), seeds 1-3, into MidiGenesis-tmp; score them with `studio metrics batch` (MG-3703); produce the determinism record (two batch runs on 20 files of each set, compared per metric, S4); record the commands and table sha256 in the ledger note only
- [ ] T033 Run `studio range screen` per eligible genre and commit each record as `resources/analysis/range/screen-<genre>-v1.json`
- [ ] T034 Run `studio range build` per genre with at least 3 kept terms; commit `resources/analysis/profiles/range-<genre>.json` and its manifest entries; add the range resources to the release-packaging exclusion until research clears the label licence (research.md R8)
- [ ] T035 Hand each profile sha256 and screen record (with its C1-C10 results, SC-007) to MG-3707 and research

## Phase 8: Polish

- [x] T036 [P] Scan the feature diff per SC-006 (no MIDI outside `tests/resources/analysis/range/`, no MidiGenesis-tmp or Lakh path, no md5/sha256-led tab rows) and record the result in `specs/3706-mg-3706-cross-genre-chart-profile/evidence/data-boundary.md`
- [x] T037 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB4.md, sha256 96d7854de8, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: analysis.range_* nos. 5494-5512 and 5542, edit_operators nos. 5497-5500 Passed) Targeted tests after the final `git merge main`: `ctest -R "^analysis\.(range_|edit_operators)"`, the analysis, CLI and studio suites, and `ctest --preset agent-ninja-product` (CMake and tests changed)

## Dependencies

- Setup → Foundational → US3 → US2 → US1 → US4 → Real data → Polish. T003 precedes T006-T008. T009 must precede MG-3705's statistics run (independent of code).
- US2 depends on US3's variant list format; US1 depends on US2's screen record; US4 depends on T006-T008 and T027.

## Parallel Opportunities

- T001/T002; fixtures T010, T017, T025 alongside code in their phases; T036 alongside T037 preparation.

## Implementation Strategy

MVP = Phases 1-3 + T018-T023 + T026-T027 on synthetic inputs (a planted profile can be built and scored). Real
profiles (Phase 7) wait for MG-3705. Commit after each task.

## Amendments 10/11 and lead requests (2026-12-18)

- [x] T040 Version suffix as a build parameter (default v1), `rangeProfileResourceId`, dialect proxies (metal if built,
  else electronic), amended-rules sha pinned in the profile inputs (range_profile.h/.cpp, test build)
- [x] T041 Gate state with agreement field, range.agreement_failed, not-yet-validated label; planted tests for each
  state (range_profile.cpp, tests guard)
- [x] T042 FR-024 reporting-only range report in `studio chart analyze --profile` (chart_analysis.cpp,
  rangeTermReport; test report)
- [x] T043 FR-025 per-source block and flags (readGenreStatistics by_source, buildRangeProfile; test sources)
- [x] T044 Amendment 14: unsuffixed names, latest-lock resolution, lock date and sha prefix labels (range_profile.cpp,
  analysis.cpp; test guard)
- [x] T045 Amendment 15: term cap 8/16, candidate range-<genre>-c16, candidate never a target, lock by sha for running
  work, unscored diagnostics (range_profile.cpp, chart_analysis.cpp; test candidate)
