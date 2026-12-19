# Tasks: Each note of a chord keeps its own length in the MIDI export (MG-1521)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/chord-lengths.md
**Tests**: requested (FR-003): `backlog.cap_0172.ac05_chord_notes_keep_own_durations`.

## Phase 1: Setup

- [ ] T001 Confirm mg_core_tests builds in the slot (agent-ninja-release)

## Phase 2: Foundational

- [ ] T002 Add helper `noteLengths(bytes)` to tests/core_standalone/midi_round_trip_check.cpp: read with `midi::readSmf`, pair note-on/note-off per (track, channel, key) first-in first-out, velocity-0 note-on = note-off, return (channel, key, start, length) rows

## Phase 3: User Story 1 - A held root under a short fifth survives the export (P1)

**Independent test**: the CTest above.

- [ ] T003 [US1] Add mode `chord_lengths` to tests/core_standalone/midi_round_trip_check.cpp: song with track 1 (channel 0) notes (0,1920,60),(0,960,64),(0,480,67) and track 2 (channel 1) the same notes listed in reverse order; check lengths in the plain `writeSmf(compositionToSmf(c))` bytes, the production export's `<name>.mid` and `stems/01-<track>.mid`, and the bundle's `full_composition.mid` (renderAudio off); re-import the plain bytes with `smfToComposition` and check 1920/960/480 per key; print `midi_round_trip_check chord_lengths: OK`
- [ ] T004 [US1] Register `mg_round_trip_test(backlog.cap_0172.ac05_chord_notes_keep_own_durations midi_round_trip_check chord_lengths)` in tests/core/CMakeLists.txt
- [ ] T005 [US1] If any path fails, fix the conversion in src/midi (none expected, research.md)

## Phase 4: Polish

- [ ] T006 Build and run the feature test and the other midi_round_trip_check tests

## Dependencies

T002 → T003 → T004 → T005 → T006. MVP = US1.
