# Tasks: MG-2112 locked tracks, older version export, bend centre

**Input**: spec.md, plan.md, data-model.md, contracts/export-rules.md
**Tests**: requested (the three backlog.cap_0497 tests).

## Phase 1: Setup

- [X] T001 Add `std::vector<std::string> bendsCentred` to `ProductionSmf` and `ProductionResult` in include/midigenesis/export/production_midi.h

## Phase 2: User Story 1 - locked part unchanged or refused (P1)

- [X] T002 [US1] In src/export/production_midi.cpp `buildProductionSmf`, after `compositionToSmf`, refuse with `production.locked_track` when any `midiReport.rewrites` entry is on a locked track or has a locked earlier/later note; message `track N "Name" is locked: the MIDI writer would change key K at tick T` plus ` (and M more changes on locked tracks or notes)`
- [X] T003 [US1] tests/cli/export_locked_bend.cmake part 1: locked track without overlaps exports with every note (start, end, key, velocity) seen by mg_oracle_smf; locked track with a same-key overlap is refused (exit 5, `[production.locked_track]`, track named, no folder); the same overlap unlocked exports

## Phase 3: User Story 2 - older version exports when the newest is damaged (P1)

- [X] T004 [P] [US2] Slot `olderVerifiedRevisionExports` in tests/workspace_qt/test_fault_corruption.cpp: make the six-version song, export the second newest to MIDI (compositionToSmf V3 + writeSmf), in a copy damage each blob in turn, keep copies where reading the newest fails, and require for at least one such copy that the second newest still reads and gives the same MIDI bytes; the original file's hash is unchanged
- [X] T005 [US2] Register `backlog.cap_0497.ac02_export_older_verified_revision_when_` in tests/fault_storage.cmake (`mg_qt_tests test_fault_corruption olderVerifiedRevisionExports`)

## Phase 4: User Story 3 - bends end at centre (P2)

- [X] T006 [US3] In `buildProductionSmf` before `compositionToSmf`, for each track whose last bend (by tick, then order) is non-zero append `{max(last note end, last bend tick), PitchBend, 0, 0}` and the line `track N "Name": pitch bend back to centre at tick T`; copy the lines to ProductionResult in `exportProductionMidi`
- [X] T007 [US3] Print `midi_bend_centred: <line>` per line in `midi-export` (src/cli/main.cpp)
- [X] T008 [US3] tests/cli/export_locked_bend.cmake part 2: bend lane ending at +2048: the last bend event of the channel in the song file and the stem (mg_oracle_smf) is raw 8192 at the last note end, one `midi_bend_centred:` line; the product import (new mode `last_bend FILE` in tests/core_standalone/midi_round_trip_check.cpp, smfToComposition, prints `last_bend track=N value=V` per track) reads 0; a song ending at centre gets no line and no extra bend
- [X] T009 Register `backlog.cap_0497.ac01_export_locked_track_unchanged_refuse` and `backlog.cap_0497.ac03_export_pitch_bend_centre_exactly` in tests/cli/CMakeLists.txt (one script, MODE=locked|bend)

## Phase 5: Polish

- [X] T010 Build, run the three tests plus the production-export tests (`-R "midi_export|production|cap_0172|cap_0174|cap_0177"`), tick tasks

## Dependencies

T001 → T002/T006 → T003/T007/T008 → T009 → T010; T004-T005 independent.

## Run notes (2026-12-19)

- Built targets only (owner rule of 2026-12-18): mg_core_tests, midigenesis, mg_oracle_smf, mg_qt_tests (mg_gui compiled with it). Ran this group's own tests (backlog.cap_0172.ac01, cap_0172.ac05, cap_0173.ac03, cap_0497.ac01/ac02/ac03) and the cli.* suite (src/cli changed): all pass after the fixes listed in git history; the wider touched-area runs named above were replaced by that rule and are left to the gate.
