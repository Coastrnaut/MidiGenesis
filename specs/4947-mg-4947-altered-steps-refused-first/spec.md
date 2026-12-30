# Feature Specification: A song with an altered upgrade record is refused before anything in it changes

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4947, spec folder `specs/4947-mg-4947-altered-steps-refused-first`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4947, the lead's brief of 2026-12-25; research J4909, finding S2.

## Background (facts at 659717e5e2)

- A song file records each format upgrade it went through, with a fingerprint of the upgrade step. Opening an older song for writing
  makes a safety copy, runs the missing steps and stores them. Only then does the program compare the record with its own steps.
- When the record was altered, the song is already in the new format at that moment. The open is refused, and every later open is
  refused too: the song cannot be opened any more. Only the safety copy still has the old format, and its record is altered as well.
- The studio checks an older song before the upgrade, but not this record, so it lets such a song through.

## Clarifications

### Session 2026-12-26

- Q: Do the commands and the studio give the same code? → A: No. The command line gives `ws.schema.pin`; the studio makes its own check first
  and gives `ws.health.corrupt`, its code for any damaged song.

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: May the program repair the record itself? → A: No. It can't know whether only the record was changed or the song's tables too.
- Q: Is a safety copy made before the refusal? → A: No. Nothing is about to change, and the copy would hold the same altered record.
- Q: Which exit code does the command line give? → A: The one `ws.schema.pin` has today; this feature changes when the refusal comes, not
  its code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person's song survives a refused upgrade (Priority: P1)

A person runs a command that changes an older song whose record of earlier upgrades was altered, by a fault of the drive or by another
program. The command refuses, says why, and leaves the song exactly as it was.

**Why this priority**: today the refusal comes after the song was changed, and the song is lost for this program.

**Independent Test**: alter the record of an older song, run a writing command, and compare the song file before and after.

**Acceptance Scenarios**:

1. **Given** a song of any older format whose upgrade record was altered, **When** a command opens it for writing, **Then** the command
   fails with `ws.schema.pin`, says that the record of earlier upgrades was changed, that the song was not upgraded and that nothing
   was changed, and names the restore of a backup.
2. **Given** the same song, **When** the command has ended, **Then** the song file has the same bytes as before and no safety copy was
   made.
3. **Given** the same song, **When** its record is put right again, **Then** the next writing command upgrades it and `validate` finds no
   problems.

---

### User Story 2 - The studio refuses such a song in the same way (Priority: P1)

A person opens the same song in the studio. The window does not show it and says that the file is damaged, what is wrong, and that it
was neither upgraded nor changed.

**Why this priority**: the studio is where most songs are opened, and it lets this fault through today.

**Independent Test**: open an altered older song in the window and compare the file before and after.

**Acceptance Scenarios**:

1. **Given** an older song whose upgrade record was altered, **When** the person opens it in the studio, **Then** no song is shown, the
   message names the changed record and says "neither upgraded nor changed", the file keeps its bytes and format, and no safety copy is
   made.

### Edge Cases

- The program that last wrote the song was killed and its journal (`-wal`) is still there: the refused command changes neither the song file
  nor the journal.
- A step is missing from the record, a step too many stands in it, or a fingerprint differs: each counts as altered.
- A song of this program's format with an altered record: refused as today; nothing is upgraded there.
- An intact older song: upgraded as today, after one safety copy.
- A backup of such a song: its check fails on the temporary copy, as today; the backup itself is not touched.
- The record cannot be read, or not to its end: nothing is upgraded. A destroyed record is named as damage of the song (`ws.health.corrupt`),
  not as a change; another reading fault is reported as it is.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the safety copy and the first upgrade step, the program MUST compare the record of earlier upgrades with its own
  steps up to the song's format, and MUST refuse the song when they differ. This holds for every way that opens a song for writing.
- **FR-002**: The refusal MUST leave the bytes of the song file and of its journal (`-wal`) unchanged and MUST NOT make a safety copy.
- **FR-003**: On the command line the refusal MUST use the code `ws.schema.pin` and say what was changed, that the song was not upgraded, and that a backup can
  be restored as a new song.
- **FR-004**: The studio MUST make the whole check of an older song that `validate` makes (MG-4909) before the upgrade, and refuse the
  song with `ws.health.corrupt` when it finds anything.
- **FR-005**: The architecture guide MUST say that such a song is refused before anything changes. Accepted when its section on schema
  upgrades says so and names the code.

### Key Entities

- **Upgrade record**: one entry for each format the song went through, with the step's fingerprint.

## New wording (defaults, for the owner's list)

- "the record of earlier upgrades in this song was changed: it does not match format N. The song was not upgraded; nothing was changed.
  Restore a backup into a new workspace"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the oldest and the newest older format, 0 bytes of an altered song change through a refused command.
- **SC-002**: 100% of these songs open again once their record is put right; before this change none did.
- **SC-003**: Each planted fault of quickstart.md turns its named test red.

## Assumptions

- The tests build their older songs from the program's own steps and the rows of a new song; the studio test uses the committed song of an
  earlier version.
- Refusing every other damaged older song on the command line is MG-4961.
- A lock file that a refused command leaves in the folder, as today, is no part of the song.
