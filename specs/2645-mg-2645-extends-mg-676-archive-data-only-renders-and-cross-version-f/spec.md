# Feature Specification: Check a song archive on any computer

**Feature Branch**: `feat/g-build-prov` (spec folder `specs/2645-mg-2645-extends-mg-676-archive-data-only-renders-and-cross-version-f`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2645 (extends MG-676, archive data-only renders and cross-version fixture). What is still missing after
MG-676: (1) an archive of an unsupported version is refused in words that say so, and an archive is checked by another
program run, on another system, not only by the program that wrote it; (2) every take is opened from its standard MIDI and
text files and compared event by event, with its origin and its limits; (3) a changed file inside the archive is named,
and all takes are checked and restored; (4) the archive says for every file what it leaves out or writes differently, and
this list is compared with the events really in the file; (5) every version of the song is made again after the restore
and compared.

**Background**: A song archive is one file with the whole song (all its versions) and, since MG-676, for the newest version
of every branch a MIDI file and a plain list of notes, so that other programs can read it. The program checks an archive
right after writing it. Nobody can yet ask "is this file, on this computer, complete and the same song?" and get an answer
that can be kept.

**Words used here**: a *take* is the newest version of one branch, under the branch's name. An *event* is one note, tempo,
metre, key, chord, section mark, part name, sound choice or controller move; the loss list also counts what the song keeps beside
them: title, part roles, note numbers, release speeds, articulations, motifs, locks, and muted or solo parts. *System* is the operating system and the kind of
processor. The *check report* is the answer of the check, as text a program can read.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default (owner rule 2026-12-04).

- Q: How does the check know that it runs somewhere else? → A: A new archive records the system and the build that wrote it; the check compares them with its own. It never records a computer or user name, so it says "another system" but never "another computer".
- Q: Where is the list of what a file leaves out kept? → A: In the archive's own list of contents, so that programs from before this feature still open new archives and the files of MG-676 keep their bytes.
- Q: What if an older archive has no such list and no origin? → A: The check makes the list itself, marks origin as "not recorded", and can still pass.
- Q: Does the check change anything? → A: No. It works on a temporary copy that it deletes, and never writes to the archive.
- Q: What about versions without a kept plan (hand edits)? → A: Their music is compared by its checksum; only versions with their own kept plan are made again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Is this archive the whole song, here? (Priority: P1)

A person receives or finds an archive and wants to know, on this computer and with this program, whether it is complete and
unchanged, before relying on it.

**Why this priority**: an archive is only worth keeping when somebody other than its writer can check it.

**Independent Test**: check an archive with a program started for this purpose, on a system other than the one that wrote it.

**Acceptance Scenarios**:

1. **Given** an archive with several takes, **When** it is checked, **Then** the report names each take with its version,
   says that its files, its music and its restored copy agree, and gives the systems and builds that wrote and checked it.
2. **Given** an archive written on another system, **When** it is checked, **Then** the report says "other system: yes"; on
   the same kind of system it says "no", and for an archive without a recorded origin "not recorded".
3. **Given** any passed check, **When** the report is read, **Then** it says that a pass does not prove a pass on another
   computer.
4. **Given** a check that ended, passed or failed, **When** the archive and its folder are looked at, **Then** nothing in
   them has changed and no temporary copy is left.

### User Story 2 - A damaged or too new archive is refused by name (Priority: P1)

A person gets a clear reason: this file inside the archive was changed, or this archive was written by a newer program.

**Why this priority**: "the archive is bad" does not tell the person whether to look for another copy or for a newer program.

**Independent Test**: change one file inside a copy of the archive, or its version, and check it.

**Acceptance Scenarios**:

1. **Given** an archive in which any one file that its list of contents names was replaced, **When** it is checked or restored, **Then** the refusal names
   that file, and no take is reported as good.
2. **Given** an archive of a later version, **When** it is checked or restored, **Then** the refusal names its version and
   the version this program reads, and says a newer program is needed.
3. **Given** an archive whose take files are of a later version, **When** it is checked, **Then** the refusal names the
   file and both versions.
4. **Given** an archive whose song data are of a later version, **When** it is checked, **Then** the refusal says so.

### User Story 3 - Every take opens from its plain files (Priority: P1)

A person without this program has only the MIDI file and the note list of each take, and must know what these lack.

**Why this priority**: the plain files are the way out when the program is gone.

**Independent Test**: read the MIDI and text files of every take with a reader that shares no code with the program and
compare them with the archive's list.

**Acceptance Scenarios**:

1. **Given** each take, **When** its MIDI file and note list are read, **Then** both hold the same notes: part, channel,
   pitch, start, length and loudness; and these equal the notes of the version kept in the song, except the listed ones.
2. **Given** each take's files, **When** their list of losses is read, **Then** it says for every kind of event how many
   the song has, how many the file has, and whether they are carried, written differently or left out, and why.
3. **Given** that list, **When** the events in the file are counted by another reader, **Then** the counts agree.
4. **Given** a list in which one count was changed (planted fault), **When** the archive is checked, **Then** the check
   fails and names the take, the file and the kind of event.
5. **Given** a take whose MIDI file has one note changed and all checksums made to fit (planted fault), **When** it is
   checked, **Then** the check fails and names the take and the first note that differs.

### User Story 4 - Every version comes back (Priority: P2)

A person restores the song from the archive and wants all versions to be the same, not only the newest.

**Why this priority**: the history is the reason to keep an archive and not only a MIDI file.

**Independent Test**: restore the archive in a temporary folder, compare every version with the archive, and make the
versions with a kept plan again.

**Acceptance Scenarios**:

1. **Given** an archive, **When** it is checked, **Then** it is restored to a temporary copy and the report gives the number of
   versions compared; the checksum of the music of every version equals the one in the archive.
2. **Given** versions with their own kept plan, **When** the check runs, **Then** each branch's versions are made again and
   the report gives how many came out the same, how many did not, and the first that differs.
3. **Given** a version that does not come out the same, **When** the check ends, **Then** the archive is still reported as
   complete, and the report says separately that this program makes other music from the plan.

### Edge Cases

- The list of contents itself was changed: refused as damaged, without a file name, unless the change is one of a count (story 3).
- An archive without plain files (made with them switched off, or older) is checked without the third story; the report
  says that no take can be read without this program.
- More branches than the archive renders: every take without plain files is listed as such.
- Two branches with the same newest version share files; both names are listed.
- A take without notes: its files are read and the counts are 0.
- Parts beyond the 16 channels, notes of equal pitch that overlap, and loudness outside 1 to 127 appear in the list when
  the file writes them differently.
- No space or no permission for the temporary copy: refused with that reason; the archive is not blamed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST check an archive without a network and without changing it, and answer with a report for
  people and one for programs, and with different exit codes for a pass, a failed or refused archive, and a file that cannot be read.
- **FR-002**: New archives MUST record the system and the build that wrote them; they MUST NOT record a computer, user or
  folder name.
- **FR-003**: The report MUST give the recorded and the checking system and build, whether the systems differ (yes, no, not
  recorded), and that this does not prove a pass on another computer.
- **FR-004**: An unsupported version of the archive, of a take's files or of the song data MUST be refused with the found
  and the supported version, apart from the refusal of a damaged archive, in the check and in the restore.
- **FR-005**: When a file in the archive does not match its recorded size or checksum, the refusal MUST name the file.
- **FR-006**: For every take the check MUST read the MIDI file and the note list, compare both with each other and with the
  kept version note by note, and name the first difference. The only differences allowed are notes of equal pitch in one part that
  overlap (one ends earlier, or its double starts later), loudness brought into 1 to 127, and the channel of a tuned song.
- **FR-007**: New archives MUST list for every take file and every kind of event the number in the song, the number in the
  file, and carried, changed or left out with a reason. The check MUST count again and fail when a number does not agree.
- **FR-008**: The check MUST restore the archive to a temporary copy, compare the music checksum of every version of every
  branch, make the versions with a kept plan again, and report both separately. An archive passes when all its files match their
  checksums, every take's files agree with the kept music and with the loss list, and every version came back with the same music.
- **FR-009**: Archives from MG-676 and before MUST still pass; programs from before this feature MUST still open new
  archives; the bytes of the MIDI file, note list and take index MUST stay as they are.
- **FR-010**: A second archive kept in the repository, with several takes and versions, MUST be checked by every later
  build on each supported system.

### Key Entities

- **Origin**: the system and the build (compiler, libraries, program version, source revision) that wrote the archive.
- **Loss list**: per take file and kind of event: count in the song, count in the file, fate, reason.
- **Check report**: archive identity, outcome, problems, origins, takes, versions, what is not shown.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the takes and versions of the two archives in the repository are compared and agree.
- **SC-002**: Replacing any one of the files named in the list of contents, each in turn, is refused with that file's name in 100% of cases.
- **SC-003**: Each of the three kinds of too new version is refused with both version numbers.
- **SC-004**: Every count of the loss list equals the count of a reader that shares no code with the program; a changed
  count and a changed note are both reported.
- **SC-005**: The archive from MG-676 passes the check, and its existing tests stay as they are.

## Assumptions

- The check runs in its own program start, so it shares no memory with the writer. A pass on another system is given by
  the automatic builds on Windows, Linux and macOS that check the archive kept in the repository.
- "Event" identity is what a file can hold: position, length, pitch, loudness, channel and part; internal numbers of notes
  are not in a MIDI file and are listed as left out.
- Making music again uses the existing history replay (MG-2609).

## Dependencies

- MG-676 (plain files in archives), MG-353/354 (archive and restore), MG-2609 (build data and history replay).
