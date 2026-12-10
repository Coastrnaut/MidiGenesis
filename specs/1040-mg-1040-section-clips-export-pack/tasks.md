# Tasks: Section clips in the production MIDI pack (MG-1040)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/clips.md
**Tests**: required (test-first). **Order**: implement after MG-1039 (S16 order on production_midi.cpp; shares
`tests/export/smf_contract/`), once the lead releases implement.

## Phase 1: Setup

- [X] T001 Add rows `clips_basic`, `clips_timebase`, `clips_invalid` to `tests/export/smf_contract/cases.txt`

## Phase 2: Foundational (expectations before code)

- [X] T002 [P] Hand-type `tests/export/smf_contract/expected/clips_basic.txt`: clip `chorus` bars 9-16 of the 16-bar 4/4 fixture; per track local notes; tail (pitch, 29760, 31680, cut 30720 → local 14400-15360); pickup (14880, end); end-of-track 15360; sustain edges (CC64 down at bar 8 held into bar 9 → value at local 0; down at bar 16 → 0 at local 15359)
- [X] T003 [P] Hand-type `tests/export/smf_contract/expected/clips_timebase.txt`: clip bars 5-6 with tempo 90 from bar 3 and 3/4 at bar 6 (conductor: 666667 and the current meter at local 0, 3/4 at the local tick of bar 6)
- [X] T004 [P] Hand-type `tests/export/smf_contract/expected/clips_invalid.txt`: start 0, bars 0, bars -1, end after bar 16, unknown section `bridge`, duplicate name → `production.clip_range` each, destination absent, no `.partial-` folder left
- [X] T005 Write planted files `tests/export/smf_contract/planted/clips_tail_not_cut.txt`, `clips_pickup_written.txt`, `clips_wrong_length.txt`
- [X] T006 Commit inputs (WIP) before code

## Phase 3: User Story 1 - clips with the crossing-note policy (P1)

- [X] T007 [US1] Add `struct ClipRequest { name; startBar (>= 1); bars (>= 1); section }`, `ProductionOptions::clips` and `ProductionResult::clips` (records per data-model.md) in `include/midigenesis/export/production_midi.h`
- [X] T008 [US1] Implement the clip builder (conductor state at local 0, half-open region, tails cut at the end, pickups skipped and listed, CC64 edges per FR-005, other controllers in-region only with state reported, end-of-track at length) in `src/export/production_midi.cpp`
- [X] T009 [US1] Write `clips/<safe name>/NN-<track>.mid` in the staging folder and add the v3 `clips` array and `version` 3 to stems.json, plus the checklist clip section (bars, length, policy) in `src/export/production_midi.cpp`
- [X] T010 [US1] Extend the production oracle to accept versions 1, 2, 3 (old failure texts unchanged for 1 and 2) and check v3 clips (files, length, pairing, events before length, notes vs song region, pickups and tails derived from the song) in `tests/oracles/fileformat/production.cpp`
- [X] T011 [US1] Add `pack-clips <case> DIR NAME:START:BARS|NAME:@label ...` in `tests/export/smf_contract/smf_contract_tool.cpp`
- [X] T012 [US1] Write `tests/export/smf_contract/SmfPackClips.cmake` (export, `--tuples` and `--dump` on each clip file, compare with expected, run the production oracle, check the checklist clip section (FR-010); reject planted files) and register `export.smf_pack_clips` (TIMEOUT 300, exit code) in `tests/export/smf_contract/CMakeLists.txt`

## Phase 4: User Story 2 - refusals (P1)

- [X] T013 [US2] Validate clips before staging (name non-empty and unique after safe-name, start >= 1, bars >= 1, end <= last bar, section found) returning `production.clip_range: clip '<name>': <reason>` in `src/export/production_midi.cpp`
- [X] T014 [US2] Driver rows for `clips_invalid` (code, message, destination absent, no staging left) in `tests/export/smf_contract/SmfPackClips.cmake`

## Phase 5: User Story 3 - timebase in clips (P2)

- [X] T015 [US3] Driver rows for `clips_timebase` (conductor at local 0 and inside) in `tests/export/smf_contract/SmfPackClips.cmake`

## Phase 6: Polish

- [X] T016 Driver row: export the same case with and without clips; song and stem bytes identical; without clips stems.json has `version` 3 and `clips: []`; the historical byte identity of the song file stays covered by `cli.midi_export` and the Qt production test (T018)
- [X] T017 Build through the build token (agent-ninja-release, -j 8, below normal)
- [ ] T018 Run through the test token: `export.smf_pack_clips`, `export.smf_pack_timebase`, `export.smf_contract`, `oracle\..*`, `governance.r6_oracle_smf_parity`, `cli.midi_export`, `-R production`, Studio export tests, `^(governance|docs)\.`
- [ ] T019 Record results in `specs/1040-mg-1040-section-clips-export-pack/quickstart.md` and commit

## Dependencies

T001 → T002..T004 (parallel) → T005 → T006 → US1 (T007 → T008 → T009 → T010 → T011 → T012) → US2 → US3 → T016..T019.

## Implementation strategy

MVP: US1 (loopable clip with policy). Then US2 (refusals), US3 (timebase).

## Phase 7: Convergence

- [ ] T020 Record in quickstart.md the reversible decision that a clip file carries the program change in force at its start at local 0 (track setup so a loop plays with its sound; not a note, not reported) per plan Design 3 (unrequested)
