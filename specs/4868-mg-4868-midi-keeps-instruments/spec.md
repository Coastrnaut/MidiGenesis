# Feature Specification: MIDI import and export keep instruments and channels

**Feature Branch**: `feat/mg-4868-4870-files-true` (ledger id MG-4868, spec folder `specs/4868-mg-4868-midi-keeps-instruments`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4868, findings 2 to 5 of research run R290 (25 December 2026, 112 made-up MIDI files, two ways through the programs),
allocated by the lead.

## Background (what the programs do today)

| Finding | In the file | After import and export |
|---|---|---|
| 2 | The program changes stand in a set-up track without notes and controllers. | They are gone, every part plays piano, and the import says "the file names no sounds". |
| 3 | Bank select, then program change, in one tick in mid-song. | Program change, then bank select: a player takes the new program from the old bank. |
| 4 | Two tracks share a channel; the second sets a program only later. | A program 0 that is not in the file stands at the start of the second track. The first part plays as piano. |
| 5 | 24 parts on two MIDI ports. | `midigenesis_ws export` writes one file without ports. 8 parts lie on channels of other parts. Exit 0, no word. `midigenesis export` refuses, or writes two files with `--ports 2`. |

**Words.** A *set-up track* is a track of the file without a note. *The channel's opening sound* is the last program change at tick 0 for a
channel of one MIDI port, over all tracks of the file in their order. A *late program* is the first program change of a part, when it stands
after tick 0. A part *comes from the second port* when its file track names a MIDI port other than the first and its channel was not changed
since. Channels are counted from 1, programs from 0.

## Clarifications

### Session 2026-12-25

Answered by the lead or, where marked, by the author with a documented default; each default can be changed.

- Q: May the stored order of bank and program change? → A: Only after tick 0, and only where the bank select stands before the program
  change. Stored songs keep their bytes. A song that was imported earlier has lost the order and needs a new import.
- Q: Who reads the sounds of the whole file? → A: The person's own import and export. Analysis, scoring, charts and checks read as before, so
  the readings `program_v1` and `names_v2` of MG-4724 stay byte for byte.
- Q: When does `midigenesis_ws export` use the channel plan? → A: Only when the parts come from more than one MIDI port. A refusal names
  `--ports 2` and writes nothing. Every other song is written as today.
- Q: Which import commands are "the person's own"? (author) → A: `midigenesis_ws import`, `midigenesis_ws reimport`, the re-import as a draft,
  the import of the studio window, and every command of `midigenesis` that writes or plays the song it reads: `export`, `midi-export` (without `--dialect`), `export-guided`,
  `av`, `part-clip`, `render` (also `--ab` and `--loop-bars`), `harmonize`, `restyle`, `shape`, `beat-feel`, `kick-lock` and `song-from-source` (lead, 2026-12-26). `studio` commands
  that read a MIDI file (`--input`, `--song`) keep today's reading, since recorded experiments use them. `analyze`, `score-check`, `bass-lag` and `validate` only look at the song.
- Q: Does the role of a part change when its sound comes from another track? (author) → A: No. Roles are the subject of MG-4724; a part keeps
  the role it gets today, by its name or its own program.
- Q: What wins when a part and a set-up track both name a sound at tick 0? (author) → A: The part's own.
- Q: What does `midigenesis_ws export` do when all parts come from the second port, or the second of two files cannot be written? (author) →
  A: Parts that all come from one port share no channel with another port, so one file is enough (lead's ruling; `midigenesis export`
  keeps asking for `--ports 2` there). In the second case neither file is replaced.
- Q: What happens to a program for a channel on which nothing plays? (author) → A: It is not kept, and one line names the channels.

### Session 2026-12-26

After the judge's reading; answered by the lead or, where marked, by the author with a documented default.

- Q: Which commands of `midigenesis` write or play the song and so keep the instruments? (lead) → A: `midi-export`, `export-guided`, `render`, `harmonize`, `restyle` and
  `song-from-source`; by the same rule also `av`, `part-clip`, `shape`, `beat-feel` and `kick-lock` (author).
- Q: Which commands that write a file from a MIDI file are left out? (author) → A: `lanes export` and `lanes album`, which write sounds only with `--keep-sounds`; `seam-preview`;
  `mgl decompile` and `chart-import`, which write a text; the export tools for assistants. They have readers of their own and lose the instruments of a set-up track as today.
  The guide names them. MG-5105 gives them one shared reader (lead).
- Q: What is a part "without a sound"? (author) → A: A part with notes for whose channel and port no track of the file has any program change, early or late.
- Q: What comes back when one of the two files of a song from two ports is re-imported? (author) → A: A version with the parts of that file only. The parts that are missing are
  named as left out, and the version before it stays. FR-013 is about a song that one file holds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The instruments of a file with a set-up track arrive (Priority: P1)

A person imports a MIDI file from another program. That program wrote all instruments into the first track. Every part has its instrument in
the song and in every export, and the import does not say that the file names no sounds.

**Why this priority**: The whole song plays as piano today, and the message is false.

**Independent Test**: Import a made-up file with programs 33, 48 and 81 in the first track and three parts without programs; export it.

**Acceptance Scenarios**:

1. **Given** a file whose first track holds only programs 33, 48 and 81 for channels 1, 2 and 3 and whose other tracks play these channels
   without a program, **When** it is imported with `midigenesis_ws import` and exported, **Then** the exported file sets 33, 48 and 81 on the
   channels at tick 0, and no line says that the file names no sounds.
2. **Given** the same file, **When** `midigenesis export` writes it, **Then** the written file sets the same three programs at tick 0.
3. **Given** the file of scenario 1 with program 40 in the part on channel 2 at tick 0, **When** it is imported, **Then** that part has
   program 40.
4. **Given** a file in which one of three parts has no program in any track, **When** it is imported, **Then** the message speaks of that one
   part and doesn't say that the file names no sounds.
5. **Given** a set-up track with programs for channels 1 to 8 and parts on channels 1 to 3, **When** it is imported, **Then** one line names
   channels 4 to 8.
6. **Given** the file of scenario 1, **When** a command of FR-014 writes a MIDI file from it, **Then** that file sets 33, 48 and 81 on the three parts at tick 0 (a part
   clip: the program of its part), and no line says that the file names no sounds. A command that renders gives another sound than for the same music without programs.
7. **Given** any of these files, **When** `midigenesis analyze` or the chart import reads it, **Then** its output is today's, byte for byte.

---

### User Story 2 - No instrument is invented (Priority: P1)

Two tracks of a file share a channel, and the second changes the instrument later. After import and export the first part still plays with its
instrument.

**Why this priority**: The export adds a piano that the file does not have, and it is heard.

**Independent Test**: Import and export a made-up file with two tracks on channel 1.

**Acceptance Scenarios**:

1. **Given** track 1 on channel 1 with program 40 at tick 0 and track 2 on channel 1 with program 50 at tick 960, **When** the file is
   imported and exported, **Then** no program 0 is in the written file, the last program at tick 0 on channel 1 is 40, and 50 stands at tick 960.
2. **Given** one part that names its first program at tick 960 and no other program on its channel, **When** the file is imported and
   exported, **Then** the written file has no program before tick 960.
3. **Given** a set-up track that names a part's first program shortly after tick 0, **When** the file is imported, **Then** no line counts that part as one without a sound,
   and no program is written before that tick.
4. **Given** the song of scenario 2, **When** the person sets an instrument for the part, **Then** the written file has that program at tick 0.

---

### User Story 3 - A bank change in mid-song works (Priority: P1)

A part changes to another sound bank in mid-song. In the exported file the bank stands before the program, as in the source file.

**Why this priority**: The wrong sound plays from that place on.

**Independent Test**: Import and export a made-up file with bank 1 and program 30 at tick 960.

**Acceptance Scenarios**:

1. **Given** controller 0, controller 32 and a program change at tick 960 in this order, **When** the file is imported and exported, **Then**
   they are written in this order, before other controllers of that tick.
2. **Given** a stored song in which a program change stands before a bank select at one tick, **When** it is opened, saved or exported, **Then**
   its bytes are today's.
3. **Given** the tracked MIDI files and stored songs of the repository, **When** they are read and written, **Then** the bytes are today's.

---

### User Story 4 - A song from two MIDI ports is not mixed (Priority: P2)

A person exports a song folder whose song came from a file with two MIDI ports. The export says that it needs two files, and `--ports 2`
writes them.

**Why this priority**: The mixed file has exit 0 and no word, but only songs with more than one port meet it.

**Independent Test**: Import a made-up file with parts on two ports into a song folder; export with and without `--ports 2`.

**Acceptance Scenarios**:

1. **Given** a song folder with 24 parts on two ports, **When** it is exported as MIDI without `--ports`, **Then** the command refuses with
   `export.channels.needs_ports`, names `--ports 2`, and no file is written or changed.
2. **Given** the same song, **When** it is exported with `--ports 2`, **Then** two files are written, the names end in `-port1.mid` and
   `-port2.mid`, both are named in the output and in `--json`, and each part has its channel and program from the source file.
3. **Given** one of the two files exists, **When** the command runs without `--overwrite`, **Then** it refuses and writes neither. When one of
   them cannot be written, neither is replaced.
4. **Given** the two files of scenario 2, **When** one of them is re-imported, **Then** the new version holds the parts of that file, the message names the others as left out,
   and the version before it stays.
5. **Given** a song whose parts all come from one port, the first or the second, **When** it is exported with or without `--ports 2`, **Then** one file with today's
   bytes is written under the given name.

### Edge Cases

- Drums on channel 10 without a program: the standard kit needs none, so nothing is written or said when the file names another sound.
- A set-up track that also holds controllers is kept as a part, as today; the parts on its channel now have its sound.
- A set-up track that gives a channel two programs at tick 0: the last one counts.
- A channel number that is used on two ports: each port has its own sound.
- A file of independent songs (format 2): the tracks do not share sounds.
- A part whose only later program change stands in a set-up track: no program is written at tick 0.
- `--ports` with a format other than MIDI, or a value outside 1 to 32, is refused before anything is written.
- Two parts from the second port whose channel the person changed: they are placed as parts without a port, as `midigenesis export` does.
- A bank select and a program at tick 0: unchanged (MG-3921).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person's own import MUST give a part that names no program at tick 0 the opening sound of its channel and port, when the file
  has one.
- **FR-002**: A program that the part names itself at tick 0 MUST stay the part's program.
- **FR-003**: The person's own import followed by an export MUST NOT write a program that is neither in the file nor chosen by the person.
- **FR-004**: The sentence "the file names no sounds" MUST appear only when no track of the file has a program change. Otherwise the message
  MUST name the number of parts with notes for whose channel and port no track has a program change at any tick. A sound that is chosen from the name of a part is only for
  listening and MUST NOT be written.
- **FR-005**: Programs for channels on which no part plays MUST be named in one line of the import report.
- **FR-006**: The role, notes, controllers, name and channel of every part MUST be the same as today.
- **FR-007**: Reading a MIDI file for analysis, scoring, charts, checks, the `studio` commands and the commands left out above MUST give today's song and report byte for
  byte.
- **FR-008**: When a bank select stands before a program change of the same tick after tick 0, the program MUST keep the order of both, before
  the other controllers of that tick. In every other case the order MUST be today's.
- **FR-009**: `midigenesis_ws export` MUST use the channel plan of `midigenesis export` when the parts come from more than one MIDI port, and MUST write
  every other song as today.
- **FR-010**: `midigenesis_ws export` MUST accept `--ports N` (1 to 32) for MIDI. Without enough ports it MUST refuse, name the way out, and
  write nothing.
- **FR-011**: Existing files MUST be replaced only with `--overwrite`; this holds for each of the files. No file may lie in the song's folder.
- **FR-012**: The guide MUST say these rules, and that a song that was imported before this change needs a new import to have its instruments
  and the order of bank and program.
- **FR-013**: A re-import MUST read the returned file and the song's own export in the same way, so that an unchanged song is still refused as
  "the same music". A song from several ports comes back in several files; one of them alone gives a version with its own parts only, and the guide MUST say so.
- **FR-014**: Every command of `midigenesis` that writes or plays the song it reads (listed in the clarifications) MUST read it as FR-001 to FR-005 say.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In made-up files for findings 2 to 5, every program and bank of the source is in the export at its tick, in its order, on its
  channel and port; no other program is there.
- **SC-002**: All tracked MIDI files and stored songs of the repository give the bytes that they gave before, read for analysis and written
  again.
- **SC-003**: Every protected hash and golden file is unchanged.
- **SC-004**: For each of the four findings, a plant that brings the fault back makes a named test fail.

## Assumptions

- The instrument that a player uses for a channel without a program is its own matter; the program writes none and invents none.
- `midigenesis_ws export` keeps its exit codes: a refused export of this kind ends as other export failures do.
- The export tool for assistants (`exportSong` over MCP) returns one MIDI file and has no place for a second one. It is not part of this
  feature: MG-4959 (the second port) and MG-5105 (the instruments of a set-up track).
- The studio window's own export already uses the channel plan (MG-3591).
- Program changes after tick 0 but before the first note of a part are kept at their tick, as today. Which of them says the role is MG-4724.

## Dependencies

- MG-3591 (channel plan), MG-3552 (parts without a program), MG-3921 (order at tick 0), MG-4870 (output rules of `midigenesis_ws export`).
- Neighbours: MG-4724 (roles from programs) and MG-4747 (import into a folder) change the same import commands.
