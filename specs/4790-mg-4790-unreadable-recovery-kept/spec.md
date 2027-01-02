# Feature Specification: A recovery file the studio cannot read is kept and named

**Feature Branch**: `feat/mg-4790-unreadable-files-kept-2` (id MG-4790, spec folder `specs/4790-mg-4790-unreadable-recovery-kept`)

**Created**: 2026-12-25 (rewritten 2026-12-26 on top of MG-4877)

**Status**: Draft

**Input**: MG-4790: "A recovery file the studio cannot read is named to the person, set aside under another name and never
deleted; a new recovery file is started." Source: reading report SWEEP-K, finding K-1 (lost work).

## State on main (2026-12-31)

MG-4496 (rulings 510 and 511) and MG-4877 reached main first and deliver this feature in another form. Their code, names and sentences stay; none
of the code written for this feature on its old branch is taken over. What is brought is one test for the outcome that no test on main
showed: the bytes after a save and a normal close, for each kind of file.

| Requirement | On main | Test |
|---|---|---|
| FR-001 named at the start with its path and the reason | status line, `MainWindow::checkRecovery` (src/gui/mainwindow.cpp) | test_recovery_journal_kept: unreadableJournalIsSaidAndMovedAside, besideFileOfferedAtALaterStart, heldGoodSongIsKeptAndOfferedLater |
| FR-002 another name beside it, the bytes unchanged, never over a file | a damaged file becomes `recovery.unreadable-<time>.mgj` (`setAsideUnreadableJournal`, src/gui/document.cpp). A file of a newer version keeps its name, and the window writes in another file | the same, and unreadableFileSurvivesSaveAndClose |
| FR-003 never written into, replaced or deleted | the window's own file is another one in every case | unreadableFileSurvivesSaveAndClose (this feature) |
| FR-004 a file that can't be opened now keeps its name and is offered later | `lookAtRecovery`: every `io.*` fault is "can't be opened now" | heldGoodSongIsKeptAndOfferedLater |
| FR-005 only while no other window can use it | the start looks only at its own file and at files that no running window has marked (MG-4877) | twoProgramsKilled, besideFileOfferedAtALaterStart |
| FR-006 what it is called now, or that it couldn't be renamed | the sentences of `checkRecovery` | unreadableJournalIsSaidAndMovedAside, damagedHeldFileCantBeMoved |
| FR-007 readable files as in MG-4877 | unchanged | test_mg4877_window_journals |

