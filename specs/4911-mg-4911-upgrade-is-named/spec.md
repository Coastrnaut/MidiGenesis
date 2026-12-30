# Feature Specification: The upgrade of a song and its safety copy are named

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4911, spec folder `specs/4911-mg-4911-upgrade-is-named`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4911, the lead's brief of 2026-12-25; research R291, findings F3 and F5 (first point). Follows MG-4909.

**Replaced in part (2026-12-29)**: MG-5235 has joined since and has the line about an upgrade: `songUpgradeLine`, one line on the error
stream with both versions and the full path of the copy, tested by `commandLineSaysIt` and `toolServerSaysIt` in
`tests/gui/test_mg5235_ask_before_upgrade.cpp`. So user story 1, FR-001, FR-002, FR-003 and FR-006 are met by MG-5235, in MG-5235's
words. This feature adds no second line. It adds the next step in the refusal of a reading command (user story 2) and the true list of
an import (user story 3).

## Background (facts at c4f3744e99)

- Every writing command upgrades a song of an older format when it opens it, after one safety copy in `migration-backups/` of the
  song's folder. No command says so or names the copy (R291: 0 of 140 runs). The studio window already names it.
- A command that only reads refuses such a song with "the workspace needs a schema upgrade, which a read-only open cannot apply".
  It does not say what the person can do.
- The import of a project file of song version 0 lists `/bpm` and `/ppq` as "not imported", although both are applied. A tempo
  written as text is replaced by 120 BPM with the same line, so real and false loss read alike.
- The architecture guide says that restoring a safety copy is not offered in the studio; it is (MG-1394).

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Where does the note go: standard output or the error stream? → A: The error stream. `--json` answers stay one document, and
  scripts that read standard output see no change.
- Q: How often is it said? → A: Once, by the command whose open made the upgrade. The copy itself stays listed where it is today.
- Q: Does the note stop or ask anything? → A: No. The upgrade happens as before; only the silence ends.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that the song was upgraded and where the copy is (Priority: P1)

**Why this priority**: an older program can no longer open the upgraded song. Without the note nobody knows that, or that a copy
from before exists.

**Independent Test**: run a writing command on a song of an older format, then again, then restore from the named folder.

**Acceptance Scenarios**:

1. **Given** a song of an older format, **When** a writing command, a studio command or the tool server opens it for writing,
   **Then** the error stream says from which format to which it was upgraded and names the folder of the safety copy.
2. **Given** the same run with `--json`, **When** it ends, **Then** standard output is one JSON document without the note.
3. **Given** the upgraded song, **When** the next command runs, **Then** the note does not appear again.
4. **Given** the folder that the note names, **When** the person runs `midigenesis_ws restore` on it, **Then** a new song is made of
   the copy.

---

### User Story 2 - A command that only reads says what to do (Priority: P2)

**Why this priority**: the refusal is right, but it leaves the person without a next step.

**Independent Test**: run a reading command on a song of an older format.

**Acceptance Scenarios**:

1. **Given** a song of an older format, **When** a reading command other than `health` and `validate` opens it, **Then** it is
   refused as today (exit 7), names both formats, says that opening it once in the studio or running a writing command upgrades
   it after a safety copy, and changes nothing.

---

### User Story 3 - The import tells real from false loss (Priority: P2)

**Why this priority**: a person who reads "tempo not imported" checks or gives up a correct import.

**Independent Test**: import two project files of song version 0, one with a numeric and one with a text tempo.

**Acceptance Scenarios**:

1. **Given** a version-0 file with a numeric tempo and ticks per quarter note, **When** it is imported, **Then** both are applied
   and neither is listed as not imported.
2. **Given** a version-0 file whose tempo is text, **When** it is imported, **Then** the list says that the tempo is not a number
   and that 120 BPM is used instead.

### Edge Cases

- The song has the current format: no note.
- The open fails before or during the upgrade: the refusal as today, no note.
- A version-0 file that also holds a newer time map: `/bpm` and `/ppq` are not read then, and are listed as today.
- Other fields that the import does not read: listed as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every command line program that opens a song for writing MUST say on the error stream, once, that this open upgraded
  the song, from which format to which, and where the safety copy is.
- **FR-002**: The note MUST NOT change standard output, the exit code or the upgrade itself.
- **FR-003**: The restore command MUST make a song from the folder that the line names.
- **FR-004**: The refusal of a reading open of an older song MUST name both formats and what upgrades the song.
- **FR-005**: The import MUST NOT list the tempo or the ticks per quarter note of a version-0 file as not imported when they were
  applied, and MUST name a value that is not a number together with the value used instead.
- **FR-006**: The architecture guide MUST describe the note and the two ways to restore a safety copy. Accepted when its section "Schema upgrades" says that a
  command that writes prints one line on the error stream with the folder of the safety copy, and names **File > Restore Backup as New
  Workspace...** and `midigenesis_ws restore` as the two ways to make a new song from it.

### Key Entities

- **Safety copy**: the copy of the song file that the upgrade makes first, with its format before, its format after and its folder.

## New wording (defaults, for the owner's list)

- "the song has an older format (N; this program uses M) and needs a schema upgrade, which reading cannot make. Open it once in the
  studio, or run a command that writes to it, for example midigenesis_ws backup DIR; a safety copy is made first"
- "the tempo is not a number; 120 BPM is used instead"; "the ticks per quarter note are not a number; 480 is used instead"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the tested upgrades by a command name the format before and the folder of the copy; a second run names none.
- **SC-002**: `midigenesis_ws restore` makes a song from the named copy in the test.
- **SC-003**: 0 false and 1 of 1 true "not imported" lines for the tempo in the two planted version-0 files.
- **SC-004**: Each planted fault (no note, tempo called lost, text tempo without a name) turns its named test red.

## Assumptions

- The tool server prints the same line (MG-5235, `toolServerSaysIt`).
- F1, F4 and the other points of F5 of R291 have or get their own ids and are out of scope.
