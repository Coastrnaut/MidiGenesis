# Feature Specification: Import, Open, Compose and New say so when the song was not replaced

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: ledger entry MG-3935 (lock and save audit of 2026-12-22, finding 3, second half)

## Context

Five commands put another song in the place of the one on screen: Import MIDI, Open song text, Open from library, Compose and
New. In a song folder the folder can refuse this, usually because something in the song is locked. The studio has then already
said "Imported" or "Opened". Half a second later the old song is back, with no word about it, and a song that took minutes to
compose is gone.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does the new song appear on screen before the folder has stored it? → A: No. The command waits for the folder's answer; the
  screen changes once, on success. A song that is shown and then taken back is what caused this defect.
- Q: Does a new song that could not be stored wait to be saved, as an edit does? → A: No. The song on screen stays the one that is
  safely stored, and the person repeats the command. A composed song is kept.
- Q: Which refused songs are kept? → A: Composed ones only, one at a time. An imported or opened song still has its file.
- Q: What does dismissing the notice do to the kept song? → A: Nothing. The page that made it still offers it until another song is
  composed.
- Q: Where can a person use the kept song in the classic window, which has neither that page nor the notice with a button? → A: Not at
  all. There the text says to unlock and compose again, so that it promises nothing that is missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The command says that the song was not replaced (Priority: P1)

A person has locked the bass and imports a file into the same song folder. The command says at once that the song was not
replaced, what is locked, and what they can do.

**Why this priority**: a false "Imported" is worse than a refusal; the person goes on with a song that is not there.

**Independent Test**: in the main window with the real delay, run each of the five commands on a folder with a locked track.

**Acceptance Scenarios**:

1. **Given** a song folder with a locked track and the studio's normal delay, **When** the person imports a MIDI file, opens a song
   text, opens a song from the library, composes, or empties the song with New, **Then** the studio says that the song was not
   replaced, names the locked track, says that the song is as it was, and says to unlock or to start a new song folder.
2. **Given** scenario 1, **When** the command has ended, **Then** the song on screen and its version are the same as before, and no
   text of success appeared at any time.
3. **Given** a song folder without locks, **When** the person runs the same five commands, **Then** each replaces the song and
   reports success as before.
4. **Given** a classic song with a locked track, **When** the person runs the same five commands, **Then** each replaces the song as
   before, because another song is opened and the locked one is still in its file.

---

### User Story 2 - A composed song is not thrown away (Priority: P1)

A song that was composed, perhaps with a paid plan, is refused because of a lock. The person unlocks and puts the same song in
place, without composing it again.

**Why this priority**: composing again costs time and may cost money, and gives another song.

**Independent Test**: compose over a locked track, unlock, use the kept song, compare the notes.

**Acceptance Scenarios**:

1. **Given** a composed song that was refused, **When** the person unlocks and chooses "Use the composed song", **Then** exactly that
   song is in place, note for note, and nothing was composed again.
2. **Given** a composed song that was refused, **When** the person chooses "Use the composed song" while the lock is still set, **Then**
   it is refused again in the same words and stays kept.
3. **Given** the page on which songs are described, **When** its song was refused, **Then** the page does not say "Song created" and
   does not offer to export; it offers "Use the composed song".

---

### User Story 3 - A failed save is told as a failed save (Priority: P2)

The disk is full while a file is imported. The studio says that the new song was not stored, and why.

**Why this priority**: rarer than a lock, but the same false "Imported".

**Independent Test**: make the store fail during an import and read the text.

**Acceptance Scenarios**:

1. **Given** a song folder that cannot be written, **When** the person imports a MIDI file, **Then** the studio says that the new song
   was not stored, with the reason, never "Imported", and the song on screen is the one before.
2. **Given** scenario 1, **When** the folder can be written again and the person repeats the import, **Then** it succeeds.

### Edge Cases

- Edits wait when the command starts: they are stored first, as versions of the old song. When the folder refuses these, the
  notice of MG-3934 names them, and the command says that the song was not replaced.
- Another program changed the song: the command says so; the other program's song is shown; repeating the command works.
- The folder is open for reading only: the command says so.
- The new song equals the song on screen: the command reports success, and there is no new version.
- The person composes a second song while one is kept: the second result takes its place, whether it is refused or not.
- The second composition is cancelled or fails: the first song stays kept, and its notice still offers it.
- The studio is closed while a song is kept: the kept song is gone. The text says that it is kept until the studio is closed.
- The classic window has no notice with a button and no page that describes songs: its text says to unlock and compose again.
- The command was started by a program and not by a person: it gets the refusal as its answer.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Import MIDI, Open song text, Open from library, Compose and New MUST show the new song and report success only after
  the song folder has stored it.
- **FR-002**: When the new song is refused or cannot be stored, the song on screen, its version, its undo steps, the project file
  it belongs to and the import report MUST be the ones from before.
- **FR-003**: The text for a refusal because of a lock MUST say that the song was not replaced, name what is locked, say that the
  song is as it was, and say to unlock or to start a new song folder. For any other refusal it MUST give the reason in words.
- **FR-004**: The text for a failed store MUST say that the new song was not stored, with the reason.
- **FR-005**: Each command MUST return the refusal or failure to its caller.
- **FR-006**: A composed song that is not put in place MUST be kept until another song is composed, it is used, or the studio is
  closed; dismissing the notice does not drop it. The person MUST be able to put it in place without composing again, from the notice and from the page that made it, by
  mouse and by keyboard. The classic window has neither; its text MUST NOT offer it.
- **FR-007**: Putting a kept song in place MUST follow the same rules as Compose, and MUST store exactly the song that was composed. It MUST NOT
  compose again, send a request or cost anything.
- **FR-008**: The notices of a refused Compose MUST NOT say that it is done, and the page that made it MUST NOT offer to
  listen to it, to edit it or to export it.
- **FR-009**: The five commands in a song without locks, and in a classic song with or without locks, MUST behave as before.
- **FR-010**: All texts MUST be readable by a screen reader in the same way as the texts of success.

### Key Entities

- **Replaced**: the new song is on screen and stored in the folder as one version (in a classic song: on screen).
- **Kept song**: a composed song that was not put in place. It is in memory only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a folder with a locked track, 5 of 5 commands say that the song was not replaced and name the lock, with 0 new
  versions and 0 texts of success.
- **SC-002**: On a folder without locks and on a classic song with a lock, 5 of 5 commands replace the song with the same
  texts as before.
- **SC-003**: A failed store during an import gives 1 text with the reason and 0 texts that say "Imported".
- **SC-004**: A kept song that is used after unlocking has 100% of the notes that were composed, with 0 further compositions.
- **SC-005**: The planted fault (the answer of the folder is ignored) is caught by a test.

## Assumptions

- Opening a project file (`.mgproj`) is not one of the five commands; it leaves the song folder and reports its own errors.
- The AI song page asks for approval of its songs and has its own refusals; it is not changed here.
- Imported and opened songs are not kept after a refusal: their file is still there.
- MG-3934 is done first: the same files, and its notice for edits that wait.
- "Start a new song folder" names what the studio offers today (File > New song...); no new way is added.
- No personal data is in these texts beyond the names of the person's own tracks, sections and files. Nothing is sent.
