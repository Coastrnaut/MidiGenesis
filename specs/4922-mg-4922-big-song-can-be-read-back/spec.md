# Feature Specification: What is saved of a very big song can be read again

**Feature Branch**: `feat/mg-4922-big-song-archive`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4922: "An archive of a very big song works or says its limit", narrowed by the lead to what MG-4921 does not solve: the stored version itself.

## Background

A song folder accepts a version of up to 64 MiB. The same program stops reading at 10 million single values. A note is stored as 8 or 9 values and a controller point (a pedal, a
volume curve, a pitch bend) as 4, each in a list of its own, which counts as one more. So from about 1.1 million notes, or 2 million controller points, a version still fits into
64 MiB and is saved without a word, but it cannot be read any more:

1. the song folder does not open at its newest version;
2. its archive is not made, and the check of an archive that holds such a version fails;
3. the project file, which is also the recovery copy that the studio offers when a save fails, is written without a check, and is refused on reading above 12 million values or 256 MiB;
4. the recovery journal of a song without a folder is refused above 10 million values or 64 MiB for one state, and above 256 MiB for the whole journal, although every autosave
   adds a state to it.

Above 64 MiB the save is refused, and the person reads "blob exceeds 64 MiB".

## Clarifications

### Session 2026-12-25

Nobody could answer; the recommended option was taken each time. Each can be changed later.

- Q: Should the reader accept everything that fits into 64 MiB, or should the save refuse a version with more than 10 million values? → A: The reader accepts it. That also opens the songs that are already saved and unreadable, and no person loses a song size that works for saving today.
- Q: What happens with a project file above 256 MiB? → A: It is refused before anything is written, with its size and the limit. A file that the program cannot read is no copy.
- Q: What happens with a recovery journal above 256 MiB? → A: Its last 256 MiB are read. The last whole state is what a person needs, and it is at the end.
- Q: May reading an archive from somebody else need more memory than today? → A: Yes, up to about three times as much for a version of the same size; the 64 MiB still limit it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song that was saved opens again (Priority: P1)

A person imports a long recording with dense controller curves, or puts many songs into one, and saves it in a song folder. The next day the person opens it.

**Why this priority**: today the save succeeds and the work is unreadable afterwards.

**Independent Test**: save a version with more than 10 million values and less than 64 MiB; open the folder, export its archive, check the archive and import it; compare the notes and controller points.

**Acceptance Scenarios**:

1. **Given** a version that the song folder accepted, **When** the folder is opened, **Then** the version is shown with every note and controller point.
2. **Given** the same song, **When** it is exported as an archive, checked and imported, **Then** each step succeeds and the imported song is the same.
3. **Given** a song folder that an earlier version of the program saved and could not open, **When** it is opened now, **Then** it opens.

### User Story 2 - A recovery copy can be used (Priority: P1)

A save fails. The studio offers a recovery copy, and the person closes the program trusting it.

**Why this priority**: the copy is the only place where the work is then.

**Independent Test**: write a project file of a song that is too large for a song folder, and read it back; do the same with the recovery journal, also after so many autosaves that it is larger than 256 MiB.

**Acceptance Scenarios**:

1. **Given** a song too large for a song folder, **When** the recovery copy is written, **Then** the program opens this copy with every note and controller point.
2. **Given** a song whose project file would be larger than 256 MiB, **When** it is written, **Then** the program refuses, names the size and the limit, writes nothing, and an earlier file with that name is unchanged.
3. **Given** a recovery journal that has grown above 256 MiB, **When** the studio starts again after a crash, **Then** it offers the last whole state.

### User Story 3 - The limit is said in words (Priority: P2)

A person's song grows above 64 MiB.

**Why this priority**: nothing is lost today, but the person cannot tell what to do.

**Independent Test**: save a version larger than 64 MiB on each kind of store and read the message.

**Acceptance Scenarios**:

1. **Given** a version larger than 64 MiB, **When** it is saved, **Then** the message says how large the version is, that a song folder holds at most 64 MiB for each version, and that the version was not saved.
2. **Given** the same edit in the studio, **When** the save is refused, **Then** the edit stays in the window and the recovery copy is offered, as today.

### Edge Cases

- A version of exactly 64 MiB is saved and can be read; one byte more is refused.
- A version holds almost only the smallest values: it can still be read, because the reader's limit follows from the size, not from a number of notes.
- An archive from somebody else holds a version of 64 MiB that consists of the smallest values: reading it needs up to three times as much memory as before. It is still limited by the 64 MiB.
- A journal's last state is damaged: the state before it is offered, as today, when it lies in the last 256 MiB of the journal.
- One state alone is larger than 256 MiB: the journal does not take it, and the autosave says so.
- An edit that could not be saved is kept in a file beside the song. It follows the rule of the project file: at most 256 MiB, and what is written can be read.
- A project file of an earlier version of the program that was refused for its number of values opens now.
- The plan of a song and its musical wishes are stored beside the version, with the same 64 MiB each; they follow the same rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every version, plan and list of wishes that a song folder accepts MUST be readable by the same program. No number of notes, controller points or values may make a
  stored version unreadable.
- **FR-002**: FR-001 MUST hold on every route that reads a stored version: opening, comparing, undo, private marks, archive export, archive check and import.
- **FR-003**: A project file MUST be readable whenever it is not larger than 256 MiB and was written by this program from a song.
- **FR-004**: A project file larger than 256 MiB MUST be refused before anything is written. The message MUST name the size and the limit, and an earlier file MUST stay unchanged. This holds for
  every route that writes a project file, a recovery copy or a kept edit.
- **FR-005**: The recovery journal MUST give back the last whole state for a journal of any size, when this state lies in its last 256 MiB. A state larger than that MUST be refused at the autosave.
- **FR-006**: A version, plan or list of wishes above 64 MiB MUST be refused with its size and the limit in words. The diagnostic code stays the same.
- **FR-007**: A refused save MUST leave the song folder unchanged and the edit in the window, as today.
- **FR-008**: Files and stored versions that could be read before MUST be read with the same result, and everything written MUST have the same bytes as before.

### Key Entities

- **Version**: one stored state of a song, at most 64 MiB.
- **Value**: a number, a word or a list in the stored text of a song; one note is 9 or 10 values with its own list, a controller point 5.
- **Project file**: a song in one file (`.mgproj`), at most 256 MiB; also the form of a recovery copy.
- **Recovery journal**: the states that the autosave of a song without a folder adds to one file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A song with 2,100,000 controller points is saved, opened, exported, checked and imported, and all points are the same afterwards.
- **SC-002**: 100% of the project files, recovery copies and journal states that the program writes can be read by it.
- **SC-003**: After each refusal every file has the same bytes as before.
- **SC-004**: With the code of today planted, the tests of this feature fail; all earlier tests pass without a change.

## Assumptions

- 64 MiB for a version and 256 MiB for a project file stay. Raising them needs a change of the stored format.
- The readable copies in an archive are MG-4921: a copy above 16 MiB is left out and named.
- How long a very big song takes is MG-4924 and MG-4925.
- A song file of a very big song in the plain score form (`midigenesis_ws candidate export`) keeps its limit of 64 MiB on reading; it follows the version's limit.
