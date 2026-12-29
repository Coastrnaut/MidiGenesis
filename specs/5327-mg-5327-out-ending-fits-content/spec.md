# Feature Specification: MIDI is never written over a project, plan or chart

**Feature Branch**: `feat/mg-5326-5327-no-silent-loss`

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5327, from closeout/overwrites-g17.md, proposal 2: "`pipeline --out song.mgproj` (and generate, preview, export, midi-export, mgl compile) puts
MIDI over a project with exit 0." Lead's order of 29 December: refuse when the target is a project, by its content, not only by its ending; nothing is written;
a plain sentence says the way on. It doesn't wait for the general rule about replacing older files (MG-5325).

## What happens today

Seven commands always write a MIDI file to the name given with `--out`: `generate`, `preview`, `pipeline`, `export`, `midi-export`, `mgl compile` and
`recipes compose`. None of them looks at the name. `pipeline groove.json --out song.mgproj` puts MIDI over the project, leaves no copy and reports success.
The project is lost: its locks, names, plan and everything else that MIDI doesn't hold.

Six more commands (`shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `song-from-source`) save a project when the name ends in `.mgproj` in small
letters, and MIDI for every other name. `--out SONG.MGPROJ` or `--out song.mgl` puts MIDI over a project or a plan in the same way.

## Clarifications

### Session 2026-12-29

Nobody was asked. Each answer is a default of the builder and can be changed.

- Q: The order names six commands. Are the others that put MIDI over a project in the same way included? → A: Yes. `recipes compose` and the six commands that
  choose between project and MIDI by the name have the same fault, and one check covers all of them.
- Q: Is a name for a project, plan or chart refused when no such file exists yet? → A: Yes. The ledger's acceptance line asks for it, and a MIDI file with such a
  name can't be opened as what its name says.
- Q: How is a project recognised by its content? → A: By the mark at its beginning, which the program writes into every project. Nothing else of the file is judged,
  so a damaged project is protected too.
- Q: Is there a way to write over it all the same? → A: No. The person gives another name or removes the file. A switch would be part of the general rule (MG-5325).
- Q: What happens when the name is both an input and a project? → A: The earlier message about the input comes first; both end with exit 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A project is never replaced by MIDI (Priority: P1)

A person means to save the song and types the project's name after `--out`, or picks it by mistake. The command refuses, says why and names the way on. The
project is as before.

**Why this priority**: the project is hours of work, and today it is lost without a word.

**Independent Test**: run each of the 13 commands with `--out` naming an existing project and compare the bytes.

**Acceptance Scenarios**:

1. **Given** a project `song.mgproj`, **When** one of the seven commands that always write MIDI runs with `--out song.mgproj`, **Then** it exits 2, the message
   names the option, the file and its ending and says which ending to use, and no file is written or changed.
2. **Given** a project saved under a name that says nothing (`song.mid`, `backup`), **When** any of the 13 commands would write MIDI there, **Then** the same
   happens, and the message says that the file holds a project.
3. **Given** a project `SONG.MGPROJ`, **When** one of the six commands that also save projects runs with that name, **Then** the same happens.

---

### User Story 2 - A name for a plan or a chart is refused too (Priority: P1)

A person types the name of a plan (`.mgl`) or a chart (`.mgchart`) after `--out`. The command refuses, whether the file exists or not.

**Why this priority**: plans and charts are written by hand and leave no copy. A MIDI file with such a name can't be opened as what its name says.

**Independent Test**: run each command with a name of either ending, with and without such a file.

**Acceptance Scenarios**:

1. **Given** a plan `other.mgl` or a chart `other.mgchart`, **When** a command would write MIDI there, **Then** it exits 2, names the ending, and the file is as
   before.
2. **Given** no file of that name, **When** the same command runs, **Then** it exits 2 as well and writes nothing.

---

### User Story 3 - Everything else stays (Priority: P1)

**Why this priority**: scripts rely on these commands.

**Independent Test**: the present tests of the 13 commands, unchanged.

**Acceptance Scenarios**:

1. **Given** `--out song.mid`, new or an older MIDI file, **When** a command runs, **Then** it writes the same bytes with the same exit code as before.
2. **Given** one of the six commands that also save projects, **When** `--out` ends in `.mgproj`, **Then** it saves the project and keeps the earlier one as
   `.bak`, as before.
3. **Given** another ending (`song.dat`) or none, **When** a command runs, **Then** it writes MIDI there, as before.

### Edge Cases

- A name that is one of the files the command reads keeps its earlier message ("--out is the input file ..."). That check comes first.
- A link to a project, plan or chart counts as that file, and so does a short Windows name (`OTHER~1.MGC`).
- A hard link named `song.mid` to a plan or a chart isn't recognised; the MIDI file replaces only that name, and the plan or chart keeps its bytes under its own name.
- Windows drops dots and spaces at the end of a name and takes a colon as the start of a stream: `song.mgl.` and `song.mgl::$DATA` count as `song.mgl` there.
- A project whose first line holds a long plan is still recognised.
- A file that can't be read, or a folder, isn't judged here: the write fails later, as before.
- A damaged project that still begins as one is refused, so that it can be repaired.
- `generate --read-back` writes no file and says that `--out` is ignored: no refusal.
- `kick-lock` writes a chart when the name ends in `.mgchart`; that stays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A command that would write MIDI to the name given with `--out` MUST refuse a name that ends in `.mgproj`, `.mgl` or `.mgchart`, in capital or
  small letters, whether the file exists or not.
- **FR-002**: Such a command MUST refuse an existing file that holds a MidiGenesis project, whatever its name, and another name that leads to an existing file with an
  ending of FR-001.
- **FR-003**: A refusal MUST end with exit 2, before anything is written, also no other file of the same command.
- **FR-004**: The message MUST name the option, the file, and the ending or the fact that it holds a project, say that nothing was written, and say which ending to
  use. When the command can save a project, it MUST say how.
- **FR-005**: FR-001 to FR-004 MUST hold for `generate`, `preview`, `pipeline`, `export`, `midi-export`, `mgl compile` and `recipes compose`, and for `shape`,
  `beat-feel`, `kick-lock`, `harmonize`, `restyle` and `song-from-source` when they would write MIDI.
- **FR-006**: Every run that isn't refused by FR-001 or FR-002 MUST give the same files, messages and exit codes as before.
- **FR-007**: The guide to the commands MUST name the refusal.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 13 of 13 commands an existing project keeps every byte when its name is given for MIDI. Planted fault: the check is left out; the test turns red.
- **SC-002**: In 13 of 13 commands a project under another name keeps every byte. Planted fault: only the ending is looked at.
- **SC-003**: Every earlier test of the 13 commands passes unchanged.

## Assumptions

- The older files that aren't projects, plans or charts by name are still replaced; the general rule is MG-5325, which waits for the owner.
- A plan or a chart under another name (`notes.txt`) isn't recognised by its content; it belongs to MG-5325 too. A project has a mark of its own at its
  beginning, a chart hasn't.
- Files that aren't given with `--out` (`--source-map`, `--manifest`, `--fit-report`) aren't meant here; the port files of `export` are judged like `--out` (contract).
- `lanes export --replace`, `midigenesis_ws export --overwrite`, studio outputs with `--overwrite` and `render --out` (audio) still replace a project, plan or chart given as
  their output, and `kick-lock` writes a chart over a project named `x.mgchart`; these belong to MG-5325.
- The words of the messages are new and wait for the owner's yes.

## Privacy

Nothing is sent. Only the beginning of the file named by the person is read.
