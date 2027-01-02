---
description: "Tasks for MG-4724: program reading v2 (revised after J4724)"
---

# Tasks: Import reads each part's program from the whole file (program reading v2, MG-4724)

**Input**: `specs/4724-mg-4724-import-program-in-force/` (spec.md, plan.md, research.md, data-model.md,
contracts/role-reading-v2.md, quickstart.md)

**Tests**: requested (spec FR-010): synthetic MIDI built in test code only; Qt-free core test program and one CLI script.
Channels below are 1 to 16 (channel 2 = channel byte 1, channel 10 = byte 9); programs are counted from 0.

**Out of scope (no tasks)**: research's Lakh recount under `program_v2` (hand-off) and any CHART change (spec, Out of
scope; decision 271).

## Format: `[ID] [P?] [Story] Description`

**Open again 2026-12-31**: the work moved from `spec/mg-4724-program-roles` (e3300f43bf) to a newer main. The boxes had
been ticked for the old base; each needs a run and a reader here. The checklists keep their marks (their text is unchanged).

## Phase 1: Setup and pinning (on the unchanged base, before any product change)

- [x] T001 Work on `feat/mg-4724-program-roles-v2` from current integ/rolling; the outside judge's checklist review
  comes before T008 (lead's brief: built on `spec/mg-4724-program-roles` itself, integ/rolling 9161f275ec merged at
  688a4c637a)
