# Feature Specification: A damaged song of an older format is not upgraded by a command

**Feature Branch**: `feat/mg-4909-older-format-not-damaged` (ledger id MG-4961, spec folder `specs/4961-mg-4961-damaged-older-not-upgraded`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4961, the lead's brief of 2026-12-25; research J4909, finding S1.

## Background (facts at dee9f67049)

- A command that writes upgrades an older song first. It looks at the record of earlier upgrades (MG-4947) and checks the safety copy that
  it makes, but not the whole song. A song with a stored object that lost its bytes, or with a broken date, can thus be upgraded.
- The studio makes the whole check before the upgrade and refuses such a song (MG-4947).
- `health` and `validate` tell the person not to change a damaged song, and any other command changes it all the same.
- A command that only reads can't read an older song before its upgrade. A person whose damaged song was upgraded by some command could then
  export from it what was still readable. When the upgrade is refused, that way must not get lost.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Can the person force the upgrade of a damaged song? → A: No. Nothing would make the damage smaller, and the export takes out what is
  readable.
- Q: How much is checked before the upgrade? → A: Everything that `validate` checks in an older song. A shorter check would let through what
  the studio refuses; the cost is stated below.
- Q: Do all commands that read now read older songs? → A: Only `export`. It is the way out of a damaged song; the others say what to do, as
  MG-4911 made them.
- Q: Does an export of a healthy older song upgrade the song? → A: No. It was refused before; now it works on the temporary copy.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A command leaves a damaged older song alone (Priority: P1)

A person runs a command that changes a song. The song has an older format and is damaged. The command refuses, says what is damaged and how
to restore a backup, and leaves the song as it was.

**Why this priority**: an upgrade rewrites the file, and a damaged file should be rewritten by nothing until it is saved.

**Independent Test**: damage an older song in two ways, run three kinds of writing commands, compare the song file.

**Acceptance Scenarios**:

1. **Given** a song of an older format with a damaged stored object or a broken date, **When** any command opens it for writing, **Then** the
   command ends with exit code 5 and `ws.health.corrupt`, names the first three findings, says that the song was neither upgraded nor
   changed, and names `midigenesis_ws restore` and the studio's menu entry.
2. **Given** the same song, **When** the command has ended, **Then** the song file has the same bytes and no safety copy was made.
3. **Given** a healthy song of an older format, **When** a command opens it for writing, **Then** it is upgraded as before, after one safety
   copy.

---

### User Story 2 - What is still readable can be taken out (Priority: P1)

The person has no backup. They export the current version of the damaged song as a MIDI file and get it, because only an old version is
damaged.

**Why this priority**: without this the refusal would take away the last way to the music.

**Independent Test**: damage only the first version of an older song and export the current one.

**Acceptance Scenarios**:

1. **Given** an older song whose first version is damaged, **When** the person exports the current version to `.mid`, `.mgproj` or `.json`,
   **Then** the file holds the same music as from the healthy song, and the song folder is unchanged.
2. **Given** an older song whose wanted version is damaged itself, **When** the person exports it, **Then** the export fails with the damage
   named, and writes no file.
3. **Given** an older song with a destroyed page in an old stored object, or with a link to an object that is gone, **When** the person
   exports the current version, **Then** the file holds the same music as from the healthy song.
4. **Given** an older song, **When** an export of it ends, well or not, **Then** its temporary copy is gone; without a usable temporary
   folder the export fails and no copy is made beside the song.

### Edge Cases

- The program that last wrote the song was killed and its journal (`-wal`) is still there: the refused command changes neither the song file
  nor the journal.
- A stop while the program wrote with a rollback journal (a few milliseconds at the first writing open): no reading open can read the song
  then. A writing command heals it, as today, and makes the check on its writing connection.
- The song file is write-protected: the export still works, because its temporary copy is not.
- A damaged song of the current format: as today, each command checks it before it writes.
- An older song whose upgrade record was changed: refused as in MG-4947, with `ws.schema.pin`; it can't be exported either, as today.
- More than three findings: the first three and the number of the others; `validate` lists them all.
- The check itself fails, for example because the file is busy: the command ends with that error and nothing is upgraded.
- The song is open in another window: a writing command refuses as today; an export of an older song refuses too, because it needs a quiet
  copy.
- Too little room for the temporary copy of an export: the export fails and changes nothing.
- An export to a portable archive (`.mgarchive`) opens the song for writing and refuses a damaged older one like the other writing commands.
- Damage that stops a check before its end counts as a finding (MG-4909), so such a song is refused as damaged.
- An opened older song in the tool server with write rights: refused in the same way.
- `info`, `history` and the other commands that only read refuse an older song, as today. Only `export` changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the safety copy and the first upgrade step, every command that opens an older song for writing MUST make the whole check
  that `validate` makes for an older song, and MUST refuse the song when it finds anything.
- **FR-002**: The refusal MUST leave the bytes of the song file and of its journal (`-wal`) unchanged and MUST NOT make a safety copy.
  One exception: a rollback journal that a stopped program left is rolled back first (Edge Cases); the song file then holds its last whole
  state, and nothing else changes.
- **FR-003**: The refusal MUST name the code, up to three findings, the number of further ones, the format, both ways to restore a backup and
  the export.
- **FR-004**: `export` to `.mid`, `.mgproj` and `.json` MUST read an older song through a temporary copy that is upgraded instead of the song,
  also when the song is damaged, and MUST NOT change the song folder. No safety copy of the temporary copy is made. The copy MUST lie in the person's temporary folder, never in the song's own, and MUST be removed afterwards, also when the
  export fails.
- **FR-005**: An export of a version that is damaged itself MUST fail and write no file.
- **FR-006**: The command line guide MUST describe the refusal and the export. Accepted when its section on `health` and `validate` does.

### Key Entities

- **Finding**: one damaged place, in the words of `validate`.

## Cost of the check

The check reads the whole song once. It runs only once in the life of a song per format, at its upgrade; a refused song is checked at
each try.

Measured on 2026-12-25 on the owner's machine with `midigenesis_ws health` of the build c3c9a59fe9, which makes the same two passes (file
structure and the fingerprint of every stored object) on songs of the current format, filled with stored objects of 0.5 MB; four runs each,
other builds were running:

