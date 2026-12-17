# Tasks: Must-sound guards in the Qt-free core (MG-3678)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/sound-check.md
**Tests**: requested by the spec (FR-011), so test tasks are included.

## Phase 1: Setup

- [ ] T001 Add `cc7` and `cc11` (std::optional<int>, the controller value in effect at the attack on the note's channel and track, null when never set) to NoteEvent in include/midigenesis/midi/note_events.h and fill them in src/midi/note_events.cpp without changing the `events` command output

## Phase 2: Foundational

- [ ] T002 Declare the keymap, key state, silent, length and absolute APIs in include/midigenesis/analysis/must_sound.h ("shift int -127..127", keys 0..127, ranges and probed as [lo, hi] with lo <= hi, schema "mg.kit.keymap/1")
- [ ] T003 Implement readKeymap, the canonical compact-ascii JSON writer and keymapSha256 in src/analysis/must_sound.cpp (refusals as review_evidence.read_keymap)
- [ ] T004 Implement keyState (trigger outside 0..127 silent; in keys or range ok; outside every probed range unknown; else silent) in src/analysis/must_sound.cpp

## Phase 3: User Story 1 - the product decides whether a step's notes still sound (P1)

**Independent test**: planted fixtures through `studio sound check` give the oracle's numbers.

- [ ] T005 [US1] Implement silentNew (pairing, chain carry, group bound, unmapped lanes, proven cells, counts, lanes, by_reference, first, cells, codes) in src/analysis/must_sound.cpp
- [ ] T006 [US1] Implement lengthCheck (O lane minimum, exempt_one_tick, below, cleared, cells with shift) in src/analysis/must_sound.cpp
- [ ] T007 [US1] Implement absoluteSound and soundCheck (mg.sound.check/1 status pass|fail|pending, `no keymap` pending) in src/analysis/must_sound.cpp
- [ ] T008 [US1] Add `studio sound check` (exits 0/2/3/7, --enforce, --report-only, --proven, --chain) in src/cli/studio/studio_sound.cpp and register it
- [ ] T009 [P] [US1] Core standalone test with planted silent, unknown, length-below and one-tick cases in tests/core_standalone/must_sound_check.cpp
- [ ] T010 [P] [US1] CLI test of exits and pending-without-keymap in tests/cli/ (sound_check)
- [ ] T011 [US1] Python parity test product vs review_evidence on planted fixtures in scripts/experiments/review/tests/sound_parity_test.py, registered in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - acceptance enforces the product's verdict (P1)

**Independent test**: accept tests unchanged; parity match recorded; forced mismatch gives inconclusive.

- [ ] T012 [US2] accept.py guard_sections: call `studio sound check`, compare parity fields with the Python, write source/keymap_sha256/parity, inconclusive cause `sound parity mismatch` in scripts/experiments/review/accept.py
- [ ] T013 [US2] Extend scripts/experiments/review/tests/accept_test.py with match and forced-mismatch cases

## Phase 5: User Story 3 - the factory record carries sound (P2)

**Independent test**: post-step with and without --keymap on the funk dev fixture.

- [ ] T014 [US3] Add keymap/requireSound to PostOptions and record `sound` + held codes factory.sound_silent / factory.sound_pending in include/midigenesis/orchestration/factory_post.h and src/orchestration/factory_post.cpp
- [ ] T015 [US3] Parse --keymap and --require-sound in src/cli/factory_post_cli.cpp
- [ ] T016 [US3] Extend the factory post CTest with the three sound scenarios in tests/cli/

## Phase 6: Polish

- [ ] T017 Docs: command index and counts (docs/cli/README.md), audit goldens if the studio audit lists commands
- [ ] T018 Build Release and run targeted tests plus agent-ninja-product through the token
- [ ] T019 Credited-steps parity local run (if the private steps are present) summarised in specs/3678-mg-3678-core-must-sound/credited-parity.md (counts and hashes only)

## Dependencies

T001 → T002..T004 → US1 (T005..T011) → US2 (T012, T013) and US3 (T014..T016) in parallel → Polish.
Parallel: T009 and T010 once T008 exists; US2 and US3 touch disjoint files.

## Implementation strategy

MVP is US1 (core + command + parity). US2 and US3 then reuse the command and the core API.
