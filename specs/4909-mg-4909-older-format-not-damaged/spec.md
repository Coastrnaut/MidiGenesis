# Feature Specification: A healthy song of an older format is not called damaged

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4909, spec folder `specs/4909-mg-4909-older-format-not-damaged`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4909, the lead's brief of 2026-12-25; research R291, finding F2 ("False damage alarm on a healthy older song").

## Background (facts at c4f3744e99)

- `midigenesis_ws health` and `midigenesis_ws validate` open a song for reading only. A song written by an older program version
  needs a file upgrade first, which a reading open cannot make, so that open fails.
- `health` counts every failed open as damage (`src/cli_ws/ws_cli.cpp`, cmdHealth) and `validate` lists it as a problem and tells
  the person to recover from a backup (cmdValidate). Both exit 5. R291 saw it on every older format it tried (1 to 10).
- `health` calls a song of a newer program version damaged too; `validate` names that case correctly.
- Someone could give up a healthy song, and the next change of the file format would do it to every song.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which exit code does the third answer have: 0 or a code of its own? → A: 0. Nothing is wrong and nothing has to be done, and
  a script that reads every other code as damage would go on giving up healthy songs. `--json` tells the two apart with `olderFormat`.
- Q: How much is checked without the upgrade? → A: What needs no upgrade: the file's pages, the links between its records, every
  stored object against its fingerprint, the one song record and the recorded upgrade steps. The history is checked after the
  upgrade, and the answer says so.
- Q: What does `health` do with a song of a newer format? → A: It refuses it with `ws.schema.newer` (exit 7), as `validate` does.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person checks an older song and keeps it (Priority: P1)

A person runs `health` or `validate` on a song that an older MidiGenesis wrote. The answer says that the song has an older
format, is not damaged, and is upgraded when it is next opened, after a safety copy. It offers no backup and no recovery.

**Why this priority**: today's answer tells the person to give up a healthy song.

**Independent Test**: build one song in every older format, run both commands, with and without `--json`, and compare the folder
before and after.

**Acceptance Scenarios**:

1. **Given** a healthy song of any older format, **When** `health` or `validate` runs, **Then** it exits 0, says "older format
   (N; this program uses M), not damaged; it is upgraded when you next open it, and a safety copy is made first", and names no
   problem, backup or recovery.
2. **Given** the same song, **When** a command runs with `--json`, **Then** `ok` is true, `problems` is empty and `olderFormat`
   holds the song's format, the program's format and the message.
3. **Given** the same song, **When** both commands have run, **Then** every file of the folder has the same bytes as before and
   no safety copy, lock or other file was added.
4. **Given** the same song, **When** either command answers, **Then** the answer itself, in the text and in `--json`, says that
   the version history was not checked and is checked only after the upgrade.
5. **Given** the same song, **When** a command next opens it for writing, **Then** it is upgraded after one safety copy, and
   `validate` then finds no problems.

---

### User Story 2 - Real damage is still named (Priority: P1)

A person checks a song that is really damaged, in the current or an older format, and still learns that.

**Why this priority**: an answer "not damaged" on a damaged song would be worse than today's false alarm.

**Independent Test**: damage a stored object, the recorded upgrade steps and the file itself, in current and older formats.

**Acceptance Scenarios**:

1. **Given** a song of this format with a stored object that lost its bytes, **When** either command runs, **Then** it exits 5.
2. **Given** a song of an older format with such an object, altered upgrade steps, or a file that is cut off, **When** either
   command runs, **Then** it exits 5, names what is damaged and does not say "not damaged".

---

### User Story 3 - A song of a newer program is refused, not called damaged (Priority: P2)

**Why this priority**: the same false alarm in the other direction; `validate` already does it right.

**Independent Test**: mark a song with a newer format and run both commands.

**Acceptance Scenarios**:

1. **Given** a song of a newer format, **When** either command runs, **Then** it exits 7 with `ws.schema.newer`, changes nothing
   and names no backup to restore.

### Edge Cases

- The older song file is damaged so badly that it cannot be opened at all: exit 5, as today.
- The older song is open in another window: `health` also reports that it can only be read here, as today, and exits 7.
- Free space is below the margin: `health` reports it as today and exits 7; the older format is still named as not damaged.
- A folder without a song, and a missing folder: the same refusals as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `health` and `validate` MUST answer a healthy song of an older format with the older-format text and exit 0, unless
  `health` refuses for another reason it reports today (space, open elsewhere, not writable).
- **FR-002**: With `--json` both MUST add `olderFormat` with `schema`, `current` and `message`. No answer for another song gets
  this field, so today's documents stay as they are.
- **FR-003**: Neither command MAY upgrade the song or write anything into its folder.
- **FR-004**: For a song of an older format both MUST check the pages, the links between records, each stored object, the song
  record and the recorded upgrade steps. Any finding is damage: named, exit 5. The answer MUST say that the history is checked
  after the upgrade.
- **FR-005**: `health` MUST refuse a song of a newer format as `validate` does (`ws.schema.newer`, exit 7).
- **FR-006**: The user guides MUST describe the third answer and its exit code.

### Key Entities

- **Older format**: the song file's own format number, below the number this program writes, and what was found damaged in it.

## New wording (defaults, for the owner's list)

- "older format (N; this program uses M), not damaged; it is upgraded when you next open it, and a safety copy is made first"
- "the file and its stored data were checked; the history is checked after the upgrade"
- Problem lines: "song record: the file holds N song records instead of one"; "upgrade steps: the recorded steps do not match format N"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every older format, 4 of 4 runs (two commands, with and without `--json`) exit 0 and call the song not damaged.
- **SC-002**: 0 bytes of the song's folder change through these runs.
- **SC-003**: 100% of the planted damages, in the current and in older formats, still exit 5.
- **SC-004**: Each planted fault (today's lines, the check left out, newer called damaged) turns its named test red.

## Known limit

The version history of an older song is checked only after the upgrade, because reading it needs the current format. Damage that
lies only in the history of an older song is therefore not found by `health` or `validate` before the song is opened. The person
reads this limit in the answer itself (acceptance scenario 4 of user story 1), not only here.

## Assumptions

- The older songs of the test are built from the program's own upgrade steps and the rows of a new song, as R291 did; no file
  written by an old program is at hand.
- Reading a song may leave the two journal helper files that any reader may make; they are no part of the song.
- Naming the upgrade itself and its safety copy is MG-4911.
