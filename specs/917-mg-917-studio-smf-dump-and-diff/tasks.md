# Tasks: `studio smf dump`, `studio smf diff` and `studio smf write` (MG-917)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/smf-cli.md, quickstart.md
**Tests**: required by the ledger acceptance (core.r7_smf_dump, cli.r7_smf, core.r7_smf_write, cli.r7_smf_write).
Draft code already in the working tree covers T002-T004 and T006 (uncommitted at task generation).

## Phase 1: Setup

- [x] T001 Pick the development plans (outside every registered set) and realise them with the real studio into tests/fixtures/r7/smf/ (`studio snapshot --seed 1 --out`), plus their re-imports (`studio snapshot --input X.mid --out X.reimport.mid`); write tests/fixtures/r7/smf/manifest.json (file, source plan, command, sha256)

## Phase 2: Foundational

- [x] T002 Event model, reader, notes, maps, first difference, list-order writer, rebuild and compare in include/midigenesis/midi/smf_doc.h and src/midi/smf_doc.cpp (read refuses "metre payload < 2 bytes, denominator exponent > 62, tempo payload > 7 bytes"; write refuses "decreasing ticks, channel > 15, pitch/velocity > 127, tempo >= 2^24, bad hex")
- [x] T003 Command-scoped flags and `--input` as the command's own file: CommandRow::flags and inputIsFile in src/cli/studio_core.h, re-parse and param mapping in src/cli/studio_core.cpp, addMusicInputCommands in src/cli/studio_commands.cpp

## Phase 3: User Story 1 - read a MIDI file (P1)

Independent test: dump fixtures equal the smf.py oracle JSON.

- [x] T004 [US1] `smf dump` handler and catalog row in src/cli/studio_music_inputs.cpp (flags notes, maps)
- [x] T005 [P] [US1] core.r7_smf_dump in tests/r7/smf/smf_check.cpp: hand-built synthetic files (running status, velocity-0 note-on, SysEx, program change, unmatched off, same-key overlap, Latin-1 name) with hand-written expected events and notes; maps dedup; reader refusals; registered in tests/core/CMakeLists.txt

## Phase 4: User Story 2 - compare two files (P1)

Independent test: diff equals smf.first_difference and e07 compare on real and planted inputs.

- [x] T006 [US2] `smf diff` handler (events, notes with drop report, maps) in src/cli/studio_music_inputs.cpp
- [x] T007 [P] [US2] Planted-edit cases in core.r7_smf_dump (lost, added, shifted onset, duration, tempo change, other ppq) with hand-computed F1 and pyRound6 tie cases in tests/r7/smf/smf_check.cpp

## Phase 5: User Story 3 - write a MIDI file (P2)

Independent test: written bytes have the Python writers' sha256.

- [x] T008 [US3] `smf write` handler (events, --like rebuild, voices, control) in src/cli/studio_music_inputs.cpp
- [x] T009 [P] [US3] core.r7_smf_write in tests/r7/smf/smf_check.cpp: writeVoices and writeControl against pinned sha256 of validity.smf_bytes and e59 write_smf on synthetic documents; write(read(x)) round trip; rebuild order

## Phase 6: Polish and cross-cutting

- [x] T010 Run the Python oracles once on the T001/T005 inputs (scratch script, not committed) and commit the expected JSON and sha256 values in tests/fixtures/r7/smf/expected/; record the script, inputs by class and per-field verdicts in specs/917-mg-917-studio-smf-dump-and-diff/equivalence.md with path-map row proposals
- [x] T011 cli.r7_smf and cli.r7_smf_write in tests/r7/smf/smf_cli.cmake on both hosts: dump and diff equal the expected JSON, write sha256 equal pinned values, failure exits (2, 3, 4, 5, 7), dry run, the regeneration check of the real fixtures, the condition-9 key-presence list and determinism (a repeat run is byte-identical and no output contains an absolute path, FR-010); registered in tests/cli/CMakeLists.txt
- [x] T012 Regenerate the command catalog, studio action audit and the studio.py client api block (`cmake -DCLASS=catalogs -P cmake/goldens_update.cmake`)
- [x] T013 Release build and `ctest -R "^(core\.r7_smf_dump|cli\.r7_smf|core\.r7_smf_write|cli\.r7_smf_write)$"` through the build token
- [x] T014 Merge main, full Release ctest (group run, after MG-919), fix fallout; confirm `git diff main -- scripts/experiments` touches only the generated studio.py api block (FR-013/FR-014)

## Dependencies

T002, T003 before T004/T006/T008; T001 before T010, T011; T010 before T011; T004-T011 before T012-T014.
US1, US2 and US3 are independent after Phase 2. Parallel: T005, T007, T009 (one file, different cases) beside the handlers.

## Implementation strategy

MVP: US1 (dump). Then US2 (diff) and US3 (write); polish proves equivalence and regenerates the catalogs.

## Phase 7: Convergence

- [x] T015 State the development set as 6 realised plans (reference, mixed_meter, pickup_compound, five_minute, layered, short_intro) and their re-imports in specs/917-mg-917-studio-smf-dump-and-diff/spec.md SC-001, matching tests/fixtures/r7/smf/manifest.json (extended.canonical does not compile and was replaced) per SC-001 (partial)
