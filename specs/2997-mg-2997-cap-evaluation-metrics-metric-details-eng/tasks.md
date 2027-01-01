# Tasks: MG-2997 Metric details

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/metrics-details.md

**Tests**: required (each AC has a named test); feature regex `^backlog\.mg_2997\.(ac01_contributing_tracks|ac02_repeated_blocks_cap|ac03_signed_track_span|ac04_sampled_coverage|ac01_planted)$`; regression regex `^(core\.metric_|core\.r6_studio_catalog_|governance\.interface_index|cli\.r6_metric_card)`.

## Phase 1: Setup

- [ ] T001 Create `include/midigenesis/analysis/metric_details.h` with `kMetricDetailsSchema = "mg.metric.details/1"`, `detailedMetricIds()` (the four ids of FR-001) and `metricDetails(const Composition&, std::string_view id, const std::optional<std::string>& track)`; declare `detail::harmonicDetails`, `formDetails`, `alignmentDetails`, `gridDetails` in `src/analysis/metric_families.h`

## Phase 2: Foundational

- [ ] T002 In `src/analysis/metric_details.cpp`: dispatch by id; refusals `analysis.details.unknown_metric` (lists the four ids), `analysis.details.track` (unknown name lists the track names; a track given for an id other than `texture.onset_alignment_excess`); common fields schema, metric, raw, value, unknown_reason; parity guard: raw, value and unknown equal to the id's MetricValue from `computeAllMetrics`/`computeExtendedMetrics`, else `analysis.details.parity`; when unknown, raw and value are null and the family section holds only what the metric reports
- [ ] T003 Add `src/cli/studio/studio_metric_details.cpp` with `addMetricDetailsCommand` (positional id, value option `track`, reads `--input`, prints the result, exit 2 on the usage refusals, exit 1 on parity); declare it in `src/cli/studio/studio_core.h` beside line 243 and call it in `src/cli/studio/studio_commands.cpp` after line 233; no CMake source edit (`src/cli/studio/studio_sources.cmake` globs `studio_*.cpp`), re-run `cmake --preset` after adding the file
- [ ] T004 Create `tests/core_standalone/metric_details_check.cpp` (modes harmony, form, alignment, grid, planted; songs built in code) and register the five tests `backlog.mg_2997.*` in `tests/core/CMakeLists.txt` after lines 168-174 (PASS_REGULAR_EXPRESSION `metric_details_check: OK [(]<mode>[)]`, planted `metric_details_check: OK planted [(]6 rejected[)]`, TIMEOUT 300)

## Phase 3: User Story 1 - tracks, roles, chord source (P1)

**Independent test**: piano, bass, drums and 8 chord events list piano and bass with roles and "song chord events: 8"; no chord events gives kind "none" and unknown.

- [ ] T005 [US1] `detail::harmonicDetails` in `src/analysis/metric_harmonic.cpp`: per pitched track (name or "Track N", stored role) overlap ticks with `c.chords` and chord-tone ticks summed exactly as `harmony.chord_tone_duration` (honouring declared tensions), share = chord_tone / overlap; chord_source `{kind: "song chord events", count, first, last, span_bars}` or `{kind: "none"}`
- [ ] T006 [US1] Mode `harmony` in `tests/core_standalone/metric_details_check.cpp` -> `backlog.mg_2997.ac01_contributing_tracks`

## Phase 4: User Story 2 - repeated blocks and cap (P2)

**Independent test**: AABA (8-bar sections) lists the three A runs with tracks per statement, covered/bars equals raw; a 300-bar song gives `cap_reached: true`, `compared: [1, 256]`.

- [ ] T007 [US2] `detail::formDetails` in `src/analysis/metric_form.cpp` from `build(c)`: the maximal runs counted at lines 160-177 (statement_start_bar, repeat_start_bar, length_bars, lag_bars), tracks with at least one onset in each statement, covered_bars, compared_bars, `cap_reached` when song bars exceed `kFormMaxBars` (256)
- [ ] T008 [US2] Mode `form` -> `backlog.mg_2997.ac02_repeated_blocks_cap`

## Phase 5: User Story 3 - signed value, track and span (P2)

**Independent test**: bass with the kick gives a positive excess for (Bass, Drums), span [1, 16]; a pad avoiding the drums gives a negative one; `--track Bass` keeps only Bass-led pairs and their mean; an unknown name is refused.

- [ ] T009 [US3] `detail::alignmentDetails` in `src/analysis/metric_coordination.cpp`: the per-pair (lead, other, share, reference, excess signed) values that `onsetAlignment` (line 85) averages, `span: [1, n]` from `songBars` (line 58); with a track, the pairs where lead is that track and `track_mean`
- [ ] T010 [US3] Mode `alignment` -> `backlog.mg_2997.ac03_signed_track_span`

## Phase 6: User Story 4 - sampled coverage (P3)

**Independent test**: a 32-bar song with the last onset in bar 30 reports sampled 30 of 32 bars, share 0.938.

- [ ] T011 [US4] `detail::gridDetails` in `src/analysis/metric_groove.cpp`: sampled_bars and sampled_slots of the `groove.complementary_coverage` grid (bars 0..last onset bar), full_bars to the last note end, `coverage_share` 0..1 rounded to 3 decimals
- [ ] T012 [US4] Mode `grid` -> `backlog.mg_2997.ac04_sampled_coverage`

## Phase 7: Polish

- [ ] T013 Mode `planted` -> `backlog.mg_2997.ac01_planted`: the result validator rejects five mutated results (raw changed; a contributing track dropped; `cap_reached` cleared on the 300-bar song; one pair's sign flipped; coverage share changed), and a forced mismatch gives `analysis.details.parity`; time each family on a 200-bar, 16-track song under 1 s (SC-003)
- [ ] T014 Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md`, `tests/cli/studio/parity/parity-map.json` and the interface index; run the feature and regression regexes; confirm the metric goldens are unchanged (FR-007)

## Dependencies

T001 -> T002 -> T003, T004 -> stories (independent of each other) -> T013 -> T014.

## Parallel

T005, T007, T009 and T011 touch different family files and can run in parallel after T002.

## Strategy and splits

MVP: MG-2997a = T001-T006 plus T013/T014 for harmony; MG-2997b = T007-T008; MG-2997c = T009-T012. GUI details panel: a separate studio window split.

## Phase 8: Convergence

- [ ] T015 Extend `tests/cli/studio/metric_details/metrics_details_cli.cmake` with a song over 256 bars written by the script, checking the visible line "cap reached: only bars 1-256 were compared" and `compared` [1, 256] through `midigenesis_ws` per US2/AC2 (partial)
- [ ] T016 Check in `cli.studio_metrics_details` that every pair of `--track NAME` output has lead NAME and that `track_mean` is their mean, and that the refusal message of an unknown track lists every track name, per US3/AC1 and US3/AC2 (partial)
- [ ] T017 Add unknown-value cases for form (fewer than two non-empty bars), alignment (song shorter than 2 bars) and grid (fewer than two parts) to `tests/core_standalone/metric_details_check.cpp`, checking null raw/value, the metric's own reason and no invented numbers, per Edge Cases (partial)
- [ ] T018 Record the fields beyond the data model (`nonempty_bars`, `song_bars` in form details; `text` in the CLI result) in `data-model.md` and `contracts/metrics-details.md` per plan: data model (unrequested)
- [ ] T019 Make the SC-003 timing check of `backlog.mg_2997.ac01_planted` robust under parallel ctest (RUN_SERIAL or a separate timing test) per SC-003 (partial)