- [x] T002 Create tests/core_standalone/program_v2_check.cpp (Qt-free, `MG_TEST_MAIN_ARGS(program_v2_check, ...)` like
  tests/core_standalone/song_open_check.cpp) with in-code SMF byte builders for every planted file; every planted bass
  part is low (middle pitch below the register-guess limit) and plays one note at a time: (a) format 1, channel 2 bass
  track, program 33 at tick 240, first note 480; (b) format 1, set-up track with only program 33 on channel 2 at tick 0,
  bass track with channel 2 notes and no program change; (c) one track on channel 2: program 0 at tick 0, program 33 at
  tick 120, first note 480; (d) set-up track 1: program 0 on channel 2 at tick 0, set-up track 2: program 33 on channel 2
  at tick 0, track 3: channel 2 notes, no program change; (g) guard, own track first: file track 1 is the bass track
  (channel 2 program 33 at tick 0, low one-voice notes from 480), a later file track sets channel 2 to 0 at tick 0 and
  at tick 240; (n) no bass program anywhere, one low one-voice melodic part on channel 3; edges: (e1) channel 10 the
  lowest part, its own track with no program (v1 program 0) and a set-up program 25 on channel 10; (e2) a set-up track
  sets channel 2 to 47 and the channel 2 part is the only low one-voice part, with no other bass; (e3) the same with
  program 112; (e4) shared channel 2: track A sets 33 at tick 0, track B sets 0 at tick 0, both play notes; (e10) track A
  plays channel 2 from tick 0 with its own program 33, track C sets channel 2 to 0 at tick 1000, track B plays channel 2
  from tick 2000 with no program of its own; (e11) a note-less set-up part with program 33 and CC7 on channel 2 that also
  carries a bass role mark (MG-1532); (e12) like e5 with the set-up track unnamed; (e5)
  set-up track with program 33 and CC7 on channel 2 at tick 0 plus a bass track with notes; (e6) two ports: set-up track
  on port 1 sets 33 on channel 2, bass track on port 0 plays channel 2; (e7) pickup note on channel 2 at tick 0 before
  program 33 at tick 240; (e8) format 0 holding cause a's events; (e9) a program change on channel 2 at the first note's
  tick placed after the note-on in merged order (the part's first note at 480, the change on a later set-up track at 480)
- [x] T003 Add case `pin` to tests/core_standalone/program_v2_check.cpp that prints, for every planted file under
  `program_v1` and `names_v2`, the SHA-256 of the exported canonical MIDI and of a canonical text of the whole import
  report (warnings: code, text, track, tick; tracksWithoutProgram; sourceTracks; namedRoles; drumNamesOffChannel10) and
  each part's role, program, channel and name; register `program_v2_check` in the mg_core_tests program next to
  `song_open_check` (same CMake file and pattern); build and run `pin` on the unchanged base
- [x] T004 Add case `v1_pinned` with the printed values as constants (one per file and reading) asserting equality;
  register `midi.program_v2.v1_pinned`; it passes on the unchanged base; commit before any src/ change

**Checkpoint**: today's v1 and names_v2 output pinned and committed.

## Phase 2: Foundational (blocks every story)

- [x] T005 Add `ProgramV2` to `enum class RoleReading` and declare `std::optional<RoleReading> parseRoleReading(const
  std::string&)` in include/midigenesis/midi/smf.h; comment names `program_v2` and the contract path
- [x] T006 In src/midi/smf.cpp make `roleReadingName` return "program_v2" for `ProgramV2` and implement
  `parseRoleReading` accepting exactly "program_v1" and "program_v2"
- [x] T007 In src/midi/smf.cpp add a file-local helper over `const SmfFile&` returning, per (port, channel byte), channel
  byte 9 excluded, every program change as (tick, track index, event index, program) sorted in merged order (tick
  ascending, track index ascending, event index ascending); port of a file track = data byte of its first FF 21 meta with
  one data byte, else 0; plus a lookup "last entry with tick <= T" (so the later one wins at equal ticks)

## Phase 3: User Story 1 - A bass set up the usual ways is read as the bass (P1)

**Goal**: causes a-d read as bass under v2, not under v1. **Independent test**: `midi.program_v2.causes`,
`midi.program_v2.edges`; with the v2 branch deleted, `causes` is red.

### Tests (write first, expect failure)

- [x] T008 [US1] Add case `causes` to tests/core_standalone/program_v2_check.cpp: for (a), (b), (c), (d) under
  `ProgramV2` assert the channel 2 part has program 33, role bass and no `import.bass_from_register` warning; under
  `ProgramV1` assert program 0, role not bass by program and the register warning present (the guess took it); for (a)
  and (c) under `ProgramV2` export the song and assert channel 2's program change to 33 comes before its first note-on;
  for (b) assert the channel 2 part is in `tracksWithoutProgram` under `ProgramV1` and not under `ProgramV2` (FR-005);
  in (c) assert the program change at tick 120 stays a control under both readings; for (g) assert program 33 and bass
  under both readings (a merged-order-only reading would give 0)
- [x] T009 [US1] Add case `edges`: (e1) channel 10 part stays drums, keeps program 0 (not 25) under v2, the export
  writes the same channel 10 program as under v1, and the register guess under v2 never takes it; (e2) and (e3) the part
  takes program 47 / 112 under v2 and no register warning is given and no part is bass, while under v1 (program 0) the
  register guess takes it; (e4) track A keeps 33 and bass, track B keeps 0 under v2 (no bass lost); (e10) A has 33 and
  bass, B has 0 and is not a bass by program under both readings; (e5) the note-less set-up part keeps its v1 program,
  has role `other` under v2 (bass under v1, pinned) and exactly one part has role bass under v2; (e11) the marked
  note-less part keeps the bass role under both readings; the notes part has program 33 and role bass under v2 and
  program 0 and a role other than bass under v1; the number of parts with role bass is 2 under v2 and 1 under v1; no
  `import.bass_from_register` warning under either reading (a role mark turns the register guess off); (e12) the unnamed note-less part is named `other` under v2 (v1 pinned); (e6) the port 0 part does not take port 1's program; (e7) the
  part keeps program 0 under v2 (pickup limit) and its program change stays a control; (e8) format 0 reads as (a); (e9)
  the program change at the first note's tick counts; channel with no program: program 0 and listed in
  `tracksWithoutProgram`
- [x] T010 [US1] Register `midi.program_v2.causes` and `midi.program_v2.edges` (T003's CMake file)

### Implementation

- [x] T011 [US1] In `smfToComposition` (src/midi/smf.cpp) call the T007 helper once only when
  `options.roleReading == RoleReading::ProgramV2`; in pass 2 keep, per channel of this file track, the program changes
  (tick, program) in event order and the part's first note tick (earliest note-on with velocity > 0); in the per-part
  loop, under v2, for a part with notes whose channel byte is not 9: own = last own change with tick <= first note tick;
  else shared = T007 lookup on (this track's port, channel) at the first note tick; if one exists set `tr.program` to it
  before the role is inferred; leave the event loop unchanged. Also under v2, for a part with no notes, after a role
  mark is checked (a mark still wins), a role inferred from the program that is bass becomes `TrackRole::Other`; empty
  lanes (MG-3581 path) are untouched; the name of a part whose file track has no name is computed from the final role
  (v2 only; v1 order and result unchanged, pinned)
- [x] T012 [US1] Under v2 push to `rep.tracksWithoutProgram` only when the part took no program and has no
  program change of its own; under v1 and names_v2 the existing condition stays byte for byte
- [x] T013 [US1] Keep `names_v2` on its v1 fallback (no call of the helper; comment citing spec Clarifications)
- [x] T014 [US1] Delete the v2 assignment of T011 locally once, run `causes` and record in the commit message that it
  fails, then restore (Decision 494, 2026-12-31: not a risk area; no planted run is claimed here, the ordinary test `midi.program_v2.causes` is enough.)

**Checkpoint**: `causes`, `edges` and `v1_pinned` pass.

## Phase 4: User Story 2 - Nothing already recorded changes (P1)

**Goal**: callers opt in; v1 unchanged. **Independent test**: `midi.program_v2.v1_pinned`, `cli.role_reading_flag`.

- [x] T015 [P] [US2] Add the `write_case <name> <file>` writer to tests/core_standalone/program_v2_check.cpp
- [x] T016 [P] [US2] Create tests/cli/role_reading_flag.cmake: write cause (a); `midigenesis analyze --role-reading
  program_v2` succeeds without the register note; without the flag the note appears with today's text;
  `--role-reading names_v2` and `--role-reading x` exit with the usage code and `--role-reading must be program_v1 or
  program_v2`; `midigenesis_ws import <file> --into <new dir> --role-reading program_v2` succeeds and a bad value writes
  nothing; register as `cli.role_reading_flag` where `cli.open_notes` is registered
- [x] T017 [P] [US2] Add `RoleReading reading = RoleReading::ProgramV1` to `openSongForAnalysis` in
  include/midigenesis/analysis/metrics_batch.h and src/analysis/metrics_batch.cpp, passing it into `OpenOptions`
- [x] T018 [US2] In src/cli/main.cpp add `role-reading` to the valued options of `analyze`, parse with
  `parseRoleReading`, refuse other values with the usage exit code and the contract message, pass it on
- [x] T019 [P] [US2] In src/cli_ws/ws_cli.cpp add `role-reading` to the `import` valued options and set
  `OpenOptions.roleReading` before `readLegacy`; refuse a bad value before the target is touched
- [x] T020 [US2] Update the `OpenOptions::roleReading` comment in include/midigenesis/midi/song_open.h

## Phase 5: User Story 3 - Under program_v2 the register guess says which rule applied (P2)

- [x] T021 [US3] Add case `warning` to tests/core_standalone/program_v2_check.cpp using file (n): under `program_v1` and
  `names_v2` the text equals exactly `track '<t>' plays one low note at a time, and no track has a bass program; it is
  imported as the bass`; under `program_v2` it equals the contract's v2 text; the code is `import.bass_from_register` in
  all three; register `midi.program_v2.warning`
- [x] T022 [US3] In src/midi/song_open.cpp pass the reading into `assignBassByRegister`; under v1 and names_v2 push the
  existing string expression unchanged; under v2 the contract text (owner wording: if changed before join, update the
  contract and T021 together); `couldBeBass` unchanged

## Phase 6: Polish and smoke check

- [x] T023 [P] Document `--role-reading` on `analyze` and `midigenesis_ws import` and the v2 warning text in
  docs/cli/README.md (near the `import.bass_from_register` paragraph)
- [ ] T024 Run the targeted tests of cycle-time rule 2 (quickstart 2-3) including the product guards; Qt-free guards
  `governance.qt_free_core` and `build.qt_free_core_guard` stay green
- [x] T025 One-off smoke check (quickstart 4; not a committed test, not evidence for v2): the 183 songs of
  C:/GIT/MidiGenesis-tmp/research-r/R261/r261-songs.tsv under both readings; roles from the import's per-part roles
  (name the source used); metrics from `analyze --all --json`; outputs only in C:/GIT/MidiGenesis-tmp/mg4724-smoke/<commit>/;
  a role change on a part whose track name gives a role other than drums under the MG-4177 track-name rule
  (`roleNamedByTrackName`, the names_v2 rule) is a failure, other differences are listed findings
- [x] T026 Commit specs/4724-mg-4724-import-program-in-force/smoke.md with only: SHA-256 of the list, commit, binary hashes,
  SHA-256 of each reading's combined output, counts (songs, parts, differing import roles, differing metric values,
  name-decided role changes), the difference list, and the statement that none of the files holds a program change
- [x] T027 Before join, name the intended golden changes (decision 446): none expected; list any found by T024

## Dependencies

- T002-T004 first, on the unchanged base (pinning). T005-T007 block every story. US1 (T008-T014) before T015 (same test
  file). US3 needs T005 and T002. T025-T026 need US1-US3. T027 last.

## Parallel examples

- T016 (CLI script), T017 (analysis), T019 (ws CLI) and T023 (docs) touch different files.

## Implementation strategy

Pin first, then MVP = Phase 2 + US1. Then US2 (selection), US3 (warning), polish and the smoke check. One part, one join.

Notes (implement, 2026-12-25/26): T024 ran the feature tests (5/5) and 730 area tests (`^(midi|cli|import|ws.import)\.`
plus the song_open and mg4177 suites): every failure seen (45 failed, 46 not run) names a program this slot did not build
(mg_qt_tests, mg_evidence, midigenesis_mcp, midigenesis_ws_mcp, the reader oracle, ...). The product guards
(agent-ninja-product) need the full build, which the build token refuses outside an integration folder; they run in the
integration builder's check after the join. T027: no golden song or golden state change intended or found; the CLI usage
lines of `analyze` and `midigenesis_ws import` gain `--role-reading`, so the generated CLI reference changes in the lists
commit.
