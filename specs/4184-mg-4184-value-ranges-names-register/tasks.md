# Tasks: The value-range command tries REGISTER or says that it does not (MG-4184)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/output.md, quickstart.md
**Tests**: required (each AC gets a test on the person's way with a planted fault).

## Phase 1: Foundational

- [X] T001 In src/mgl/value_ranges.cpp give `Number` a `step` (0: the 11 even steps as today; 1: every whole value from low
  to high) and a `valid` check; `valuesToTry` honours `step`, and `sameNotes` returns false without compiling for a value
  that is not valid.

## Phase 2: User Story 1 - REGISTER is tried (P1)

- [X] T002 [US1] In src/mgl/value_ranges.cpp `numbersOf`: for each track with both REGISTER ends that parse, add the number
  path `/tracks/<i>/register`, what `track T REGISTER L..H moved by semitones`, value 0, low -6, high 6, whole, step 1, valid
  "both moved ends within MIDI 0..127", put `registerLow/High = midiPitchName(pitchToMidi(end) + v)`; after the track's
  DENSITY, VARIATION and PARAM numbers and before its IN overrides.
- [X] T003 [US1] Update the header comment of include/midigenesis/mgl/value_ranges.h (REGISTER, 13 whole semitones).
- [X] T004 [US1] tests/core_standalone/value_ranges_register_check.cpp mode `register`: a plan whose BASS REGISTER can move
  by a semitone without a note changing gives the line of FR-002 with 13 values and A < B; a track without REGISTER gives no
  REGISTER line; a register near MIDI 0 stops before the move past 0; mode `planted` runs it with REGISTER ranges left out
  and must count failures.
- [X] T005 [US1] tests/mgl/plan_honesty_check.cpp `identicalRanges`: the limit-of-1 plan has a BASS REGISTER, so 2 numbers
  are left over (comment).

## Phase 3: User Story 2 - The settings not tried are named (P1)

- [X] T006 [US2] Add `std::vector<std::string> settingsNotTried()` to include/midigenesis/mgl/value_ranges.h and
  src/mgl/value_ranges.cpp: CC, CHANNEL, ENGINE, FOLLOW, HARMONY, INSTRUMENT, KEY, METER, MUTE, PICKUP, PPQ, PROGRAM, ROLE,
  SECTIONS, TEMPO, THEME, TYPE, VELOCITY.
- [X] T007 [US2] src/cli/mgl_cli.cpp `printValueRanges`: after the summary line print `not tried: ` and the list joined by
  ", " (only when the plan compiled).
- [X] T008 [US2] value_ranges_register_check mode `nottried REPO`: read docs/mgl/grammar.md's keyword table, take the rows
  whose "Used in" names a TRACK item, a SECTION item or an IN override, add KEY, METER, PICKUP, PPQ, TEMPO, remove the six
  tried, and compare with `settingsNotTried()` both ways; the planted mode drops one word and must fail.

## Phase 4: User Story 3 - Notes do not change (P1)

- [X] T009 [US3] value_ranges_register_check mode `same`: the plan compiles to the same notes before and after
  `identicalOutputRanges` runs on it.
- [X] T010 [US3] tests/cli/value_ranges_register.cmake: writes a plan, takes the sha of the plan file and of `mgl compile`'s
  MIDI, runs `mgl validate --value-ranges`, checks the REGISTER line and that the last line is the `not tried` line of
  contracts/output.md, then that both shas are unchanged; PLANT=ON removes the REGISTER and `not tried` lines and must fail.

## Phase 5: Polish

- [X] T011 Register core.value_ranges_register_{register,nottried,same,planted} in tests/core/CMakeLists.txt (nottried gets
  the repo path), cli.value_ranges_register(_planted) in tests/cli/CMakeLists.txt, rows in
  tests/governance/gate_core_step/core-step-dropped-tests.tsv, one sentence in docs/mgl/README.md.
- [ ] T012 (2026-12-30: tests/test-audit.tsv holds the rows; the four core.value_ranges_register_* and both cli.value_ranges_register* tests, planted runs included, Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) After the batch Q try build: regenerate tests/test-audit.tsv, run
  `^(core\.value_ranges_register_|cli\.value_ranges_register|core\.plan_honesty|core\.mgl_)` from the try build, and the
  planted runs.

## Dependencies

T001 before T002; T006 before T007 and T008; T011 after the tests exist; T012 needs a build.
