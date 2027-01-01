# Feature Specification: Kept Claude Code answers are listed after a restart

**Feature Branch**: `feat/mg-4903-kept-replies-list` (on MG-4610)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4903, from the finding AB-2: "Kept Claude Code replies are listed after a restart". The second half of the ledger line (AC-2, a Delete that takes both files)
waits for the owner's answer to MG-4638. It is split off: it needs an ID of its own and is not part of this specification.

## Why

The studio keeps each answer of Claude Code as a file in the person's user account (docs/guides/privacy-security.md, "What is kept"). The tab AI verbs shows an answer only until the next one
comes or the window closes. After that, nothing in the studio names it. The person must know a folder that is named after an internal song id. An answer that was paid for is then as good as lost.

## How it stands on main (2026-12-31)

Main offers unused answers again (MG-5284, MG-5231), but has no list of all kept answers; this feature adds it. New here: the start file of the window New song with AI names the songs stored from it (MG-5354), so their answers say "this song". Deleting an answer is MG-5156. The words wait for the owner.

## Clarifications

### Session 2026-12-25

Nobody could be asked. Each answer is a reversible default.

- Q: Only the open song's answers, or all? → A: all. An answer for a new song belongs to a song that never got a folder, so a list of the open song would miss it.
- Q: Must the person open the list, or does the studio announce answers at the start? → A: the person opens it. The start already has MG-4610's notice for requests whose end is unknown.
- Q: When are two files one entry? → A: only when one record names both. In every other case, also when two files have the same number and no record, each file is an entry of its own, so none is hidden.
- Q: Should an entry say whether the answer was used? → A: only when the record of the call says that it was cancelled. The other record that knows is written later and names the call only by a number that can occur twice.
- Q: Is a command for the command line needed? → A: no. The files are plain text at the place that the guide names.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find an answer again after a restart (Priority: P1)

A person sent a request with Claude Code, got the answer, and closed the studio. The next day they open **Tools > Claude Code replies...**, see the answer in the list and read or copy it.

**Why this priority**: it is the whole purpose; the answer was paid for or counted against the plan.

**Independent Test**: send once with the stand-in, end the studio, start it again, open the list and copy the text.

**Acceptance Scenarios**:

1. **Given** an answer was kept and the studio was started again, **When** the person opens the list, **Then** it names the answer with time, action, model, call number and song, newest first.
2. **Given** the list is open, **When** the person chooses an answer, **Then** its whole text is shown, character for character, with the place of its file, and Copy copies exactly this text.
3. **Given** no song is open, or another song, **When** the list is opened, **Then** the answers of all songs and of requests of no saved song are in it. Those of the open song say "This song".
4. **Given** nothing was kept, **When** the list is opened, **Then** it says so.
5. **Given** the list was opened, read and closed, **When** the files of the studio are compared with before, **Then** none was changed, added or removed, and no request was sent.

### User Story 2 - The list says what each entry is (Priority: P1)

**Why this priority**: a part of an answer that looks like a whole one misleads the person.

**Independent Test**: a folder with one file of each kind.

**Acceptance Scenarios**:

1. **Given** an answer that was cut at a length limit, **Then** its entry says that it was cut off.
2. **Given** an answer that was whole when the person cancelled, **Then** its entry says that it is whole and wasn't used.
3. **Given** a request that failed or was stopped and left only the raw output, **When** it is chosen, **Then** the text that arrived is shown, without the technical frame, thinking, or
   Claude Code's own error messages. **When** there is no such text, **Then** that is said.
4. **Given** both files of one call are there and one record names both, **Then** the call is one entry with the text of the answer file. **Given** two files with the same number from different calls, or without a record, **Then** both are listed.
   **Given** the answer file of a call can't be read, **Then** its raw output is listed as well.
5. **Given** a file whose call has no record, **Then** it is listed with the time of the file and the words that there is no record.
6. **Given** another model answered than the one asked for, or none was reported, **Then** the entry names both: the one that answered, or that none was reported, and the one asked for.
7. **Given** an answer file of a request that ended with any other error, for example an answer of spaces only, **Then** the entry doesn't call it a whole answer.

### User Story 3 - Trouble is named, never hidden (Priority: P2)

**Why this priority**: an empty list that hides a file would send the person away from an answer they paid for.

**Independent Test**: a folder with a broken record line, and a file that disappears while the list is open.

**Acceptance Scenarios**:

1. **Given** a record that can't be read, **Then** all files are still listed, and the window says that some records can't be read.
2. **Given** a folder that can't be read, **Then** the window says that the list may be incomplete, also when the list is empty.
3. **Given** a file that is gone or can't be read when it is chosen, **Then** that is said with its place, no text is shown and Copy is off.

### Edge Cases

