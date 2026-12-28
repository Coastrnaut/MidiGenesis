# Feature Specification: No song is lost from the catalogue when deliveries overlap or stop

**Feature Branch**: `feat/mg-4774-4777-shared-logs`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4777, from research sweep H, finding H5. Confirmed by reading the delivery code.

## Overview

When the song factory delivers a song, it does four things. It writes the song's files into a folder of the album. It adds the song's print (the fingerprint that later likeness checks compare with) to the print store. It adds one row to the catalogue index. It notes "delivered" in the song's own record. All deliveries of a run share the print store and the index.

Two things go wrong today:

1. A delivery reads the index and the print store at its start and saves both at its end. When two deliveries overlap, the later save removes what the other one added.
2. When a delivery stops after the album files are written, the print, the row and the note are missing. Delivering the song again answers "unchanged" and adds nothing.

A song without a print isn't seen by later likeness checks. A song without a row isn't in the catalogue.

## Clarifications

### Session 2026-12-25

The build agent took the recommended answer for each question, as a default that can be changed.

- Q: Does the answer change from "unchanged" when something was put back? → A: No. Scripts read this word. What was put back is named beside it.
- Q: What happens when the store holds a different print under the number while the song is already delivered? → A: The store is left alone; the row and the note are still put back.
- Q: Does this feature finish an album folder whose own files are incomplete? → A: A first version, no: such a folder is refused, as today. A later version, yes: the folder is ours, so the next delivery finishes it (FR-011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Deliveries that overlap keep every song (Priority: P1)

A person, or a script, delivers several songs of one run at the same time.

**Why this priority**: the loss is silent, and nobody looks for it.

**Independent Test**: deliver four songs at the same moment into one index and one print store, and count the rows and prints.

**Acceptance Scenarios**:

1. **Given** four finished songs, **When** four deliveries run at the same time, **Then** the index holds four new rows and the print store four new prints.
2. **Given** an index with older rows, **When** a song is delivered, **Then** all older bytes stay as they were, before the new row.
3. **Given** another delivery uses the index or the print store for longer than 10 seconds, **When** a song is delivered, **Then** the delivery ends with an error that asks the person to deliver the song again.

---

### User Story 2 - Delivering again finishes a delivery that stopped (Priority: P1)

The computer stopped in the middle of a delivery. The person delivers the same song again.

**Why this priority**: today the answer "unchanged" hides the loss for good.

**Independent Test**: take a delivered song whose print, row and note are missing and deliver it again.

**Acceptance Scenarios**:

1. **Given** the album files and the delivery record are there but print, row and note are missing, **When** the song is delivered again, **Then** all three are put back, the album files stay as they are, and the answer names what was put back.
2. **Given** only the row is missing, **When** the song is delivered again, **Then** only the row is added.
3. **Given** nothing is missing, **When** the song is delivered again, **Then** nothing is written and the answer is "unchanged", as today.
4. **Given** version 2 whose MIDI file is there but whose delivery record isn't, **When** the song is delivered again, **Then** the missing files, print, row and note are written, the answer is "delivered", and the MIDI file stays as it is.
5. **Given** the index or the print store can't be read, **When** the song is delivered again, **Then** the answer is an error and not "unchanged".

### Edge Cases

- Two albums where one name is the end of the other, such as `best-album` and `album`: each gets its own row.
- The note is put back when the row or print was already there: the note says that they are there.
- The print store holds a different print under the song's number while the song's files are already in the album: the store is left alone, since a later version may have written it. The row and the note are still put back.
- The first delivery had no index or no print store and the second names one: the row or print is added, since it is missing there.
- A person removed a row on purpose: delivering that song again adds it back.
- A later attempt of the song gives the same MIDI as an earlier delivery: print and row are checked; the note isn't written, since that attempt was not delivered itself.
- The delivery stops before its delivery record is written: the folder counts as foreign and is refused, as today. The person moves it away and delivers again.
- The delivery stops between the files of a second or later version: the next delivery finishes it. A file that is there with other bytes ends it with an error; nothing is replaced.
- A delivery record in the folder can't be read: nothing is finished on a guess; the answer is as today.
- The same song is delivered with another index root, or with other upper and lower case letters in the path: a second row is added, since the path is another text.
- Two repeats at the same moment: both can write the note, so it can stand twice. Row and print stand once.
- The lock of a store can't be made: an error that says so, not that another delivery uses it.
- An older version of the program delivers at the same time: it doesn't know the lock, so an entry can still be lost. Delivering that song again puts it back.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading, checking and saving the index MUST be one step under a lock that all deliveries into this index share. The same MUST hold for the print store, with its own lock.
- **FR-002**: A delivery MUST NOT hold both locks at once.
- **FR-003**: A delivery MUST keep all entries that others added since it started.
- **FR-004**: The index and the print store MUST still be checked before anything is written into the album, with the same refusals as today.
- **FR-005**: When a song is delivered again and its MIDI is already in the album folder, the delivery MUST add its print and its row where they are missing, and the "delivered" note when this attempt was delivered and has none. A row is there only when the path column holds exactly this path; a longer path that ends the same way is another file.
- **FR-011**: When the MIDI file of a second or later version is in the folder but no delivery record names it, delivering again MUST finish that same version: write the files that are missing, keep those with the right bytes, and answer "delivered".
- **FR-006**: In every other case the answer MUST stay "unchanged" and MUST name each thing that was put back. When nothing was missing, the answer MUST stay as it is today.
- **FR-007**: An index or a print store that can't be read or looked at, or stays in use for more than 10 seconds, MUST give an error, also when the song is delivered again. It MUST NOT be taken as empty. An index, a print store or an album MUST stay unchanged when the first of them is in use.
- **FR-008**: Files in the album MUST NOT be changed or replaced by delivering again.
- **FR-009**: A row or print that is put back MUST have the same bytes as one from a delivery that ran to its end with the same options.
- **FR-010**: The formats of the index, the print store, the delivery record and the note MUST stay as they are.

### Key Entities

- **Index**: the catalogue's table with one row per delivered MIDI file.
- **Print store**: the fingerprint of each song under its number.
- **Delivery record**: the list of files of one delivery, in the album folder.
- **Delivered note**: the entry in the song's own record that says where it was delivered.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Four deliveries at the same time give four rows and four prints.
- **SC-002**: After a delivery that stopped behind its delivery record, one more delivery gives an index and a print store with the same bytes as a delivery that wasn't stopped.
- **SC-003**: A further delivery with the same options changes 0 bytes in the index and the print store.
- **SC-005**: While another program holds a store, a delivery ends with an error after 10 seconds and 0 bytes change in the index and the album, in every tested case.
- **SC-004**: The existing delivery test passes without a change to its expectations.

## Assumptions

- This changes one line of MG-3658: "Same MIDI again: nothing written" now means nothing in the album. MG-3658 is finished; its folder isn't edited.
- "At the same time" means programs of one person on one computer.
- The lock names come from MG-4774.
- Finishing the album folder of a delivery that stopped between its own files is not part of this feature.
- No model, connection or cost is involved.