Differences that remain, none of them a loss: the texts T1 to T8 below are not used (a status line instead of a message box, and no way back is
spelled out for a newer version's file, which keeps its name so that the newer version finds it); an unreadable file beside the usual one
(`recovery-2.mgj`) is named without its reason and isn't renamed, so each start names it again; the file isn't looked at a second time while it is held.

## Background
- The studio writes unsaved work of a classic song (a song that is one project file, not a song folder) into a recovery file and
  offers it at the next start.
- At 9c3edf840f a file that couldn't be read counted as "no recovery file". Nobody was told, the window wrote into the same file, and
  Save or a normal close deleted it (`src/gui/document.cpp:896-920`). The unsaved song was gone.
- MG-4877, on which this feature stands, gives each window a file of its own. It leaves every file that isn't empty alone, reads files
  up to 256 MB, and names an unreadable file at every start, with the reader's technical reason.
- What is left: the same message comes at each start until the person moves the file by hand, it doesn't say in plain words what is
  wrong or how to get the song back, and the file holds one of the 99 names that windows use.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: Is the person told in a dialog or in the status line? → A: At the start in a message box, because the status line is easily missed and unsaved work is at stake.
- Q: Is a folder with the name of a recovery file set aside? → A: No. It is no recovery file; autosave fails there and says so, as today.
- Q: May the set-aside files be offered again later? → A: Not by themselves. The person gives the file its old name again; the next start looks at it like at any other.

### Session 2026-12-26, after the outside judge and on top of MG-4877

- Q: Is a file set aside when it only can't be opened at the moment, for example because another program uses it? → A: No. It may hold a good song. It is named, keeps its name, and is offered as soon as it can be read.
- Q: Which files are looked at? → A: Every recovery file that no running window uses, also `recovery-2.mgj` to `recovery-99.mgj`. All of them are named in one message.
- Q: What happens to a file that turns up while the window is open? → A: Nothing. The window writes into its own file only, so the file is safe; the next start names it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unsaved work from a newer version survives an older one (Priority: P1)

A newer MidiGenesis ended early with unsaved work. The person then starts an older one. It says that there is a recovery file it
can't read, why, what the file is called now, and how to get the song back. The person works, saves and closes; the file is still
there, unchanged.

**Why this priority**: the unsaved song was deleted without a word.

**Independent Test**: put a recovery file whose newest record has a newer song version in a fresh folder, start the window, edit,
autosave, save and close; compare the file's bytes.

**Acceptance Scenarios**:

1. **Given** a recovery file whose newest record is of a newer song version, **When** the studio starts, **Then** one message gives the
   reason, the full path, the new name and the way back, and the file lies under that name in the same folder with the same bytes.
2. **Given** scenario 1, **When** the person edits, the window autosaves, and the program is killed, **Then** the next start
   offers the new work, says nothing about the set-aside file, and that file still has its bytes.
3. **Given** scenario 1, **When** the person saves or closes normally, **Then** only this window's own recovery file is deleted.
4. **Given** the set-aside file has its old name again, **When** a version that can read it starts, **Then** the song is offered.

### User Story 2 - A damaged or too large recovery file is not thrown away (Priority: P1)

**Why this priority**: the same loss, through ordinary damage.

**Independent Test**: a file with only a cut-off record; a file with no whole record in its last 256 MB; each in a fresh folder.

**Acceptance Scenarios**:

1. **Given** a recovery file without one whole record, **When** the studio starts, **Then** it is named, set aside and kept.
2. **Given** a recovery file with a whole record followed by a cut-off one, **When** the studio starts, **Then** the whole record is
   offered as today.
3. **Given** two recovery files, one of them readable, **When** the studio starts, **Then** one is offered and the other is named and set
   aside.

### User Story 3 - A file that can't be opened or renamed now (Priority: P2)

**Why this priority**: a good song must not disappear from the offers because another program looked at the file for a moment.

**Independent Test**: keep a readable recovery file open in another program, start and close the window, release it, start again.

**Acceptance Scenarios**:

1. **Given** a readable recovery file that can't be opened, **When** the studio starts, **Then** it is named with "can't be opened now" and
   keeps its name and bytes, and this window saves in another file.
2. **Given** scenario 1 and the file can be opened again, **When** the studio starts the next time, **Then** the song is offered.
3. **Given** an unreadable file that can't be renamed, **When** the studio starts, **Then** the message says so, the file stays unchanged, and
   it is named again at the next start.
4. **Given** two windows that start together, **When** one renames the file, **Then** no second file is set aside, and neither window's own
   new file is renamed.

### Edge Cases

- No recovery file, or one of 0 bytes: no message (as today).
- A window that is started with a song folder looks for no recovery files (as today).
- The file changed between the look and the renaming: it is looked at again while it is held. If it can be read by then, is empty or
  gone, it isn't renamed.
- A set-aside name that is taken is never replaced; the next free number is used.
- The person confirmed Discard for a recovery file that was offered: it is deleted as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At the start, the studio MUST name every recovery file that can't be read, with its full path and one of four reasons: a newer
  version wrote it, it is too large, it is damaged, it can't be opened now. Plant J1: name none → `keptThroughWorkSaveAndClose` red.
- **FR-002** (changed 2026-12-31 to MG-4496's rulings): A damaged file MUST be renamed in its own folder to a free name, with its bytes
  unchanged and no file replaced. A file of a newer version MUST keep its name, and the window MUST write in another file.
- **FR-003**: The studio MUST NOT write into, replace or delete a recovery file that it can't read, or a set-aside file. Plant J7: delete
  it → `keptThroughWorkSaveAndClose` red.
- **FR-004**: A file that can't be opened now MUST keep its name, and its song MUST be offered as soon as it can be read. Plant J4: rename
  it too → `aFileInUseKeepsItsName` red.
- **FR-005**: The renaming MUST happen only while no other window can use the file, and only when a second look, taken while it is held,
  still can't read it. Plant J5: rename a held file; plant J6: rename one that can be read → `core.recovery_journals` red.
- **FR-006** (changed 2026-12-31): The message MUST say what the file is called now, or that it couldn't be renamed or is kept where it is.
- **FR-007**: Recovery files that can be read MUST be handled as in MG-4877: the same question, answers, names and bytes.

FR-002 replaces one word of MG-4877's FR-014 ("not rename"), as MG-4877's clarification says.

### Key Entities

- **Recovery file**: `recovery.mgj`, or `recovery-2.mgj` to `recovery-99.mgj`, in the studio's data folder; whole-song records, newest last.
- **Set-aside file**: `recovery-unreadable-N.mgj` beside it; never written, offered or deleted by the studio.

## Owner texts (not in the product; MG-4496's sentences are used)

- T1 (title, from MG-4877): "Recovery file can't be read"
- T2: "MidiGenesis found recovery files that it can't read. They may hold unsaved work. Nothing was deleted."
- T3, for each file: "<path>: <reason>." Reasons: "a newer version of MidiGenesis wrote it", "it is larger than this version can read",
  "it is damaged", "it can't be opened now".
- T4: "The file is now called <name>." or "It could not be renamed, so it is named again at the next start."
- T5, newer version: "To get the song back, close MidiGenesis, rename the file to <old name> again and start the newer version." When it was
  not renamed: "To get the song back, close MidiGenesis and start the newer version."
- T6, damaged or too large: "Parts of the song may still be in it. Delete it only if you don't need them."
- T7, can't be opened: "Close other programs that may be using it and start MidiGenesis again; if it can be read then, the song is offered."
- T8 (last line): "This window saves its recovery copies in another file."

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all unreadable cases (newer version, damaged, too large, can't be opened) the original bytes exist after start, edit,
  autosave, save and close: 0 files lost.
- **SC-002**: In each of those cases the person sees one message with the reason and the path; a set-aside file is named exactly once.
- **SC-003**: After a kill, the next start offers the work that this window had autosaved, also beside an unreadable file.
- **SC-004**: A readable file that couldn't be opened at one start is offered at the next one.
- **SC-005**: The recovery tests from before pass unchanged, except the one of MG-4877 that expected the old name.

## Assumptions

- MG-4877 is joined first. It owns one file per window, the reading limit, the size of the file and a restored file that can't be written.
- An older MidiGenesis that is already installed keeps its behaviour; it can still delete `recovery.mgj`. That is one reason to rename.
- Named limit: a newer version's record with a readable record behind it isn't noticed. Since MG-4877, a window writes only in a file that was
  empty or that it restored, so only older installed versions can make such a file.
- Named limit: a set-aside file is never cleaned up by the studio; the person deletes it.
- Nothing is sent and no provider is contacted. Tests use files in their own fresh temporary folder only.
