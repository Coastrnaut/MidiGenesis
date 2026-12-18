---
description: "Tasks for MG-3715 v4 per-title pass check (one CHART: graded terms × gate)"
---

# Tasks: MG-3715 v4 per-title pass check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/target.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-005; test names `analysis.fault_*`, `cli.fault_check*`).
Rewritten 2026-12-18 for owner decision 270 before any implementation task was ticked.

## Phase 1: Setup

- [ ] T001 Add `src/analysis/v4_target.cpp`, `src/analysis/v4_target_faults.cpp` and `include/midigenesis/analysis/v4_target.h` (mg_core globs src/analysis; re-run the configure preset)
- [ ] T002 [P] Write the synthetic rules `resources/target/chart-synthetic-funk.json` and `resources/target/chart-synthetic-metal.json` (two genres, different term lists, sides and exclusions; schema `mg.target.chart/1`, provenance "synthetic", threshold, terms with "p5 ≤ p25 ≤ p75 ≤ p95", range_terms, gate limits 0.05 / 5 / 0.15 / 1 / 0.125, the funk lane names with class, role and program, program ranges, the six families of data-model.md)
- [ ] T003 Add the rules files to `resources/MANIFEST.json` with its sha256 (LF-folded, as the manifest records)

## Phase 2: Foundational

- [ ] T004 Declare the API in include/midigenesis/analysis/v4_target.h: rules structs, `parseChartRules`, `termScore`, `SongInput`, `loadChartInput`, `loadMidiInput`, `metricValues`, `Fault`, `locateFaults`, `checkTarget`, `scoreTarget`
- [ ] T005 Implement `parseChartRules` with every validation of data-model.md ("threshold in [0, 1]; 1..16 terms; unique metrics; side lower|upper; p5 ≤ p25 ≤ p75 ≤ p95 with p5 < p75 (lower) or p25 < p95 (upper); range terms p5 ≤ p95"; unknown keys refused) and the file sha256 in src/analysis/v4_target.cpp
- [ ] T006 Implement `termScore` (FR-002, exact 0 and 1 at and past the bounds) in src/analysis/v4_target.cpp
- [ ] T007 Implement `loadChartInput` (compileChart, SMF bytes read with openSong + completeOpenedSong for metrics; sections, declared chords and CHORDS line texts from the document; error-severity chart diagnostics as parse findings) and `loadMidiInput` in src/analysis/v4_target.cpp
- [ ] T008 Implement `metricValues` (registry report values, then the legacy v1 baseline entries over them, as `analyze --all`) in src/analysis/v4_target.cpp

## Phase 3: User Story 1 - CHART and PASS (P1)

- [ ] T009 [US1] Implement the per-song CHART (terms, mean, range_terms, gate reasons that need no v1) and `checkTarget` (v1 and v4 songs, verdict CHART ≥ threshold) in src/analysis/v4_target.cpp
- [ ] T010 [US1] Implement the report JSON `mg.target.check/1` and `mg.target.score/1` (sorted keys, gate reasons in FR-008 order, rules id/version/sha256, input sha256) in src/analysis/v4_target.cpp
- [ ] T011 [US1] Add `src/cli/target_cli.cpp` (`target check V1 V4`, `target score FILE`, options of contracts/target.md, exit 0/5/2/3, `--out` refused when the file exists) and wire it into src/cli/main.cpp (dispatch, usage line) and the midigenesis sources in src/CMakeLists.txt
- [ ] T012 [P] [US1] Core tests in tests/analysis/v4_target_check.cpp: cases `rules`, `term_shapes`, `threshold`, `genres` (two synthetic genres, exclusions refused as terms, genre mismatch), registered as `analysis.fault_<case>` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Gate (P1)

- [ ] T013 [US2] Implement note matching (R4), the located-cells reader (`mg.target.located/1`) and the gate reasons chord_track, lanes, register, note_count, onset_shift, unlocated_edits, range_term with the limits from the rules file in src/analysis/v4_target.cpp
- [ ] T014 [P] [US2] Core test case `gate` in tests/analysis/v4_target_check.cpp: one planted gaming edit per reason giving CHART 0 with that reason, and the in-limit edit not (`analysis.fault_gate`)

## Phase 5: User Story 3 - Fault families (P2)

- [ ] T015 [US3] Implement lane classification and the range, parse and hook-return families (hook from `mg.chart.lock-check/1` `changed` entries, section number from 1 or name) in src/analysis/v4_target_faults.cpp
- [ ] T016 [US3] Implement the pluggable clash, wrong_chord, clutter and stab families with their exemptions and FR-009 counting units, and the plan reader (`mg.target.plan/1`) in src/analysis/v4_target_faults.cpp
- [ ] T017 [US3] Wire the gate reasons range, parse, hook and fault_rise, and located cells from v1 faults, into `checkTarget` (src/analysis/v4_target.cpp)
- [ ] T018 [P] [US3] Core test cases `clash`, `wrong_chord`, `clutter`, `stab`, `range`, `parse`, `hook`, `fault_gate` in tests/analysis/v4_target_check.cpp

## Phase 6: CLI end to end

- [ ] T019 [P] [US1] Planted chart fixtures in tests/fixtures/target/ (v1 and v4 variants, rules with terms known on the fixture, a plan, a located file, a lock-check record)
- [ ] T020 [US1] tests/cli/fault_check.cmake registered as `cli.fault_check` in tests/cli/CMakeLists.txt: PASS, FAIL reasons, exit codes 2 and 3, byte identity of two runs, the shipped synthetic rules file, `target score`, and one term value equal to `analyze --all` on the exported MIDI (analyze C1)

## Phase 7: User Story 4 - Acceptance switch (P2)

- [ ] T021 [US4] accept.py: `--target-rules`, `--target-plan`, `--target-hook-check`; run `target check` in `main()` after `accept()`, outside the rule table; record `target_check`, add the cause and downgrade a strict pass on FAIL; error on a run failure (scripts/experiments/review/accept.py)
- [ ] T022 [US4] The switch's help and a no-switch run unchanged, checked in the cli.fault_check script when the experiment Python is configured (`cli.fault_check_accept`), else recorded as not run

## Phase 8: Polish

- [ ] T023 [P] CLI reference and generated catalogs for the new command (docs/cli and the generated reference files the governance checks read), regenerated with the repository's tools
- [ ] T024 Build `midigenesis` and `mg_core_tests`, run `^(analysis\.fault_|cli\.fault_check)` and the CLI and analysis area tests (print one fixture check's time, analyze C2), then the product guards when tests/ or CMake changed

## Dependencies

Setup → Foundational → US1 → US2 → US3 → CLI end to end → US4 → Polish. US1-US3 test cases share
tests/analysis/v4_target_check.cpp, so they run one after another.

## Implementation strategy

MVP: US1 + US2 (CHART with the diff gate). Then the families (US3) as pluggable detectors with little tuning (the
lead's steer: families may change in round 10). Then the acceptance switch.
