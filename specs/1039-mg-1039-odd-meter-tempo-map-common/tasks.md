# Tasks: Odd-meter tempo map, common origin and one conductor (MG-1039)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/pack-timebase.md
**Tests**: required (test-first). **Order**: implement after MG-1038 (it creates `tests/export/smf_contract/` and `smf_contract_tool`);
the lead releases implement once MG-1018/MG-1023/MG-1025 are reported done.

## Phase 1: Setup

- [X] T001 Add the rows `timebase_ac04` and `timebase_ac03` to `tests/export/smf_contract/cases.txt`

## Phase 2: Foundational (expectations before code)

- [X] T002 [P] Hand-type `tests/export/smf_contract/expected/timebase_ac04_bars.txt` (bar 1 tick 0 us 0; bar 2 tick 1680 us 1750000; bar 3 tick 3360 us 3500000; bar 4 tick 5280 us 6166668; bar 5 tick 7200 us 8833336; end tick 9120) and the Keys note at tick 2400
- [X] T003 [P] Hand-type `tests/export/smf_contract/expected/timebase_ac03_bars.txt` from the Clarifications fixture (120/90/140 BPM at bars 1/3/5; 7/8, 4/4, 5/4 at bars 1/3/5; six bars)
- [X] T004 [P] Hand-type `tests/export/smf_contract/expected/timebase_ac04_stems.txt`: per stem first note tick (Drums 3360, Bass 0, Keys 0, Lead 0), file end tick 9120, track names and stems.json meter bars (1, 3)
- [X] T005 Write planted files `tests/export/smf_contract/planted/timebase_note_moved.txt` (Keys note 2401), `timebase_silence_stripped.txt` (Drums first tick 0), `timebase_meter_bar.txt` (meter bar 2 instead of 3)
- [X] T006 Commit inputs (WIP) before code

## Phase 3: User Story 1 - odd-meter map (P1)

- [X] T007 [US1] Add `--bars FILE` (bar start ticks from the track-0 meters, microseconds rounded to nearest from the track-0 tempos, up to the file end) in `tests/oracles/fileformat/smf_main.cpp` with a helper in `tests/oracles/fileformat/tuples.cpp`/`tuples.h`
- [X] T008 [US1] Add `pack <case> DIR` and the two timebase fixtures (built in code; the AC04 fixture also holds a key change at bar 3 and a section marker at bar 3 so the conductor compare covers key and marker events) in `tests/export/smf_contract/smf_contract_tool.cpp`
- [X] T009 [US1] Write `tests/export/smf_contract/SmfPackTimebase.cmake`: export, run `--bars` on the song and every stem, compare with expected bars (ticks exact, us within 1), compare the Keys note tick; reject the moved-note plant
- [X] T010 [US1] Register CTest `export.smf_pack_timebase` (TIMEOUT 300, exit code) in `tests/export/smf_contract/CMakeLists.txt`

## Phase 4: User Story 2 - common origin, one conductor (P1)

- [X] T011 [US2] Driver: per stem compare `--tuples` with the song's tuples of the same track id, conductor tempo/meter equality, file end tick, names vs stems.json; reject the stripped-silence plant, in `tests/export/smf_contract/SmfPackTimebase.cmake`
- [X] T012 [US2] If the check finds a shift or a different conductor, fix it in `src/export/production_midi.cpp` (no SMF byte change for existing fixtures)

## Phase 5: User Story 3 - metadata and host note (P2)

- [X] T013 [US3] Add `"bar"` (1-based) to each stems.json meter entry, the bar to the checklist meter line (`- [ ] Time signature N/D at tick T (bar B)`) and the host note line (Clarifications answer 4) in `src/export/production_midi.cpp`
- [X] T014 [US3] Driver: read stems.json meters (tick, bar) and tempos with `string(JSON)`, compare with the file's events; check the checklist meter lines and host note; reject the meter-bar plant, in `tests/export/smf_contract/SmfPackTimebase.cmake`

## Phase 6: Polish

- [X] T015 Build through the build token (agent-ninja-release, -j 8, below normal)
- [ ] T016 Run through the test token: `export.smf_pack_timebase`, `export.smf_contract`, `oracle\..*`, `cli.midi_export`, production unit/core tests (`-R production`), Studio export tests, `^(governance|docs)\.`
- [ ] T017 Record results in `specs/1039-mg-1039-odd-meter-tempo-map-common/quickstart.md` and commit

## Dependencies

T001 → T002..T004 (parallel) → T005 → T006 → US1 → US2 → US3 → T015..T017. Needs MG-1038's `tests/export/smf_contract/` and tool.

## Implementation strategy

MVP: US1 (AC04). Then US2 (R8F12-AC01), US3 (R8F12-AC03).

## Phase 7: Convergence

- [X] T018 Record in quickstart.md that export.smf_pack_timebase uses TIMEOUT 600 instead of 300 (about 145 s under -j 4 with the other export tests) per T010 (contradicts)
