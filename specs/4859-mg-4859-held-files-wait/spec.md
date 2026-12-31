# Feature Specification: A file that another program holds is waited for, not called damaged

**Feature Branch**: `feat/mg-4856-opening-is-safe` (ledger id MG-4859, spec folder `specs/4859-mg-4859-held-files-wait`)

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4859, the lead's brief of 2026-12-25; research SWEEP-Z, findings Z-3 and Z-5.

## State on main (2026-12-31)

- The feature was written on 2026-12-26 and never joined. Since then MG-5245 gave main one shared wait for a held file (saves, reads, and the folder
  renames of backup, restore, package export and the copy before an upgrade). MG-4909 stopped calling a song damaged that can't be read.
- This spec is fitted to that. It uses MG-5245's wait and adds no second one. What was still missing: opening a song didn't wait, the answer didn't
  name the other program, a file that is only online had no answer of its own, and four writers were left out (production, album and audiovisual
  export, removal of an old backup).
- **Left out**, because MG-5245 and the lead's ruling 463 settled it differently: a wait of 5 s on the window's thread during which the window handles
  events. Saves wait 2.5 s, on the window's thread 0.25 s; what a person started there waits up to 1 s. So the window never works on during a save, and
  the rules for a song that changes during its save and for bookings during a wait aren't needed. Their two texts are dropped.

## Background (facts before this feature)

- Virus scanners and synchronising programs (OneDrive, Dropbox) open a file for a moment, often right after it was written. Windows then refuses to
  read, replace or rename it.
- A song file that stayed held was answered with "could not be checked (ws.store.permission ...)" and the advice to close other programs. The engine
  tries for about 1.4 s; a scanner often needs longer.
