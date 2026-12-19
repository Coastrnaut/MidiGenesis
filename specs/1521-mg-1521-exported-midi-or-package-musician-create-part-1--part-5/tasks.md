# Tasks: Each note of a chord keeps its own length in the MIDI export (MG-1521)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/chord-lengths.md
**Tests**: requested (FR-003): `backlog.cap_0172.ac05_chord_notes_keep_own_durations`.

## Phase 1: Setup

- [X] T001 Confirm mg_core_tests builds in the slot (agent-ninja-release)

## Phase 2: Foundational

- [X] T002 Add helper `noteLengths(bytes)` to tests/core_standalone/midi_round_trip_check.cpp: read with `midi::readSmf`, pair note-on/note-off per (track, channel, key) first-in first-out, velocity-0 note-on = note-off, return (channel, key, start, length) rows

## Phase 3: User Story 1 - A held root under a short fifth survives the export (P1)

**Independent test**: the CTest above.

- [X] T003 [US1] Add mode `chord_lengths` to tests/core_standalone/midi_round_trip_check.cpp: song with track 1 (channel 0) notes (0,1920,60),(0,960,64),(0,480,67) and track 2 (channel 1) the same notes listed in reverse order; check lengths in the plain `writeSmf(compositionToSmf(c))` bytes, the production export's `<name>.mid` and `stems/01-<track>.mid`, and the bundle's `full_composition.mid` (renderAudio off); re-import the plain bytes with `smfToComposition` and check 1920/960/480 per key; print `midi_round_trip_check chord_lengths: OK`
- [X] T004 [US1] Register `mg_round_trip_test(backlog.cap_0172.ac05_chord_notes_keep_own_durations midi_round_trip_check chord_lengths)` in tests/core/CMakeLists.txt
- [X] T005 [US1] If any path fails, fix the conversion in src/midi (none expected, research.md)

## Phase 4: Polish

- [X] T006 Build and run the feature test and the other midi_round_trip_check tests

## Dependencies

T002 → T003 → T004 → T005 → T006. MVP = US1.

## Run notes (2026-12-19)

- Built targets only (owner rule of 2026-12-18): mg_core_tests, midigenesis, mg_oracle_smf, mg_qt_tests (mg_gui compiled with it). Ran this group's own tests (backlog.cap_0172.ac01, cap_0172.ac05, cap_0173.ac03, cap_0497.ac01/ac02/ac03) and the cli.* suite (src/cli changed): all pass after the fixes listed in git history; the wider touched-area runs named above were replaced by that rule and are left to the gate.

## Phase 5: Convergence

- [X] T007 Make `chordKept` in tests/core_standalone/midi_round_trip_check.cpp fail unless some channel holds all 3 chord keys (60, 64, 67), so a file without the chord cannot pass per FR-003 / SC-001 (partial)