| Song file | Whole command |
|---|---|
| under 1 MB | 0.04 to 0.06 s |
| 20 MB | 0.29 to 0.41 s |
| 200 MB | 2.0 to 2.5 s |
| 1,001 MB | 9.2 to 10.6 s |

So about 0.01 s for each megabyte. The check of an older format also reads the dates and links of all records; that part was not measured by
itself.

## New wording (defaults, for the owner's list)

- "the song file is damaged (FINDINGS) and has an older format (N), so it was neither upgraded nor changed. Keep it as it is and restore a
  backup into a new workspace: midigenesis_ws restore BACKUP_FOLDER --into NEWDIR, or in the studio File > Restore Backup as New Workspace.
  Without a backup, midigenesis_ws export DIR --out FILE.mid can still take out what is readable"
- "; and N more, which midigenesis_ws validate lists"
- Studio, added to the refusal: "Without a backup, midigenesis_ws export can take out what is readable."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the oldest and the newest older format, 0 bytes of the damaged songs change through three kinds of writing commands, and 0
  safety copies are made.
- **SC-002**: The export of the undamaged current version gives the same score fingerprint as the healthy song in 100% of the tested formats.
- **SC-003**: The check adds no more than 15 s to the first writing command on a song of 1 GB on the owner's machine.
- **SC-004**: Each planted fault of quickstart.md turns its named test red.

## Assumptions

- The check finds what `validate` finds in an older song; its known gaps (the history and the AI exchange log) stay as MG-4909 names them.
- The lock file that a refused command leaves in the folder, as today, is no part of the song.
- SC-003 is checked by hand, not by a test in the gate.
- An export that is killed leaves its copy, a whole copy of the song, in the person's temporary folder, in a folder whose name begins with
  `mg-studio-dry-`, as the studio command's dry run does. This program doesn't remove it later; the person or the system's own clean-up of
  the temporary folder does.
