# Feature Specification: A healthy song of an older format is not called damaged

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4909, spec folder `specs/4909-mg-4909-older-format-not-damaged`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4909, the lead's brief of 2026-12-25; research R291, finding F2 ("False damage alarm on a healthy older song").

## Background (facts at c4f3744e99)

- `midigenesis_ws health` and `midigenesis_ws validate` open a song for reading only. A song written by an older program version
  needs a file upgrade first, which a reading open cannot make, so that open fails.
- `health` counts every failed open as damage and `validate` lists it as a problem and tells
  the person to recover from a backup. Both exit 5. R291 saw it on every older format it tried (1 to 10).
- `health` calls a song of a newer program version damaged too; `validate` names that case correctly.
- Someone could give up a healthy song, and the next change of the file format would do it to every song.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Which exit code does the third answer have: 0 or a code of its own? → A: 0. Nothing is wrong and nothing has to be done, and
  a script that reads every other code as damage would go on giving up healthy songs. `--json` tells the two apart with `olderFormat`.
- Q: How much is checked without the upgrade? → A: What needs no upgrade: the file's pages, the links between its records, every
  stored object against its fingerprint, the form of each date and data field that this format already has, the one song record
  and the recorded upgrade steps. The history and the log of AI exchanges are not checked, and the answer says so; it never says
  "not damaged".
- Q: What does `health` do with a song of a newer format? → A: It refuses it with `ws.schema.newer` (exit 7), as `validate` does.
- Q: What do the commands say when the song is busy, cannot be read, or is upgraded by another window meanwhile? → A: Busy or
  unreadable: it could not be checked (exit 5), never "damaged"; a file that another program holds: see the session of 2026-12-26. Upgraded meanwhile: the check reads one state of the file, and a
  command that finds the song upgraded between its steps starts once more.
- Q: What does a person with a damaged older song do? → A: Restore a backup or import an archive as a new song. Without a backup, an export reads a
  temporary upgraded copy (MG-4961) and leaves the song as it is.

### Session 2026-12-26

- Q: What do the commands and the studio say when another program, for example a virus scanner, holds the song file, or when it is only online? →
  A: The words and codes of MG-4859: "Another program ... is using the song file" (`ws.open.held`, exit 7) and "This song file is only
  online" (`ws.open.online_only`, exit 3). "Could not be checked" (exit 5) stays for a song that a MidiGenesis session keeps busy, and for
  a file that can't be read for another reason.
- MG-4859 has not joined yet (2026-12-29). Until it does, a file that another program holds is answered as busy: "could not be checked", exit 5,
  never "damaged". Everything here that names MG-4859 or `ws.open.*` is accepted with MG-4859, not with this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A person checks an older song and keeps it (Priority: P1)

A person runs `health` or `validate` on a song that an older MidiGenesis wrote. The answer says that the song has an older
format, that no damage was found, what was not checked yet, and that the song is upgraded when the person opens it in the studio or
changes it, after a safety copy. It offers no backup and no recovery.

**Why this priority**: today's answer tells the person to give up a healthy song.

**Independent Test**: build one song in every older format, run both commands, with and without `--json`, and compare the folder
before and after.

**Acceptance Scenarios**:

1. **Given** a healthy song of any older format, **When** `health` or `validate` runs, **Then** it exits 0, says "older format
   (N; this program uses M); it is upgraded when you open it in the studio or change it, and a safety copy is made first", and
   names no problem, backup or recovery.
2. **Given** the same song, **When** a command runs with `--json`, **Then** `ok` is true, `problems` is empty and `olderFormat`
   holds the song's format, the program's format and the message.
3. **Given** the same song, **When** both commands have run, **Then** every file of the folder has the same bytes as before and
   no safety copy, lock or other file was added, except the song file's two journal helper files (`-wal`, `-shm`), which any reader
   may leave behind.
4. **Given** the same song, **When** either command answers, **Then** the answer itself, in the text and in `--json`, says
   "No damage found. Not checked yet: the history and the AI exchange log. Run validate after the upgrade."
   and does not say "not damaged".
5. **Given** the same song, **When** a command next opens it for writing, **Then** it is upgraded after one safety copy, and
   `validate` then finds no problems.
