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

- Q: May `mgl compile --base X --project X` update the base in place? → A: No, it is refused. The lead asked for every input; no document or test uses that form, and `mgl patch` edits in place.
- Q: Which exit code do the newly closed commands use? → A: 2, except `mgl registers` (5) and `suggest` (its own check, 1), which keep the code they already use for this refusal.
- Q: Is `lanes copy X --out X --replace` a fault? → A: No. `--replace` is the person's explicit yes to writing over an existing file, so it stays, as `--overwrite` does in `studio` and `midigenesis_ws`.
- Q: Is a project's backup copy (`X.mgproj.bak`) compared with the inputs? → A: No; naming a backup as the base while writing the project it belongs to is reported as a known gap.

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
2. **Given** a base song, **When** `mgl compile song.mgl --base base.mgproj` runs with an output naming `base.mgproj`, **Then** it
   exits 2 and `base.mgproj` and its backup are unchanged.
3. **Given** a song, **When** `mgl decompile` runs with `--out` naming it, **Then** it exits 2 and the song is unchanged.
4. **Given** a file to import, **When** `mgl import` runs with `--out` or `--project` naming it, **Then** it exits 2 and the file is
   unchanged.
5. **Given** two outputs of one command that name one file, **When** it runs, **Then** it exits 2 and nothing is written.
6. **Given** an older file that is no input, **When** it is named as `--out`, **Then** it is replaced and the command exits 0, as today.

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

Every command of `midigenesis`, `midigenesis_ws` and `studio` that takes an output path is listed with the inputs it compares. A gap
that takes one line is closed; the others are reported.

**Why this priority**: the same loss sits in less used commands, and an unlisted gap is found only by losing a file.

**Independent Test**: for each command closed here, one run with the output naming the unchecked input is refused and the input is
unchanged; the table names every command.

**Acceptance Scenarios**:

1. **Given** a command closed here, **When** an output names a file it reads, **Then** it refuses with its usual exit code for this
   (2; 5 for `mgl registers`; 1 for `suggest`) and the file is unchanged.
2. **Given** a command that edits its file in place on purpose, **When** it runs in place, **Then** it works as today and the table
   says so.

### Edge Cases

- The output does not exist and the input does: only the same full name counts, so a new name beside the input is allowed.
- An input option that is absent or empty is not compared.
- `mgl patch` and `mgl fill` edit in place (`--out-plan` naming the plan, `--out-project` naming the project); that stays, and MG-4759
  deals with their failed writes.
- `format` and `transitions` keep their own messages.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl compile` MUST refuse when `--out`, `--project` or `--source-map` names the plan or the `--base` song, or when two of
  them name one file.
- **FR-002**: `mgl decompile` MUST refuse when `--out` names the song it reads.
- **FR-003**: `mgl import` MUST refuse when `--out` or `--project` names the file it reads, or when both name one file.
- **FR-004**: These refusals MUST exit 2 before anything is written, and MUST name the option, the file and that nothing was written.
- **FR-005**: The comparison MUST catch another letter case where the disk ignores case, a relative path, a short name, a hard link and
  a symbolic link, wherever the system can tell.
- **FR-006**: Every command of the three programs that takes an output path MUST be listed with the inputs it compares and what is
  missing. A gap that one comparison closes MUST be closed; every other gap MUST be reported with its reason.
- **FR-007**: An existing file that is not an input or another output of the command MUST be replaced as today. Successful output bytes
  and messages MUST NOT change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every refused case all files named in the command are byte for byte unchanged and no new file exists.
- **SC-002**: Every spelling the system supports is refused; every skipped spelling is named in the test output.
- **SC-003**: The command table covers 100% of the commands that take an output path, and every difference from research's own table of
  runs is explained.
- **SC-004**: The existing tests of the changed commands pass unchanged.
- **SC-005**: With today's behaviour put back, the tests of User Stories 1, 2 and 3 each fail.

## Assumptions

- Compiling a plan onto its own base song with `--project` naming the base is refused too: the lead asked for every input, no document
  or test uses that form, and `mgl patch` is the command that edits in place.
- Part-clip exports (group 18) and the failed import (MG-4747) are separate work.
- No network, provider or privacy behaviour is touched.
