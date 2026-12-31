# Feature Specification: What is saved of a very big song can be read again

**Feature Branch**: `feat/mg-4922-big-song-archive`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4922: "An archive of a very big song works or says its limit", narrowed by the lead to what MG-4921 does not solve: the stored version itself.

## Background

A song folder accepts a version of up to 64 MiB and up to 2,000,000 events (a note counts as 2, a controller point as 1). The same program stops reading at 10 million single values. An event
is stored as up to 5 values, so a version at the event limit has 10 million values for its events alone, and the rest of the song comes on top. What is written and what can be read
do not fit together in these places:

1. the recovery journal of a song without a folder gets the whole song at every autosave, and above 256 MiB nothing of it can be read any more. A song of 4 MiB (about 100,000 notes)
   reaches this after 64 autosaves without a save by the person, a song of 40 MiB after 7. MG-4877 and MG-4496 repair this: each window has a journal of its own, and above 64 MiB a journal is
   cut down to its last two states. MG-4496 also refuses one state above 256 MiB. This feature adds what is missing there: the person is told so that they notice, and with advice that helps;
2. a project file, which is also the recovery copy that the studio offers when a save fails, is written without a check, and is refused on reading above 12 million values or
   256 MiB. A MIDI file with more than about 1.3 million notes can be made into such a file;
3. one state in the journal is refused on reading above 10 million values or 64 MiB;
4. a version at the very top of the event limit (2,000,000 controller points, or 1,000,000 notes with release speeds) is saved in a song folder without a word. After that the folder
   does not open at this version, its archive is not made, and the check of an archive with it fails.

5. a kept candidate holds two whole songs, the one before and the one after it. From about 560,000 notes or 1,000,000 controller points the two are more than 10 million values. The
   program says that the candidate is kept, and after the next opening it is set aside as unreadable.

Above 64 MiB the save is refused, and the person reads "blob exceeds 64 MiB".

## Clarifications

### Session 2026-12-25

Nobody could answer; the recommended option was taken each time. Each can be changed later.

- Q: Should the reader accept everything that fits into 64 MiB, or should the save refuse a version with more than 10 million values? → A: The reader accepts it. That also opens the songs that are already saved and unreadable, and no person loses a song size that works for saving today.
- Q: What happens with a project file above 256 MiB? → A: It is refused before anything is written, with its size and the limit. A file that the program cannot read is no copy.
- Q: What happens with a recovery journal above 256 MiB? → A: MG-4496 and MG-4877 answer it (small journals, read from the end, one for each window). This feature must not weaken it: the newest unsaved state of every song survives.
- Q: May reading an archive from somebody else need more memory than today? → A: Yes, up to about three times as much for a version of the same size; the 64 MiB still limit it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song that was saved opens again (Priority: P2)

A person imports a very long recording with dense controller curves and saves it in a song folder. It is as large as a song folder allows. The next day the person opens it.

**Why this priority**: today the save succeeds and the work is unreadable afterwards; only the very largest songs meet it.

**Independent Test**: save a version with more than 10 million values and less than 64 MiB; open the folder, export its archive, check the archive and import it; compare the notes and controller points.

**Acceptance Scenarios**:

1. **Given** a version that the song folder accepted, **When** the folder is opened, **Then** the version is shown with every note and controller point.
2. **Given** the same song, **When** it is exported as an archive, checked and imported, **Then** each step succeeds and the imported song is the same.
3. **Given** a song folder that an earlier version of the program saved and could not open, **When** it is opened now, **Then** it opens.
4. **Given** a song with about 1,000,000 controller points, **When** the person keeps a candidate and opens the song again, **Then** the candidate is in the list with its notes.

### User Story 2 - A recovery copy can be used (Priority: P1)

A person works for hours on a song without a folder, and the program or the computer stops. Or a save fails, the studio offers a recovery copy, and the person closes the program trusting it.

**Why this priority**: the copy is the only place where the work is then, and nobody would tell the person that it can't be used.

**Independent Test**: write a project file of a song that is too large for a song folder, and read it back; let the autosave meet a state above its limit.

**Acceptance Scenarios**:

1. **Given** a song too large for a song folder, **When** the recovery copy is written, **Then** the program opens this copy with every note and controller point.
2. **Given** a song whose project file would be larger than 256 MiB, **When** it is written, **Then** the program refuses, names the size and the limit, writes nothing, and an earlier file with that name is unchanged.
3. **Given** a song whose state is larger than 256 MiB, **When** the autosave runs three times, **Then** the person is told once that the song is not protected, and the label stays.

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
- A journal's last state is damaged, or a file is cut in the middle of a state: the last whole state is offered (MG-4496).
- A journal in which an older version of the program mixed the states of two windows: only its last song is offered (MG-4877). Its states carry no mark of their song, so the program can't
  tell that another song is in it. New journals hold the song of one window.
- One state alone is larger than 256 MiB: the journal does not take it, the window says so once, and the label stays.
- An edit that could not be saved is kept in a file beside the song. It follows the rule of the project file: at most 256 MiB, and what is written can be read.
- A project file of an earlier version of the program that was refused for its number of values opens now.
- The plan of a song and its musical wishes are stored beside the version, with the same 64 MiB each; they follow the same rule. So does a kept candidate: its two songs together may have 64 MiB.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every version, plan, list of wishes, kept candidate and stored note change that a song folder accepts MUST be readable by the same program. No number of notes, controller points or values may make a
  stored version unreadable.
- **FR-002**: FR-001 MUST hold on every route that reads a stored version: opening, comparing, undo, private marks, archive export, archive check and import, and for a kept candidate: the lists, applying, editing it from a score file, the history and the storage report.
- **FR-003**: A project file MUST be readable whenever it is not larger than 256 MiB and was written by this program from a song.
- **FR-004**: A project file larger than 256 MiB MUST be refused before anything is written. The message MUST name the size and the limit, and an earlier file MUST stay unchanged. This holds for
  every route that writes a project file, a recovery copy or a kept edit.
- **FR-005**: A state above 256 MiB MUST be refused at the autosave, and the last state in the journal MUST stay. The person MUST be told once, in a window that stops nothing, that the song is
  not protected from now on and what they can do. A label MUST stay in the status bar until an autosave succeeds. After that, a new refusal is told again.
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

- **SC-001**: A song with 2,000,000 controller points, the most that a song folder accepts, is saved, opened, exported, checked and imported, and all points are the same afterwards.
- **SC-002**: Each kind that the program writes (project file, recovery copy, journal state), at the largest size allowed, is read back by `core.project_limits` with the same values. The test lowers
  the limit for this; a project file and a journal state with 13 million values are also read back at the real limit.
- **SC-003**: After each refusal every file has the same bytes as before.
- **SC-004**: A song folder version, a project file and a journal state of the sizes in SC-001 and SC-002, which the program before this feature refused to read, are read back. Every earlier test still passes, and the one that states how many values a project file may have states the new number.

## Assumptions

- MG-4877 (a journal for each window) and MG-4496 (its size, and reading from its end) are on this branch and must join before this feature or with it.
- 64 MiB for a version and 256 MiB for a project file stay. Raising them needs a change of the stored format.
- The readable copies in an archive are MG-4921: a copy above 16 MiB is left out and named.
- How long a very big song takes is MG-4924 and MG-4925.
- A song file of a very big song in the plain score form (`midigenesis_ws candidate export`) keeps its limit of 64 MiB on reading; it follows the version's limit.
