# Feature Specification: A command never writes its output over a file it reads

**Feature Branch**: `feat/mg-4754-4755-no-overwrite` (ledger id MG-4755, spec folder `specs/4755-mg-4755-output-never-replaces-input`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4755, a lost-work fault confirmed by the lead in main's code.

## Background (facts at integ/rolling 9c3edf840f)

- `mgl compile`, `mgl decompile` and `mgl import` never compare their output names with the files they read. `mgl compile song.mgl
  --out song.mgl` replaces the plan with MIDI data and exits 0.
- `mgl format`, `mgl transitions`, `render`, `export --out` and most other commands already refuse this with exit 2.
- Some more commands have the same gap for a second input (a parent project, a pins file, a trace), and three compare full names only,
  so a hard link to the input passes.
- The shared comparison (MG-1387) knows other letter case, relative paths, short names, hard links and symbolic links.
- An existing file that is not an input is replaced without asking (`docs/cli/README.md`, "Existing files"). Scripts rely on it.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: May `mgl compile --base X --project X` update the base in place? → A: Yes (lead, 25 December). It is editing in place, as with `mgl patch`; the earlier project stays in its backup and the message names that backup. Every other output naming the base is refused.
- Q: Which exit code do the newly closed commands use? → A: 2, except `mgl registers` and `suggest` (5), which keep the code they already use for this refusal.
- Q: Is `lanes copy X --out X --replace` a fault? → A: No. `--replace` is the person's explicit yes to writing over an existing file, so it stays, as `--overwrite` does in `studio` and `midigenesis_ws`.
- Q: Is a project's backup copy (`X.mgproj.bak`) compared with the inputs? → A: Yes. A name the program makes itself counts like a typed one: the backup, a port file (MG-4754), a report or envelope of fixed name in `--dir`.
- Q: Where is the comparison made? → A: Once, before a command does anything, from one list that says what each command reads and writes. Commands with their own option reader ask the same comparison. Commands that refuse every existing file need no comparison.
- Q (2026-12-29): `part-clip` replaced an earlier clip of the same name without asking. → A (lead): It refuses unless `--overwrite` is given.
  The other commands that replace an older file keep their contract; they are listed for a feature of their own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compile, decompile and import keep their inputs (Priority: P1)

A person types the plan's own name as the output, by mistake or through a completed path. The command refuses before it writes and
names the file.

**Why this priority**: today the plan is gone and the command reports success.

**Independent Test**: run each of the three commands with each output option naming each file it reads; every run exits 2 and all
files are byte for byte the same.

**Acceptance Scenarios**:

1. **Given** a plan `song.mgl`, **When** `mgl compile song.mgl` runs with `--out`, `--project` or `--source-map` naming `song.mgl`,
   **Then** it exits 2, the message names the option and the file, and nothing is written.
2. **Given** a base song, **When** `mgl compile song.mgl --base base.mgproj` runs with `--out` or `--source-map` naming `base.mgproj`,
   **Then** it exits 2 and `base.mgproj` and its backup are unchanged.
3. **Given** a song, **When** `mgl decompile` runs with `--out` naming it, **Then** it exits 2 and the song is unchanged.
4. **Given** a file to import, **When** `mgl import` runs with `--out` or `--project` naming it, **Then** it exits 2 and the file is
   unchanged.
5. **Given** two outputs of one command that name one file, **When** it runs, **Then** it exits 2 and nothing is written.
6. **Given** the same base song, **When** `--project` names it, **Then** the command exits 0, `base.mgproj.bak` holds the earlier project
   and the message names it.
7. **Given** an older file that is no input, **When** it is named as `--out`, **Then** it is replaced and the command exits 0, as today.

---

### User Story 2 - Another spelling of the same file is caught (Priority: P1)

The output names the input through other letter case, a relative path, a short name, a hard link or a symbolic link.

**Why this priority**: the file is lost in the same way, and the person has less chance to see it.

**Independent Test**: run `mgl compile` once for each spelling the system can make; each run exits 2 and the plan is unchanged.

**Acceptance Scenarios**:

1. **Given** each spelling that the system supports, **When** it is used as `--out`, **Then** the command exits 2 and the plan is
   unchanged.
2. **Given** a spelling that the system cannot make (no short names, no right to make a symbolic link), **When** the test runs,
   **Then** it says which spelling it skipped.

---

### User Story 3 - Every other command is checked and the gaps are known (Priority: P2)

No command of `midigenesis` lets an output name an input or another output of the same call. Every command of `midigenesis`,
`midigenesis_ws` and `studio` that takes an output path is listed with the inputs it compares; what stays open is reported.

**Why this priority**: the same loss sits in less used commands, and an unlisted gap is found only by losing a file.

**Independent Test**: for each command closed here, one run with the output naming the unchecked input is refused and the input is
unchanged; the table names every command.

**Acceptance Scenarios**:

1. **Given** a command closed here, **When** an output names a file it reads, **Then** it refuses with its usual exit code for this
   (2, or 5 for `mgl registers` and `suggest`) and the file is unchanged.
2. **Given** a command that edits its file in place on purpose, **When** it runs in place, **Then** it works as today and the table
   says so.

### Edge Cases

- The song lies in the bundle folder that `export --dir --replace` would remove, by its own name or through a link: refused.
- `suggest --score-batch` makes a MIDI file that is `--out` or a file it reads; `listen package` makes a trial clip whose name is a clip it
  reads: refused.
- The output does not exist and the input does: only the same full name counts, so a new name beside the input is allowed.
- An input option that is absent or empty is not compared.
- `mgl patch` and `mgl fill` edit in place (`--out-plan` naming the plan, `--out-project` naming the project); that stays, and MG-4759
  deals with their failed writes.
- `format` and `transitions` keep their own messages.
- A project output leaves a backup only when the project exists; only then is the backup name compared.
- `generate --out X --project X` and every other pair of outputs of one call that name one file: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl compile` MUST refuse when `--out`, `--project` or `--source-map` names the plan, when `--out` or `--source-map` names
  the `--base` song, or when two of them name one file. `--project` naming the `--base` song MUST stay allowed.
- **FR-002**: `mgl decompile` MUST refuse when `--out` names the song it reads.
- **FR-003**: `mgl import` MUST refuse when `--out` or `--project` names the file it reads, or when both name one file.
- **FR-004**: These refusals MUST exit 2 before anything is written, and MUST name the option, the file and that nothing was written.
- **FR-005**: The comparison MUST catch another letter case where the disk ignores case, a relative path, a short name, a hard link and
  a symbolic link, wherever the system can tell.
- **FR-006**: Every command of the three programs that takes an output path MUST be listed with the inputs it compares and what is
  missing. In every command of `midigenesis` that replaces an existing file, an output that names an input or another output of the same
  call MUST be refused before anything is written, by one shared comparison. Four commands stay allowed because the person asked for it: `lanes copy X --out X --replace`,
  `mgl patch` and `mgl fill` with their own plan or project in place, and `mgl compile` with `--project` naming its base (FR-001). Every gap left MUST be reported with its reason.
- **FR-010**: `export --dir --replace` MUST refuse with exit 2, naming the file and the folder, when the song it reads lies inside the bundle
  folder that would be removed. Other files of the person in that folder are MG-4876.
- **FR-007**: An existing file that is not an input or another output of the command MUST be replaced as today. Successful output bytes
  and messages MUST NOT change, except for the note of FR-009.
  `part-clip` is the one exception (FR-011).
- **FR-011**: `part-clip` MUST refuse with exit 5 and change nothing when its clip or its sound file is there already, unless the person adds
  `--overwrite`; the message MUST name the file and the option. A file that another program makes while the clip is written counts, too. With or without it, neither file may be the song that is read (exit 2).
- **FR-008**: A file name that the program makes itself (the backup of a project it replaces, a file of fixed name in `--dir`) MUST be
  compared like a typed one.
- **FR-009**: When `mgl compile` replaces its base project, it MUST say so on standard error and name the backup.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every refused case all files named in the command are byte for byte unchanged and no new file exists.
- **SC-002**: Every spelling the system supports is refused; every skipped spelling is named in the test output.
- **SC-003**: Every case of research's table (R278) in which an output names an input or another output is a row of a test table and is
  refused, or is allowed by FR-001 or MG-4759 and named as such. The command table covers 100% of the commands that take an output path, and every difference from research's own table of
  runs is explained.
- **SC-004**: The existing tests of the changed commands pass unchanged. Only refusal texts changed: every one now reads "--out is the input file"
  (before "names the input file"), `song-from-source` and `kick-lock` say
  "the input file" (before "the source file"), `suggest` names the file.
- **SC-006**: An older report or candidate file of `suggest` and `studio stats validate` keeps its content until the new one is complete.
- **SC-005**: With today's behaviour put back, the tests of User Stories 1, 2 and 3 each fail.

## Assumptions

- Replacing an unrelated older file without a question is documented behaviour and stays.
- Part-clip exports (group 18) and the failed import (MG-4747) are separate work.
- No network, provider or privacy behaviour is touched.
