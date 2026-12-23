# Tasks: MG-4193 MIDI export never changes a value without saying so

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/report-lines.md](contracts/report-lines.md)

**Tests**: requested (FR-006, SC-001..SC-003).

**CTest regex**:
`^(core\.midi_value_limits|cli\.midi_value_limits|core\.smf_.*|core\.r6_export_drop_report|cli\.r6_export_report.*|cli\.midi_export.*|export\.smf_.*|core\.util_midi_export_digest|backlog\.cap_0173\.ac04_drop_report_per_file|backlog\.cap_0177\.ac0[56].*|governance\.r6_test_honesty)$`

**Planted fault**:
- PF-1 (`core.midi_value_limits`): a stand-in writer that cuts each value to seven bits (`v & 0x7F`, today's rule) gives 72
  for volume 200; the test asserts that the product writes 127 and that the stand-in's value differs.
- PF-2 (`cli.midi_value_limits`): each expected line is looked for again in the output with that line taken out, and must
  be missing there.

## Phase 1: Setup

- [X] T001 Copy the two projects of research.md into tests/fixtures/midi_export/value-limits-bad.mgproj and value-limits-good.mgproj (made from tests/fixtures/lanes/pressure-kick-quiet.mgl, GTR controls as in research.md)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/midi/smf.h add `struct SmfValueLimit` (fields as data-model.md: track, trackName, kind, number, noteId, tick, position, value, written), `std::vector<SmfValueLimit> limited;` in SmfExportReport after `tuningGaps` (MG-4195's `muted` goes before it on merge), and `std::vector<std::string> limitLines() const;` ("at most 100 lines per file; when there are more, one more line gives the count of the rest")

## Phase 3: User Story 1 - controllers, program, bend, pressure (P1)

- [X] T003 [US1] In src/midi/smf.cpp compositionToSmf: a `fit` lambda (value, lo, hi, kind, number, noteId, tick) returning the clamped value and recording a SmfValueLimit when it differs and `report` is given; use it in the control switch for program (0..127), controller number and value (0..127), pitch bend (-8192..8191, replacing std::clamp), channel pressure and poly pressure key and value (0..127)
- [X] T004 [US1] In src/midi/smf.cpp define SmfExportReport::limitLines(): "track <ti+1> '<name>': <kind> [<number> ]<value> at tick <t> (<position>) written as <w>" (velocity kinds: "note <id> key <k> <kind> ..."), first 100, then "<n> more values limited"
- [X] T005 [US1] In src/export/package.cpp midiExportReportLines add `midi_value_limited: <line>` after the key lines and `export_drop: value_limited=<n>` between key_change and same_pitch_overlap; midiExportReportText's items adds `r.limited.size()`; makeExportDropReport adds one item per limited value (kind `value_limited`, action `changed`, track, tick, pitch = the note key or -1, detail = the line); src/cli/studio/studio_album_export.cpp:424 pushes limitLines() after describe()
- [X] T006 [US1] tests/core_standalone/midi_value_limits_check.cpp case `controls`: the four planted values give 127, 127, 8191, 127 in the written events, four records with the contract's lines, controller 200 as a number gives 127 and a record; PF-1 stand-in gives 72; events equal with and without a report

## Phase 4: User Story 2 - velocity (P1)

- [X] T007 [US2] In src/midi/smf.cpp note loop: velocity through `fit` (1..127, kind `velocity`, number = key, noteId); release velocity 0 gives 64 without a record, below 0 gives 64 with a record, above 127 gives 127 with a record
- [X] T008 [US2] Case `velocity` in the same program: velocities 200, 0 and -5 give 127, 1, 1 with records; release 300 gives 127 with a record, 0 gives 64 without; cap: 150 values give 100 lines and "50 more values limited"

## Phase 5: User Story 3 - valid songs unchanged (P1)

- [X] T009 [US3] Case `valid` in the program: a song with every kind at both ends of its range writes the same events as the seven-bit stand-in (identity) and gives no record; midiExportReportLines of an empty report stays empty
- [X] T010 [US3] tests/cli/midi_value_limits.cmake (fixtures copied into WORK as bad.mgproj and good.mgproj, commands run in WORK with relative names, as the base run): `midigenesis export bad.mgproj --out bad.mid` prints the four contract lines and `export_drop: value_limited=4` (PF-2 on each); `midigenesis export good.mgproj --out good.mid` prints `sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4` and no `midi_value_limited`
- [X] T011 Register `core.midi_value_limits` in tests/core/CMakeLists.txt and `cli.midi_value_limits` in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T012 docs/cli/README.md: the `midi_value_limited` line and `value_limited` drop kind where the export report lines are listed
- [ ] T013 After the second shared build: run the regex, log beside the others

## Dependencies

T001 → T002 → T003-T006 → T007-T008 → T009-T011 → T012; T013 after the build.
