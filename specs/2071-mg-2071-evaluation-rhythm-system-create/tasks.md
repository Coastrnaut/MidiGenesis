# Tasks: MG-2071 Trap and lo-fi drum idioms

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/drum-idioms.md, quickstart.md
**Tests**: requested by the ledger acceptance (three named tests).

## Phase 1: Setup

- [X] T001 Register the test program `drum_idioms_check` and the three tests `backlog.cap_0477a.ac01_trap_hihat_roll_at_transition`, `backlog.cap_0477a.ac02_lofi_swing_ratio`, `backlog.cap_0477a.ac03_lofi_late_beat2_snare` (PASS on "drum_idioms_check acN: OK") in tests/generators/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add the version note in src/generators/song.cpp: `c.metadata["drum_idioms"] = "mg-2071-v1"` for presets `trap` and `lofi_hiphop` only, plus one report note per step

## Phase 3: User Story 1 - Trap hi-hat roll (P1)

**Independent test**: `drum_idioms_check ac1` over seeds 1..8 of the trap profile request.

- [X] T003 [US1] Write case ac1 in tests/core_standalone/drum_idioms_check.cpp: for every section with a following section and closed/pedal hats in a Drums track, the last beat holds exactly 8 closed-hat onsets on the 32nd grid and no other closed/pedal hat; the last section's last beat has no roll; determinism (same seed, same bytes)
- [X] T004 [US1] Implement the trap roll step in src/generators/song.cpp after the MG-2024 shared-section copy (contract: "8 closed hats are added at end - beat + k * beat/8 (k = 0..7)", velocities rising 60..102)

## Phase 4: User Story 2 - Lo-fi swing pin (P2)

- [X] T005 [P] [US2] Write case ac2 in tests/core_standalone/drum_idioms_check.cpp: drum onsets on the second sixteenth of an eighth pair across seeds 1..8 give first/second in 1.1..1.3 (at least one pair), and the preset's groove template (swing_16th at 0.25) gives a ratio in the same range

## Phase 5: User Story 3 - Lo-fi late beat-2 snare (P2)

- [X] T006 [US3] Write case ac3 in tests/core_standalone/drum_idioms_check.cpp: every snare near beat 2 is late by ticksPerBeat/32, every snare near beat 4 is exactly on the beat, at least one of each over seeds 1..8
- [X] T007 [US3] Implement the late beat-2 snare step in src/generators/song.cpp ("every snare (GM 38 or 40) ... exactly on beat 2 moves by ticksPerBeat/32" in 4-beat simple-metre bars)

## Phase 6: Polish

- [X] T008 Re-measure trap and lofi_hiphop bands with `genre_presets_check calibrate` and update src/generators/genre_profiles.cpp only where a band no longer holds; run core.genre_presets  (done: core.genre_presets passes with the new output; every trap and lofi band still holds, so no band edit)
- [X] T009 Re-record the two lines of tests/cli/expected/presets_unchanged_mg3743/hashes.txt from the new build and note the MG-2071 version change in tests/cli/presets_unchanged.cmake; the other 55 hashes unchanged
- [X] T010 Run the targeted tests (backlog.cap_0477a.*, core.genre_presets, cli.presets_unchanged_mg3743, the cli suite for any other trap/lofi goldens) and fix any golden that records trap or lo-fi output, with its writer

## Dependencies

T001 → T003/T005/T006; T002 → T004, T007; T004 → T008, T009; T007 → T008, T009; T010 last.

## Implementation strategy

MVP is US1 (trap roll). US2 is a pin only. US3 follows; then bands and goldens once.
