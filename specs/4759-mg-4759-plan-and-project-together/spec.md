# Feature Specification: A patch or fill replaces the plan and the project together, or neither

**Feature Branch**: `feat/mg-4754-4755-no-overwrite` (ledger id MG-4759, spec folder `specs/4759-mg-4759-plan-and-project-together`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4759, a lost-work fault confirmed by the lead in main's code.

## Background (facts at integ/rolling 9c3edf840f)

- `mgl patch PLAN PROJECT PATCH` and `mgl fill PLAN PROJECT` write two files: the changed plan (`--out-plan`) and the changed song
  (`--out-project`). People name the inputs as outputs to edit in place.
- The plan is written first. If the project then cannot be written, the message names only the project. The plan file is already the
  new one and the old plan is gone. The pair no longer belongs together, and the next patch is refused or changes the wrong song.
- A replaced project leaves a backup (`FILE.mgproj.bak`); a replaced plan leaves none.
- `--out-plan` and `--out-project` may name one file today; the project then replaces the plan that was just written.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Are other commands with two outputs covered? → A: `mgl compile`, `mgl import` and `generate`, which use the same way of writing. The others are listed as not covered.
- Q: Is a project that is replaced in place named? → A: Yes. A note on standard error names the backup that holds the earlier project.
- Q: Which file is replaced first? → A: The plan, then the project's backup, then the project. The order does not matter to the person because a failure puts everything back.
- Q: Is the backup of the project put back too when the project cannot be replaced? → A: Yes. The backup is part of the set, so an older backup is not lost for a run that changed nothing.
- Q (2026-12-29): MG-5271 saves the same two files with a note, so that a program that is stopped between them can be finished later. Which
  way stays for `mgl patch` and `mgl fill`? → A: MG-5271's. It also holds after a stop. Its message says "both files are as before". This
  feature keeps the name check before it, the note about the replaced project after it, and the rule about the older backup.
- Q (2026-12-29): Is the backup itself safe while it is written? → A: Yes. It is written whole beside the older one and then replaces it, so a
  stop or a full disk at that moment costs no older backup. A backup name that is a link is replaced; the file it points to is not changed.
- Q: Is a failure of the disk to confirm the last step a failed run? → A: As today it is reported and the exit code is 3, but the files are not put back, because they are in place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed write leaves the old pair (Priority: P1)

A person patches a plan and its project in place. The project cannot be written (the file is locked, the disk is full, the name is a
folder). Both files are then exactly as they were, and the message says so.

**Why this priority**: today the only copy of the old plan is lost and nothing says so.

**Independent Test**: make the project's write fail; the command exits 3 and the plan is byte for byte the old one.

**Acceptance Scenarios**:

1. **Given** `--out-plan` naming the plan and a project output that cannot be written, **When** `mgl patch` runs, **Then** it exits 3,
   the plan has its old bytes and the message names the project and says that no file was changed.
2. **Given** the same with `mgl fill`, **When** it runs, **Then** the result is the same.
3. **Given** `--out-plan` naming a new file, **When** the project cannot be written, **Then** the new plan file does not exist.
4. **Given** the plan cannot be put back, **When** the command fails, **Then** the message says which file is new, which is as before
   and that the next `mgl patch` or `mgl fill` with these two files finishes the save.

---

### User Story 2 - The two outputs and the inputs are not mixed up (Priority: P2)

**Why this priority**: naming one file twice loses the plan at once.

**Independent Test**: name one file for both outputs; the command exits 2 and nothing is written.

**Acceptance Scenarios**:

1. **Given** `--out-plan` and `--out-project` naming one file, **When** patch or fill runs, **Then** it exits 2 and nothing is written.
2. **Given** `--out-plan` naming the project or the patch file, or `--out-project` naming the plan or the patch file, **When** patch or
   fill runs, **Then** it exits 2 and nothing is written.
3. **Given** `--out-plan` naming the plan and `--out-project` naming the project, **When** patch or fill runs, **Then** both are
   replaced, the command exits 0, as today, and standard error says that the project was replaced and names the backup.

### User Story 3 - Compile, import and generate leave no half-written set (Priority: P2)

A person compiles or generates to a MIDI file and a project. The project cannot be written. The older MIDI file is as it was.

**Why this priority**: these commands replace the first file before they fail on the second; the older MIDI file is lost, though it is
no input.

**Independent Test**: each command with a project output that cannot be written exits 3 and the older `--out` file has its old bytes.

**Acceptance Scenarios**:

1. **Given** an older MIDI file named by `--out`, **When** `mgl compile` or `generate` cannot write `--project`, **Then** it exits 3, the
   MIDI file has its old bytes and the message says that no file was changed.
2. **Given** `mgl import` with both outputs, **When** the project cannot be written, **Then** the older plan output has its old bytes.

### Edge Cases

- The program is killed between the two replacements: each file is whole; the plan is the new one and the project the old one. The new
  project is in MG-5271's note beside the project, and the next `mgl patch` or `mgl fill` finishes the save. The earlier plan is not
  kept anywhere. For the commands of FR-007 each file is whole, too, and the earlier content is still beside it under a working name.
  Making two replacements one step for a killed program is not possible with ordinary files and is not promised.
- The disk cannot confirm that a replaced file is stored: both files are in place; the message says so, as today.
- A `--dry-run` writes nothing, as today.
- A read-only project file that can still be replaced on the system behaves as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before `mgl patch` and `mgl fill` replace any file, they MUST have written MG-5271's note beside the project: the new
  project in full and the checksums of both files before and after. Each file MUST be written in full beside its target and then
  replace it in one step. The commands of FR-007 MUST prepare all their files and backups in full beside the targets before they
  replace any file.
- **FR-002**: If a replacement fails, the files already replaced MUST be put back, and a file that did not exist before MUST be removed.
- **FR-003**: The message after a failure MUST name the file that failed and say that no file was changed (patch and fill: "both files are as before"); or, if a file could not be put
  back, name each file that is new and each that is as before, and, for the commands of FR-007, where the earlier content is kept. Patch
  and fill say instead that the next one finishes the save; they keep no copy of the earlier plan. The exit code stays 3.
- **FR-004**: Both commands MUST exit 2 before anything is written when the two outputs are one file, when `--out-plan` names the
  project or the patch file, or when `--out-project` names the plan or the patch file.
- **FR-005**: `--out-plan` naming the plan and `--out-project` naming the project MUST stay allowed.
- **FR-006**: The bytes of the plan, the project and the backup, and the printed receipt of a successful run MUST stay as they are. No
  working file may be left. The one addition is the note of FR-008 on standard error.
- **FR-007**: `mgl compile` (MIDI, project, source map), `mgl import` (plan, project) and `generate` (MIDI, project, fit report) MUST write
  their files in the same way as FR-001..FR-003.
- **FR-008**: When `mgl patch` or `mgl fill` replaces the project it read, it MUST say so on standard error and name the backup. When it
  replaces the plan it read, it MUST say that no copy of the earlier plan is kept.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the project's write failing, 100% of the files named in the command have their old bytes, for patch and for fill.
- **SC-002**: With a failing putting back, the message names the state of every file. For the commands of FR-007 the kept earlier copy
  has the old bytes; for patch and fill the note stays, and the next one finishes the save.
- **SC-003**: Every mixed-up pair of names of User Story 2 exits 2 with nothing written.
- **SC-004**: The existing patch and fill tests pass unchanged, and no extra file is left after a successful run.
- **SC-005**: With today's order put back (plan first, then project), the tests of User Story 1 fail; without the name check, those of
  User Story 2 fail.

- **SC-006**: With the project's write failing, the older `--out` file of `mgl compile`, `mgl import` and `generate` has its old bytes; with
  today's order put back, that test fails.

## Assumptions

- Depends on the shared set writer of MG-4754.
- Not covered: `preview` (manifest, then MIDI, then fit report), `recipes compose` (MIDI, then manifest), `chart-import` (chart, then
  report) and `midi-export` for a chart (MIDI, then occurrence file). MG-4846 writes their files together.
- `render --ab` needs no change: it already prepares both files first and puts the first back when the second fails.
- Patch and fill over the plan they read lose its comments, and there is no backup of the plan. That is as before; a proposal for an id of
  its own is in the closeout notes.
- No network, provider or privacy behaviour is touched.
