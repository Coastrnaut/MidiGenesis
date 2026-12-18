---
description: "Tasks for MG-3715 v4 per-title pass check"
---

# Tasks: MG-3715 v4 per-title pass check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/target.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-005; test names `analysis.fault_*`, `cli.fault_check*`).

## Phase 1: Setup

- [ ] T001 Add `analysis/v4_target.cpp` and `analysis/v4_target_faults.cpp` to the mg_core sources and the header `include/midigenesis/analysis/v4_target.h` (src/CMakeLists.txt or its source list)
- [ ] T002 [P] Write the synthetic G rules `resources/target/g-synthetic.json` (schema `mg.target.g-rules/1`, provenance "synthetic", 1..8 terms with p5 ≤ p25 ≤ p75 ≤ p95, threshold, `term_drop_tolerance`, guards with the defaults 0.05 / 5 / 0.15 / 1 / 0.125 / false)
- [ ] T003 [P] Write the synthetic F rules `resources/target/f-synthetic.json` (schema `mg.target.f-rules/1`, the funk dialect lane names with class, role and program, program ranges, the seven detectors with the parameters of data-model.md)
- [ ] T004 Add both rules files to `resources/MANIFEST.json` with their sha256 (LF-folded, as the manifest records)

## Phase 2: Foundational

- [ ] T005 Declare the API in include/midigenesis/analysis/v4_target.h: rules structs, `parseGRules`, `parseFRules`, `termScore`, `SongInput`, `loadChartInput`, `loadMidiInput`, `metricValues`, `Fault`, `locateFaults`, `checkTarget`, `scoreTarget`
- [ ] T006 Implement `parseGRules` with every validation of data-model.md ("1..8 terms; unique metrics; side lower|upper; p5 ≤ p25 ≤ p75 ≤ p95 with p5 < p75 (lower) or p25 < p95 (upper); threshold in [0, 1]; tolerance ≥ 0"; unknown keys refused) and the file sha256 in src/analysis/v4_target.cpp
- [ ] T007 Implement `termScore` (FR-002 formulas, exact 0 and 1 at and past the bounds) in src/analysis/v4_target.cpp
- [ ] T008 Implement `loadChartInput` (compileChart default options, SMF bytes read with openSong + completeOpenedSong for metrics; sections, declared chords and CHORDS line texts from the document; error-severity chart diagnostics kept as parse findings) and `loadMidiInput` in src/analysis/v4_target.cpp
- [ ] T009 Implement `metricValues` (registry report values, then the legacy v1 baseline entries over them, as `analyze --all`) in src/analysis/v4_target.cpp

## Phase 3: User Story 1 - PASS/FAIL on G (P1)

- [ ] T010 [US1] Implement the composite, per-term v1/v4 value, score, gap and drop, `target.term_unknown`, `target.below_threshold` (composite ≥ threshold passes), `target.term_drop` in `checkTarget` (src/analysis/v4_target.cpp)
- [ ] T011 [US1] Implement the report JSON `mg.target.check/1` and `mg.target.score/1` (sorted keys, codes in FR-005 order, rules ids/versions/sha256, input sha256) in src/analysis/v4_target.cpp
- [ ] T012 [US1] Add `src/cli/target_cli.cpp` (`target check V1 V4`, `target score FILE`, options of contracts/target.md, exit 0/5/2/3, `--out` refused when the file exists) and wire it into src/cli/main.cpp (dispatch, usage line) and the midigenesis sources in src/CMakeLists.txt
- [ ] T013 [P] [US1] Core tests in tests/analysis/v4_target_check.cpp: cases `rules` (each invalid rules refusal), `term_shapes` (lower, upper, below bad bound, flat past P75 and below P25, in between, to 1e-12), `threshold` (exactly at threshold passes, one step below fails), `term_drop`, `term_unknown`; registered as `analysis.fault_<case>` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Guards (P1)

- [ ] T014 [US2] Implement note matching (R4) and the guards `target.guard.unlocated_edits`, `target.guard.chord_track`, `target.guard.lanes`, `target.guard.register`, `target.guard.note_count`, `target.guard.onset_shift`, `target.guard.chart_floor` / `target.guard.chart_floor_missing` with the limits from the G rules file, plus the located-cells file reader (`mg.target.located/1`), in src/analysis/v4_target.cpp
- [ ] T015 [P] [US2] Core tests case `guards` in tests/analysis/v4_target_check.cpp: one planted gaming edit per guard refused with its code, and the matching in-limit edit passing (`analysis.fault_guards`)

## Phase 5: User Story 3 - F detectors and no-rise guards (P2)

- [ ] T016 [US3] Implement lane classification and the range, parse and hook-return detectors (hook from `mg.chart.lock-check/1` `changed` entries, section number from 1 or name) in src/analysis/v4_target_faults.cpp
- [ ] T017 [US3] Implement the pluggable clash, wrong-chord, clutter and stab detectors with their exemptions and the FR-015 counting units, and the plan file reader (`mg.target.plan/1`) in src/analysis/v4_target_faults.cpp
- [ ] T018 [US3] Implement `target.guard.fault_rise`, `target.guard.range`, `target.guard.parse` and located cells from v1 faults in `checkTarget` (src/analysis/v4_target.cpp)
- [ ] T019 [P] [US3] Core tests cases `clash`, `wrong_chord`, `clutter`, `stab`, `range`, `parse`, `hook`, `fault_guards` (each kind and each exemption with exact counts; each F guard refusing) in tests/analysis/v4_target_check.cpp

## Phase 6: CLI end to end

- [ ] T020 [P] [US1] Planted chart fixtures in tests/fixtures/target/ (v1 and v4 variants, a G rules file whose terms are known on the fixture, a plan, a located file, a lock-check record)
- [ ] T021 [US1] tests/cli/fault_check.cmake registered as `cli.fault_check` in tests/cli/CMakeLists.txt: PASS, FAIL codes, exit codes 2 and 3, byte identity of two runs, the shipped synthetic rules files read, `target score`

## Phase 7: User Story 4 - Acceptance switch (P2)

- [ ] T022 [US4] accept.py: `--target-rules`, `--target-fault-rules`, `--target-plan`; run `target check` in `main()` after `accept()`, outside the rule table; record `target_check`, add the cause and downgrade a strict pass on FAIL; error on a run failure (scripts/experiments/review/accept.py)
- [ ] T023 [US4] A planted case for the switch in the accept test flow (scripts/experiments/review/tests/accept_test.py or a new `cli.fault_check_accept`), and a check that rule_hashes are unchanged without the switch

## Phase 8: Polish

- [ ] T024 [P] CLI reference and generated catalogs (docs/cli or the generated interface files the governance checks read), regenerated with the repository's tools
- [ ] T025 Build `midigenesis` and `mg_core_tests`, run `^(analysis\.fault_|cli\.fault_check)` and the CLI and analysis area tests, then the product guards when tests/ or CMake changed

## Dependencies

Setup → Foundational → US1 → US2 → US3 (F guards use the US1 report) → CLI end to end → US4 → Polish.
US2 and US3 test files share tests/analysis/v4_target_check.cpp, so their test tasks run one after another.

## Implementation strategy

MVP: US1 + US2 (G verdict with all diff guards). Then F (US3) as pluggable detectors with little tuning (the lead's
steer: families may change in round 10). Then the acceptance switch.