6. **Given** the same song without its journal helper files in a folder where the person may not make files, **When** either
   command runs, **Then** the answer is the same as in scenarios 1, 2 and 4.
7. **Given** the same song, **When** another window upgrades it between the command's steps or while it is checked, **Then** the
   command exits 0 and names no problem.
8. **Given** the same song, **When** it is busy or cannot be read, **Then** `validate` says that it could not be checked, `health`
   gives `integrity` `unknown`, both exit 5, and neither says "damaged" nor offers a backup.
9. **Given** the same song, **When** another program holds its file for longer than the wait of MG-4859, or the file is only online, **Then**
   both commands refuse with `ws.open.held` (exit 7) or `ws.open.online_only` (exit 3), and neither says "damaged" nor offers a backup.

---

### User Story 2 - Real damage is still named (Priority: P1)

A person checks a song that is really damaged, in the current or an older format, and still learns that.

**Why this priority**: an answer "no damage found" on a song with damage that the check could see would be worse than today's false alarm.

**Independent Test**: damage a stored object, the recorded upgrade steps and the file itself, in current and older formats.

**Acceptance Scenarios**:

1. **Given** a song of this format with a stored object that lost its bytes, **When** either command runs, **Then** it exits 5.
2. **Given** a song of an older format with such an object, altered upgrade steps, a broken date, or a damaged page in a table,
   **When** either command runs, **Then** it exits 5, names what is damaged and does not say "No damage found".
3. **Given** the same damaged older song, **When** either command names the way out, **Then** it names the restore of a backup
   or the import of an archive, both into a new song, and the export through a temporary copy (MG-4961), and no command that would upgrade
   the song. When the recorded upgrade steps were altered it doesn't name the export, because that export is refused.
4. **Given** a song of an older format in which only a version's record in the history is missing, **When** either command runs,
   **Then** the answer is that of user story 1, scenario 4; and after the upgrade `validate` exits 5.
5. **Given** a song of an older format whose damage stops one of the checks before its end, **When** either command runs, **Then** it
   names what was found before, names the check that could not be finished, says that the format is older and exits 5; it does not
   say that the song could not be opened.

---

### User Story 3 - A song of a newer program is refused, not called damaged (Priority: P2)

**Why this priority**: the same false alarm in the other direction; `validate` already does it right.

**Independent Test**: mark a song with a newer format and run both commands.

**Acceptance Scenarios**:

1. **Given** a song of a newer format, also in a folder where the person may not make files, **When** either command runs, **Then**
   it exits 7 with `ws.schema.newer`, changes nothing and names no backup to restore.

### Edge Cases

- The older song file is damaged so badly that it cannot be opened at all, for example cut off in the middle: exit 5, as today. Its
  format cannot be read, so the answer is the one for a damaged song of this format.
- The studio opens an older song that a MidiGenesis session keeps busy: the open is refused with "could not be checked". Another program holds the
  file: refused with the words of MG-4859. In both cases the song is not called damaged and no backup is offered.
- A file with format 0 or none holds no finished song; it is not an older format, and the answers for it stay as today.
- The older song is open in another window: `health` also reports that it can only be read here, as today, and exits 7.
- Free space is below the margin: `health` reports it as today and exits 7; the older format is still named.
- A folder without a song, and a missing folder: the same refusals as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `health` and `validate` MUST answer a healthy song of an older format with the older-format text and exit 0, unless
  `health` refuses for another reason it reports today (space, open elsewhere, not writable).
- **FR-002**: With `--json` both MUST add `olderFormat` with `schema`, `current` and `message`. No answer for another song gets
  this field, so today's documents stay as they are.
- **FR-003**: Neither command MAY upgrade the song or write anything into its folder, except the song file's two journal helper
  files that any reader may leave behind.
- **FR-004**: For a song of an older format both MUST check the pages, the links between records, each stored object, the form of
  each date and data field that the format has, the song record and the recorded upgrade steps. Any finding is damage: named,
  exit 5. Damage that stops a check is a finding too, and what was found before it MUST still be named. The answer MUST name what was not checked, the history and the AI exchange log, and MUST NOT say "not damaged".
- **FR-005**: `health` MUST refuse a song of a newer format as `validate` does (`ws.schema.newer`, exit 7). Every command exits 7 for
  such a song; before this feature the code had no entry of its own and gave exit 3.
