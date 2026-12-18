---
description: "Tasks for MG-3715 v4 per-title pass check (one CHART: graded terms × gate)"
---

# Tasks: MG-3715 v4 per-title pass check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/target.md, quickstart.md
**Tests**: requested by the spec (SC-001..SC-005; test names `analysis.fault_*`, `cli.fault_check*`).
Rewritten 2026-12-18 for owner decision 270, then for decision 271 (the frozen CHART v2 ## Phase 1: Setup

- [X] T001 Add `src/analysis/v4_target.cpp`, `src/analysis/v4_target_faults.cpp` and `include/midigenesis/analysis/v4_target.h` (mg_core globs src/analysis; re-run the configure preset)
- [X] T002 [P] Write the synthetic rules `resources/target/chart-synthetic-rnb.json` (alias funk) and `resources/target/chart-synthetic-metal.json` (alias industrial): two genres with different term lists, a gate term in one only, schema `mg.target.chart/1`, provenance "synthetic", gate limits 5 / 0.15 / 1 / 0.125, lane classes, the six located fault families of data-model.md
- [X] T003 Add the rules files to `resources/MANIFEST.json` with their sha256 (LF-folded, as the manifest records)

## Phase 2: Foundational

- [X] T004 Declare the API in include/midigenesis/analysis/v4_target.h: rules structs, `parseRules`, `resolveGenre`, `termScore`, `gradedScore`, `SongInput`, `loadChartInput`, `loadMidiInput`, `metricValues`, `Fault`, `locateFaults`, `checkTarget`, `scoreTarget`
- [X] T005 Implement `parseRules` with every validation of data-model.md ("1..64 terms, at least one graded"; family one of the six; role graded or gate; "p5 ≤ p25 ≤ p75 ≤ p95" for graded, "p5 ≤ p95" for gate; no velocity or loudness metric; aliases to the file's genre; unknown keys refused) and the file sha256 in src/analysis/v4_target.cpp
- [X] T006 Implement `termScore` and `gradedScore` (FR-002, the 0.5 floor) and `resolveGenre` in src/analysis/v4_target.cpp
- [X] T007 Implement `loadChartInput` (compileChart, SMF bytes read with openSong + completeOpenedSong for metrics; sections, declared chords and CHORDS line texts from the document; error-severity chart diagnostics as parse findings) and `loadMidiInput` in src/analysis/v4_target.cpp
- [X] T008 Implement `metricValues` (registry report values, then the legacy v1 baseline entries over them, as `analyze --all`) in src/analysis/v4_target.cpp

## Phase 3: User Story 1 - CHART and PASS (P1)

- [X] T009 [US1] Implement GRADED (families, unknown terms left out, dropped families) and the per-song CHART with the song-level gate reasons, and `checkTarget` (verdict CHART ≥ threshold) in src/analysis/v4_target.cpp
- [X] T010 [US1] Implement the report JSON `mg.target.check/1` and `mg.target.score/1` (sorted keys, gate reasons in FR-008 order, rules id/version/genre/sha256, definition sha256, input sha256) in src/analysis/v4_target.cpp
- [X] T011 [US1] Add `src/cli/target_cli.cpp` (`target check V1 V4`, `target score FILE`, options of contracts/target.md, genre from `--genre`/dialect/rules, exit 0/5/2/3, `--out` refused when the file exists) and wire it into src/cli/main.cpp and the midigenesis sources in src/CMakeLists.txt
- [X] T012 [P] [US1] Core tests in tests/analysis/v4_target_check.cpp: cases `rules`, `term_shapes`, `families`, `threshold`, `genres` (two synthetic genres, a character gate in one only, alias resolution and mismatch), registered as `analysis.fault_<case>` in tests/analysis/CMakeLists.txt

## Phase 4: User Story 2 - Gate (P1)

- [X] T013 [US2] Implement note matching (FR-007) and the parent-relative reasons note_count, register, chord_track, lanes, onset_shift, velocity_only with the limits from the rules file in src/analysis/v4_target.cpp
- [X] T014 [P] [US2] Core test case `gate` in tests/analysis/v4_target_check.cpp: one planted gaming edit per reason giving CHART 0 with that reason, and the in-limit edit not (`analysis.fault_gate`)

## Phase 5: User Story 3 - Fault families (P2)

- [X] T015 [US3] Implement lane classification and the range, parse and hook-return families (hook from `mg.chart.lock-check/1` `changed` entries, section number from 1 or name) in src/analysis/v4_target_faults.cpp
- [X] T016 [US3] Implement the pluggable clash, wrong_chord, clutter and stab families with their exemptions and FR-009 counting units, and the plan reader (`mg.target.plan/1`) in src/analysis/v4_target_faults.cpp
- [X] T017 [US3] Wire the gate reasons range, parse, hook (record refused or changed hooks) and fault_rise into `checkTarget` (src/analysis/v4_target.cpp)
- [X] T018 [P] [US3] Core test cases `clash`, `wrong_chord`, `clutter`, `stab` in tests/analysis/v4_target_check.cpp

- [X] T018a [US2] `editGates(parent, child)`: the parent-relative edit gates as one library function (FR-015, amendment 1 item 3), used by checkTarget, with a case in `analysis.fault_gate`

## Phase 6: CLI end to end

- [X] T019 [P] [US1] Planted chart fixtures in tests/fixtures/target/ (a v1 chart and v4 variants, a rules file with terms known on the fixture)
- [X] T020 [US1] tests/cli/fault_check.cmake registered as `cli.fault_check` in tests/cli/CMakeLists.txt: PASS, a FAIL reason, exit codes 2 and 3 (genre mismatch), byte identity of two runs, the shipped synthetic rules files, `target score`, and one term value equal to `analyze --all` on the exported MIDI

## Phase 7: User Story 4 - Acceptance switch (P2)

- [X] T021 [US4] accept.py: `--target-rules`, `--target-plan`, `--target-hook-check`; run `target check` in `main()` after `accept()`, outside the rule table; record `target_check`, add the cause and downgrade a strict pass on FAIL; error on a run failure (scripts/experiments/review/accept.py)
- [X] T022 [US4] The switch's help and its usage refusal checked by hand (`python -I accept.py --help`; `--target-plan` without `--target-rules` refused); a no-switch run is unchanged by construction (the check runs only inside `if a.target_rules is not None`, outside accept() and verdict()). No `cli.fault_check_accept` test: the experiment Python is not configured in agent builds (recorded, not run)

## Phase 8: Polish

- [X] T023 [P] CLI reference and generated catalogs for the new command (docs/cli and the generated reference files the governance checks read), regenerated with the repository's tools
- [X] T024 Build `midigenesis` and `mg_core_tests`, run `^(analysis\.fault_|cli\.fault_check)` and the CLI and analysis area tests (print one fixture check's time), then the product guards when tests/ or CMake changed

## Phase 9: Amendment 3 (CHART v2 attempt 2, sha256 83210b00...)

- [ ] T025 [US2] Rules: role `removed` accepted in `src/analysis/v4_target.cpp` (percentiles optional, metric still unique, not counted as graded), listed as `removed_terms` in every song report and ignored in scoring and gating; `kDefinitionSha256` = 83210b00... with 541ce0f6.../eb471d31... still accepted in `include/midigenesis/analysis/v4_target.h`
- [ ] T026 [US2] Gate terms parent-relative in `src/analysis/v4_target.cpp`: each gate term row carries `beyond` (distance past P5 for lower, past P95 for upper, 0 inside); `gate_term` leaves the song-level rows and joins `parentRows` (inside in parent → child `beyond` must be 0; outside → child `beyond` ≤ parent's), so `editGates` and `checkTarget` share it; `target score` and v1's own row mark outside terms `reported`, never zero
- [ ] T027 [US2] MIDI without a section map: consecutive 8-bar blocks from bar 1 in `loadMidiInput` (`src/analysis/v4_target.cpp`)
- [ ] T028 [US2] Tests in `tests/analysis/v4_target_check.cpp`: parent inside then child outside → 0; parent outside then child further out → 0; parent outside then child closer → allowed; score reports an outside term without zeroing; a removed term is listed and not scored; an 8-bar block note-count change on MIDI input; update the synthetic rules files and `resources/MANIFEST.json` to the new definition sha
- [ ] T029 Targeted build (`-DSLOTS=3`, `midigenesis mg_core_tests`) and `^(analysis\.fault_|cli\.fault_check)`, commit

## Dependencies

Setup → Foundational → US1 → US2 → US3 → CLI end to end → US4 → Polish. US1-US3 test cases share
tests/analysis/v4_target_check.cpp, so they run one after another.

## Implementation strategy

MVP: US1 + US2 (CHART with the diff gate). Then the families (US3) as pluggable detectors with little tuning (the
lead's steer: families may change in round 10). Then the acceptance switch.