- A file of a synchronised folder can be only online. Without internet the person read about a fault of the drive.
- The production export had a wait of its own (about 6 s, also on the window's thread). The album and the audiovisual export and the removal of an old
  backup tried once.
- When a project or MIDI file couldn't be saved because another program held it, the text left the reason out in two cases (`.bak` copy, MIDI file).

## Clarifications

### Session 2026-12-26

Autonomous run: each question is answered with a documented default (reversible).

- Q: What does the studio do when the song file is still held after the wait? → A: It doesn't open the song, says who may hold it, and changes
  nothing. A read-only view isn't offered, because the file can't be read either.
- Q: Does the program wait for a file that is only online? → A: No. Waiting doesn't bring the internet back; it says so at once.

### Session 2026-12-31 (fitted to MG-5245)

- Q: How long is the wait? → A: For opening a song and for an export 5 s, on the window's thread 1 s (ruling 463). Every other save keeps MG-5245's limits.
  The studio checks a song beside the window's thread, so opening waits 5 s there too and the window goes on painting.
- Q: Another program lets others read the song but not write it. Is that held? → A: Yes for whoever wants to write. Looking at the song works.
- Q: Does this change the answer of MG-4909 for a song that is busy in another window or can't be read for another reason? → A: No.
- Q: Which limit counts for the acceptance sentence "saves and renames wait up to about 5 s through one helper"? → A: One helper: yes, MG-5245's. Up to
  about 5 s: openings and exports; saves have 2.5 s and 0.25 s by the lead's ruling for MG-5245. The lead decides whether the sentence is reworded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A held song is named as held (Priority: P1)

A person opens a song while the virus scanner reads its file. The song opens a moment later. If the file stays held, the studio says that
another program is using it. It doesn't speak of damage and offers no backup.

**Why this priority**: an answer that speaks of a check that failed could make a person go back to an older backup of a healthy song.

**Independent Test**: hold a song file for 3 s and for longer than the wait, in the studio and for the commands.

**Acceptance Scenarios**:

1. **Given** a song file that another program holds for 3 s, **When** the person opens the song, or runs `midigenesis_ws validate`, `health`, `info`,
   `studio info` or a command that writes, **Then** it works as without the other program.
2. **Given** a song file that stays held, **When** the person opens the song in the studio, **Then** the song isn't opened, the studio says
   "Another program (often a virus scanner or OneDrive) is using the song file. Nothing was changed. Try again in a moment.", no text of the
   window says "damaged" or names a backup, and the file is unchanged. A later try in the same window opens it.
3. **Given** the same, **When** one of the commands runs, **Then** it ends with exit code 7 and `ws.open.held` with that text.
4. **Given** a song file that others may read but not write, **When** a command only looks at it, **Then** it works; **When** a command writes, **Then**
   scenario 3 holds.
5. **Given** a song file that is only online and can't be fetched, **When** it is opened, **Then** the answer is "This song file is only online.
   Connect to the internet and try again. Nothing was changed." without waiting; the commands end with exit code 3.

---

### User Story 2 - Exports get through, and a refused save says why (Priority: P2)

A person exports while a scanner still reads a file that was just written. The export waits and succeeds. A save that is refused says that another
program has the file open.

**Why this priority**: MG-5245 covers most saves; this closes the gaps.

**Independent Test**: hold a file of each kind of export for some seconds, and the target of a save for longer than its limit.

**Acceptance Scenarios**:

1. **Given** a file in the unfinished folder that another program holds for 3 s, **When** the person exports production MIDI or audiovisual files,
   **Then** the export succeeds.
2. **Given** a file in the old export folder that is held for 1.5 s, **When** the person runs `album export --overwrite`, **Then** it succeeds.
3. **Given** a file that stays held, **When** an export runs on the window's thread, **Then** it ends after about 1 s and names the held file.
4. **Given** a project file that nobody else may read for 1.5 s, **When** it is saved with its `.bak` copy, **Then** the save succeeds.
5. **Given** a project or MIDI file that stays held, **When** it is saved, **Then** the text says "another program has it open", and the old file has the
   same bytes.
6. **Given** a project file that stays held, **When** the person saves in the window, **Then** the window says so after about a quarter of a second, the
   changes are still in the song and still count as unsaved, and a later save stores them.

### Edge Cases

- The song is busy in another session of this program: the texts and codes of MG-4909 stay.
- A song file that is really damaged: named as damaged at once, without a wait.
- The file is held while the studio checks a song that it has just upgraded: the text says that the song was upgraded but couldn't be checked.
- The file is held between the check and the opening: the opening waits up to 1 s more and then answers as in scenario 2 of story 1.
- The journal beside the song file is held: the same answer as for the song file.
- The name of a new folder is taken: refused at once; nothing is replaced.
- An old backup that is held longer than the limit: it stays and is listed again, as before.
- Linux and macOS: another program can't keep a file for itself there, and an online-only file isn't recognised.
- The song's folder of an import gets its name through a way that is tried once; that way belongs to MG-4747.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening a song, in the studio and by the commands and the tool server, MUST try again for up to 5 s while another program holds the
  song file, and on the window's thread for up to 1 s.
- **FR-002**: A song file that is held or only online MUST NOT be called damaged, and no answer about it MAY offer a backup. The answer MUST name
  the cause and say that nothing was changed, unless the program itself has just upgraded the song.
- **FR-003**: A file that is only online MUST be answered at once.
- **FR-004**: The folder renames of the production, album and audiovisual export and of the removal of an old backup MUST go through MG-5245's shared
  wait; the exports wait up to 5 s, on the window's thread up to 1 s. The `.bak` copy of a save MUST wait within the limits of its save.
- **FR-005**: A refused save MUST leave the old file's bytes unchanged. When another program holds the file, the text of a project save, its `.bak` copy
  and a MIDI save MUST say so. In the window the changes MUST stay in the song and count as unsaved, so that the person can save again.
- **FR-006**: The window MUST go on painting while the studio waits for a song file that it checks.
- **FR-007**: No other wait of MG-5245 MAY become longer; the bookings of paid work keep theirs.
- **FR-008**: The command line guide MUST name the two refusals with their exit codes.

### Key Entities

- **Held file**: a file that another program keeps for itself at this moment.
- **Only online**: a placeholder of a synchronised folder whose content can't be fetched now.

## New wording (defaults, for the owner's list)

- `ws.open.held`: "Another program (often a virus scanner or OneDrive) is using the song file. Nothing was changed. Try again in a moment."
- `ws.open.online_only`: "This song file is only online. Connect to the internet and try again. Nothing was changed."
- No new words for saves and exports: they use MG-5245's "another program has it open" and "another program has NAME open".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a song file held for 3 s, 100% of the tested ways to open it succeed.
- **SC-002**: With a song file held for longer or only online, 0 texts of the window and the commands say "damaged" or offer a backup, and 0
  bytes change.
- **SC-003**: With a file held for 1.5 to 3 s, 100% of the tested exports succeed; with a target that stays held, the old content is unchanged.
- **SC-004**: While the studio waits for a held song, its window handles at least 20 timer events of 20 ms.

## Assumptions

- The tests hold files themselves; no real virus scanner and no real OneDrive folder was tried.
- The system's answers for files that are only online are taken from its documentation and planted in the tests.
- The removal of an old backup uses the same rename as the tested writers and has no test of its own for a hold.
- Conflict copies of synchronised folders are MG-4857; a song file that is missing is MG-4856.