- **FR-006**: The guides `docs/cli/README.md` and `docs/architecture/README.md` MUST describe the older-format answer, its exit code
  0, the `olderFormat` field and the answer "could not be checked". Accepted when each of these four stands in the command line
  guide and the architecture guide's restore procedure says that an older format alone is not damage.
- **FR-007**: A song that cannot be opened for the check, or a song of an older format whose check cannot be finished, because it is
  busy, unreadable or protected, and in which no damage was found, MUST, unless another program holds the file or it is only online, be answered with "could not be checked" (exit 5; `--json`: `couldNotCheck`
  true in `validate`, `integrity` `unknown` in `health`), never as damaged. A song that another window upgrades during the command
  MUST be checked in one state, or once more from the start. The studio MUST refuse to open a song that is busy, unreadable or
  protected at that moment with the same reason, and MUST NOT call it damaged or offer a backup. A file that another program holds or that
  is only online MUST be answered as MG-4859 says (`ws.open.held`, exit 7; `ws.open.online_only`, exit 3).
- **FR-008**: For a damaged song of an older format both MUST name the restore of a backup (`validate` also the import of an archive) into a
  new song and, unless the upgrade steps were altered, the export through a temporary copy (MG-4961), and MUST NOT name a command that
  would upgrade the song.

### Key Entities

- **Older format**: a song file format number from 1 up to one below the number this program writes. A file with format 0 or none is no older
  format; it holds no finished song.

## New wording (defaults, for the owner's list)

- "older format (N; this program uses M); it is upgraded when you open it in the studio or change it, and a safety copy is made first"
- "No damage found. Not checked yet: the history and the AI exchange log. Run validate after the upgrade."
- "the song could not be checked: REASON" and "nothing was changed. Close other programs that use the song, check that you may read its folder, and run validate again"
- "the song file is damaged; nothing was changed. Keep it as it is and recover into a new workspace: ..."
- `health`: "nothing was changed; keep this copy as it is - restore a backup into a new workspace with midigenesis_ws restore BACKUP_FOLDER
  --into NEWDIR, or in the studio with File > Restore Backup as New Workspace"; both commands, except after altered upgrade steps: ". Without
  a backup, midigenesis_ws export DIR --out FILE.mid reads what it can from a temporary copy; the song stays as it is"
- Studio: "The song could not be checked (REASON). Nothing was changed. Close other programs that use it and open it again."; after an
  upgrade: "The song was upgraded, but it could not be checked (REASON). Close other programs that use it and open it again."
- Problem lines: "integrity_check: could not be finished (CODE)" and "foreign_key_check: could not be finished (CODE)"; "song record: the file holds N song records instead of one"; "upgrade steps: the recorded steps do not match format N; the record of earlier upgrades was changed"

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every older format, 4 of 4 runs (two commands, with and without `--json`) exit 0 and name what was not checked.
- **SC-002**: 0 bytes of the song's folder change through these runs.
- **SC-003**: 100% of the damages planted in the parts that are checked (FR-004), in the current and in older formats, exit 5.
- **SC-004**: Each planted fault (listed in quickstart.md) turns its named test red.

## Known limit

The version history and the log of AI exchanges of an older song are checked only after the upgrade, because reading them needs the
current format. Damage that lies only there is therefore not found by `health` or `validate` before the upgrade. The person reads
this limit in the answer itself (acceptance scenario 4 of user story 1), not only here.

This feature changes only what is said. That a writing command refuses a damaged song of an older format, and that `export` reads it through a
temporary copy, is MG-4961 (`specs/4961-mg-4961-damaged-older-not-upgraded`); the two join together. A song whose upgrade steps were altered
and that has no backup can't be exported yet (MG-5032).

## Assumptions

- The older songs of the test are built from the program's own upgrade steps and the rows of a new song, as R291 did; no file
  written by an old program is at hand.
- Reading a song may leave the two journal helper files that any reader may make; they are no part of the song.
- Naming the upgrade itself and its safety copy is MG-5235. Refusing altered upgrade steps before the upgrade is MG-4947, with its
  requirements, tests and plants in `specs/4947-mg-4947-altered-steps-refused-first`. The song library's handling of older songs is
  MG-4946.