- A record that names a file outside its own folder: the name is not followed; only files in the folder of the answers are listed.
- Files with other names in that folder (put there by the person): not listed.
- The person deleted the answer with **Delete the reply** in the tab AI verbs, and the raw output is still there: it is listed, because it is still on the disk. Deleting both is the part that waits.
- Text that is not valid UTF-8: shown with replacement characters; the file stays as it is.
- An answer comes while the list is open: it is there when the list is opened again.
- The raw output can be large (up to 64 MiB): it is read only when it is chosen.
- A song was deleted: its answers stay and are listed, without "This song".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer the list in the Tools menu and in the command palette, in both window layouts, with and without an open song.
- **FR-002**: The list MUST hold every kept answer file and every raw output file that no record names together with a readable answer file, of every song folder of the Claude Code route and of the folder for no saved song, newest first.
- **FR-003**: Each entry MUST name the time in the person's local time, the action, the model that answered (and the one asked for, when the record names another or none), the call number, the song in the words of the table below, and what the entry is.
- **FR-004**: Choosing an entry MUST show the whole text and the file's place; Copy MUST copy exactly the text shown.
- **FR-005**: From raw output the list MUST show only the text that the model wrote as its answer.
- **FR-006**: The list MUST NOT write, move or delete a file, and MUST NOT send anything.
- **FR-007**: Records MUST only add details. A missing, broken or misleading record MUST NOT hide a file or name one outside the folder of the answers.
- **FR-008**: What can't be read MUST be said: records, folders, a chosen file.
- **FR-009**: The list MUST be usable with the keyboard alone, and each part MUST have a name for screen readers.
- **FR-010**: The guide MUST say where the list is, in the section that says what is kept.

### Visible wording (defaults, for the owner)

| Place | Words |
|---|---|
| Menu | &Claude Code replies... (Alt+T, C) |
| Title | Claude Code replies |
| First line | These answers of Claude Code are kept as files on this computer. Nothing is sent from here. |
| Entry | 24 Dec 2026 18:02, Create, claude-opus-5-5, call 3, this song: whole answer |
| Another model | other-model (asked for claude-opus-5-5) / model not reported (asked for claude-opus-5-5) |
| Song | this song / no saved song / another song |
| What it is | whole answer / answer cut off at a limit / whole answer, not used because you cancelled / output of a request that failed or was stopped / answer of a request that ended with an error / answer, no record of the call |
| Place | File: PLACE |
| Text in raw output (after a Cancel it can be the whole answer) | This request failed or was stopped. This is the text that arrived. File: PLACE |
| No text | This request failed or was stopped. Its output holds no text of an answer. File: PLACE |
| Can't be read | This file can't be read: PLACE |
| Empty | No answers of Claude Code are kept on this computer. |
| Records | Some records can't be read. Details of some answers are missing. |
| Folder | A folder can't be read. The list may be incomplete. |
| Buttons | Copy, Close |

The song of the window **New song with AI** has an id of its own, but its start file names each song that was stored from it (MG-5354). Its answers say "this song" in every song that came of it, and "another song" elsewhere.

### Key Entities

- **Kept answer**: a file with the text of one answer, or the raw output of a call that failed or was stopped; with the details of its call record when there is one.

## Success Criteria *(mandatory)*

- **SC-001**: After a restart, a person reaches the text of any kept answer in at most three steps: menu, choose, read.
- **SC-002**: 100 % of the files of a test folder with each kind are listed; 0 files outside it.
- **SC-003**: The contents of the data folder are the same before and after the list was used; 0 requests are sent.
- **SC-004**: For an answer file in valid UTF-8 the copied text is byte for byte the text of the file; in every case it is exactly the text shown.

## Acceptance and planted faults

| Point | Test | Planted fault that turns it red |
|---|---|---|
| US1-1, FR-001, FR-002 | `test_cli_kept_replies` | Only the open song's folder read |
| US1-2, FR-004, SC-004 | `test_cli_kept_replies` | Text shown with its ends trimmed |
| US1-3, FR-003 | `test_cli_kept_replies` | "this song" for every song |
| US1-4 | `test_cli_kept_replies` | Empty sentence left out |
| US1-5, FR-006, SC-003 | `test_cli_kept_replies` | Opening writes a "seen" line |
| US2-1, US2-2 | `core.cli_kept_replies` | Cut-off answer called whole; separately, cancelled answer called whole and used |
| US2-6, FR-003 | `core.cli_kept_replies`, `test_cli_kept_replies` | Only the model asked for read |
| US2-7 | `core.cli_kept_replies` | Every other failure code called whole |
| Menu letter | `test_cli_kept_replies` | "Alt+T, P", the letter of the command palette |
| US2-3, FR-005 | `core.cli_kept_replies` | Claude Code's own error message counted as the answer |
| US2-4 | `core.cli_kept_replies` | Both files of one call listed; separately, files paired by name alone; paired by name when there is no record; raw output hidden by an answer that can't be read |
| US2-5, FR-007 | `core.cli_kept_replies` | Files without a record left out; separately, the place taken from the record |
| US3-1, FR-008 | `core.cli_kept_replies` | Broken record lines not counted |
| US3-2 | `core.cli_kept_replies` | An unreadable folder counted as empty |
| US3-3 | `test_cli_kept_replies` | An unreadable file shown as empty text |
| Order, FR-002 | `core.cli_kept_replies` | Oldest first |

## Overlap

| Feature | Owns |
|---|---|
| MG-4610 | The notice about requests whose end is unknown. An answer file can exist for such a request; it is listed here without a record |
| MG-4727 | The list of what was sent (Private parts). It holds no text |
| MG-4607, MG-4638 | Whether answers are kept as plain files at all. If they stop being kept, this list shows the older files and becomes empty when they are gone |
| MG-4804 | A stream file that is written during a send. A file of a running call would be listed as "output of a request that failed or was stopped"; that feature must leave it out |
| MG-4902 | Earlier AI plans, a separate store |

## Assumptions

- Answers of the song factory are in its run folder and have their own page; they are not listed.
- Answers through the Claude API are not kept as files.
- "Paid" is not stated: the studio doesn't know the bill.
