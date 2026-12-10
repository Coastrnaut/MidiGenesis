---
description: "Tasks for MG-1089 pack and clip placement check"
---

# Tasks: Pack and clip placement check

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/pack-check.md, quickstart.md
**Tests**: requested (FR-008); fixture, agreeing report and planted rows come before the program.

## Phase 1: Setup

- [ ] T001 Write the pack fixture MIDI files under `tests/daw/fixtures/pack/` (`pack_song.mid`, `stems/01-Keys.mid`, `stems/02-Bass.mid`, `clips/outro/01-Keys.mid`, `clips/outro/02-Bass.mid`) from research.md R5 with a throwaway script outside the repository; confirm each with `mg_oracle_smf --tuples`
- [ ] T002 Write `tests/daw/fixtures/pack/stems.json` (version 3 subset: `ppq` 480, `tempos`, `meters`, `song.file`, `stems[{index, name, file}]`, `clips[{name "Outro", folder "outro", start_bar 3, bars 1, start_tick 3360, end_tick 5280, length_ticks 1920, files, empty []}]`); no 64-hex SHA-256 literals in the fixture JSON (governance.r6_pin_manifest)

## Phase 2: Foundational

- [ ] T003 Write the agreeing pack report `tests/daw/fixtures/pack/report.json` (`schema_version` 2, `pack` true, markers one per line, tracks Keys, Bass, Outro Keys, Outro Bass, each item's first line `{"source": ..., "position_qn": ..., "end_qn": ..., ...` so planted replacements are unique)
- [ ] T004 Write `tests/daw/pack_planted.txt` (`name|check|count|old|new|state|fragment`) for shifted_stem, clip_start, duplicate_conductor, wrong_track, stem_not_imported (state DIFFER) and trimmed_clip (state info)
- [ ] T005 Write the driver `tests/daw/PackPlacement.cmake` (cmake_minimum_required 3.25): agreeing run exit 0 with five `agree` lines; each row written into a fresh copy of report.json, DIFFER rows exit 1 with `<check> DIFFER` and the fragment, the info row exit 0 with `clip_trim info` and the fragment; print `pack placement: OK (agree + 5 planted + 1 trim info)`
- [ ] T006 Register `mg_oracle_daw_pack` (mg_add_oracle_target, sources `tests/daw/pack_check.cpp`, `tests/oracles/fileformat/smf.cpp`, `tests/oracles/metric_family/json.cpp`) and CTest `daw.pack_placement` (TIMEOUT 120, LABELS daw) in `tests/daw/CMakeLists.txt`, with `include(MidiGenesisOracles)` first (the module has an include guard; tests/daw is included before tests/oracles)

## Phase 3: User Story 1 - one origin (P1) MVP

- [ ] T007 [US1] In `tests/daw/pack_check.cpp`: argument handling (exit 2 usage), stems.json and report loading (exit 1 naming the file on read/parse errors, "not a schema 2 pack report"), MG-1088 tick rule, FIFO note pairing over oracle events, sorted multiset note diff with MG-1088 line forms, output and summary per the contract
- [ ] T008 [US1] `one_origin`: stem item start tick 0 and notes equal to song track `index`

## Phase 4: User Story 2 - clip placement (P1)

- [ ] T009 [US2] `clip_intervals` (start == start_tick, end not after start_tick + length_ticks, notes == clip file notes + start_tick) and `clip_trim` info (end at least one tick early) in `tests/daw/pack_check.cpp`

## Phase 5: User Story 3 - one conductor (P1)

- [ ] T010 [US3] `single_conductor`: each stems.json tempo change and meter change exactly once at its QN, no marker at an undeclared position, in `tests/daw/pack_check.cpp`

## Phase 6: User Story 4 - roles (P2)

- [ ] T011 [US4] `roles`: each non-excluded stem file and clip file exactly once, stem track name == stem name, unknown source and song file as differences, in `tests/daw/pack_check.cpp`

## Phase 7: Polish

- [ ] T012 Build through the build token; run `^daw\.`, `^governance\.(oracle_independence|r8_oracle_contamination|r6_pin_manifest|cmake_script_policy)$` and `^(governance|docs)\.` through the test token; record results in quickstart.md

## Dependencies

T001-T003 before T005; T006 before T012; T007 before T008-T011. US1 is the MVP; US2-US4 add checks to the same file.

## Parallel examples

Fixture work (T001-T004) is independent of the program skeleton (T007).

## Implementation strategy

Fixtures and planted rows first, then the program check by check, then one targeted run.
