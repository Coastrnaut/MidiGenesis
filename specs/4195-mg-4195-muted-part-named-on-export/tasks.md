# Tasks: The export says when a muted part is written (MG-4195)

**Input**: specs/4195-mg-4195-muted-part-named-on-export/ (spec.md, plan.md, research.md, data-model.md,
contracts/muted-part-lines.md, quickstart.md)

**Tests**: required (each AC has a test on the person's way with a planted fault).

No build in this run: the combined drop builds and runs the tests; a box is ticked only from its log.

## Phase 1: Foundational

- [X] T001 Declare `std::vector<std::string> mutedPartLines(const Composition& song, bool leftOut)` beside withoutMutedTracks in include/midigenesis/export/package.h, with a comment giving the contract (one line per track with the mute flag set, song order, 1-based number, name or role name, count "1 note"/"N notes"/"no notes", no ", so it plays there" for a part with no notes) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.mg4195.muted_part #651 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T002 Implement mutedPartLines after withoutMutedTracks in src/export/package.cpp with the wording of contracts/muted-part-lines.md (Qt-free, no other change) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.mg4195.muted_part #651 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 2: User Story 1 and 2 - Each muted part is named, in or left out (P1)

**Independent test**: export a song with muted parts with and without `--exclude-muted` and read the output.

- [X] T003 [P] [US1] [US2] Add tests/core_standalone/mg4195_muted_part_check.cpp: a song with Lead, Pad (muted, 1 note), Bass and Sketch (muted, no notes, no name, role pad) gives exactly the two lines of the contract for leftOut false and true; a song with no muted part gives none; register it as core.mg4195.muted_part in tests/core/CMakeLists.txt after core.mg4194.key_signature -> done: core.mg4195.muted_part passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T004 [US1] [US2] Print each line as `muted_part: <line>` on standard output in exportOne in src/cli/main.cpp after the register_check line, with leftOut = the bundle's exclude-muted option (the lines are printed only when the bundle was written) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.mg4195.muted_part #871 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T005 [US1] [US2] Print each line as `muted_part: <line>` in cmdMidiExport in src/cli/main.cpp after the notice lines and before the summary line, not with --preview, with leftOut = --exclude-muted (a .mid input has no mute flag, so it gives no line) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.mg4195.muted_part #871 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US1] [US2] [US3] Add tests/cmake/mg4195_muted_part_cli.cmake: write the T003 song as an .mgproj, run `midigenesis export --no-audio` and `midigenesis midi-export` with and without `--exclude-muted`, require the two `muted_part:` lines of the contract each time, no line for the song with no part muted, and (PF-1 silent) the same line check refuses the output with the lines removed; register it as cli.mg4195.muted_part in tests/generators/CMakeLists.txt after cli.mg4194.key_signature -> done: cli.mg4195.muted_part passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 3: User Story 3 - The files do not change (P1)

- [X] T007 [US3] In tests/cmake/mg4195_muted_part_cli.cmake, compare every written .mid file of the export without the option with the export of the same song with no part muted (0 differing bytes; PF-2: a changed file is refused by the same comparison) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.mg4195.muted_part #871 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 4: Polish

- [X] T008 [P] Add "mg4195_muted_part_cli.cmake" to the programs of the entry mg-4194-4195-export-drivers in tests/r6/end_user_paths/honesty-reasons.json (CRLF kept) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: the governance tests, those reading honesty-reasons.json included, 0 failed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T009 [P] Add one sentence each at `export` and `midi-export` in docs/cli/README.md: each muted part is named in a `muted_part:` line, saying whether it is in the MIDI files **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:2717, :2720, :3236; converge.md exists
- [X] T010 From the combined drop, run the regex of quickstart.md and record the result here -> done: the regex of quickstart.md step 1 matched 25 tests, all passed (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)
- [X] T011 Converge: map each FR, SC and AC to file:line or a test in converge.md **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/cli/README.md:2717, :2720, :3236; converge.md exists

## Dependencies

T001 → T002 → T003, T004, T005 → T006 → T007. T008 and T009 can be done at any time. T010 needs the drop; T011 comes last.

## Implementation strategy

One branch, writing only: T001-T009 in this run, T010 after the drop, T011 at the end.

## Notes from implement (2026-12-23)

- State: T001-T009 are written and committed but not compiled or run (no build in this run). Their boxes stay open until
  the combined drop has built them and the tests of quickstart.md have passed.
- Checklists: export.md (20) and requirements.md (16) are open for the reviewer; implement went on under the lead's
  standing rule, as for MG-4194.
- The core check uses an unnamed muted part (named by its role) where the CLI driver uses "Sketch", so both naming
  cases are covered.
- The bundle's lines come right after `register_check:`; midi-export's right before its summary line, after the
  `notice:` lines. `batch` prints through the same exportOne.

## Phase 5: export SONG --out (lead, 2026-12-23, after the independent reading)

- [X] T012 Red test first: core.mg4195.muted_part noHint() (mutedPartLines(song, false, false): the two lines without the hint); cli.mg4195.muted_part runs `export SONG --out OUT.mid`: the two lines just before `wrote`, no line names --exclude-muted, PF-1 silent, --exclude-muted refused (exit 2), OUT.mid equal to the song with nothing muted **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.mg4195.muted_part #651 (noHint) and cli.mg4195.muted_part #871 passed (the red-first half is not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T013 Add `optionHint` (default true) to exporter::mutedPartLines (include/midigenesis/export/package.h, src/export/package.cpp) and print the lines in cmdExportPlanned (src/cli/main.cpp) before the `wrote` lines; one sentence at `export FILE --out` in docs/cli/README.md **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.mg4195.muted_part #651 (noHint) and cli.mg4195.muted_part #871 passed (the red-first half is not in this log; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T014 From the drop: T012's tests green; red with C:/GIT/MidiGenesis-tmp/spec-handover/planted-4195-out-silent.patch (no lines in --out) and with planted-4195-bundle-midi-export-silent.patch (no lines in the bundle and midi-export) (2026-12-24, slot-6 build instead of a drop: cli.mg4195.muted_part and core.mg4195.muted_part passed, group-logs/g5/t2.log; both plants turned cli.mg4195.muted_part red, spec-handover/MG-4195-plants-run-2026-12-24/)
