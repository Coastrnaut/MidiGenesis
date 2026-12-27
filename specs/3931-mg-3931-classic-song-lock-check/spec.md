# Feature Specification: A lock holds in a classic song as it does in a song folder

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3931: "Classic songs: one central lock check on every edit and approval, with the same rules as a song
folder." Lead rulings of 2026-12-22: the sentence in spec 443 that classic edits have no version check does not mean that
they have no lock check; a tempo, metre or key change that a lock forbids is refused at once, without the question of
MG-2213; loading a song into the comparison is the one named way around the check.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Which song is an edit compared with? → A: The song shown at that moment, the one the edit was made on.
- Q: May one step set a new lock and also change music that was not locked before? → A: Yes, as in a song folder. Only
  music that was locked before the step must stay the same in it.
- Q: Which settings of a locked track may still change in a classic song? → A: Mute, solo and group only. Name, instrument,
  channel, MIDI volume, pan, notes and controllers are part of the locked track, as in a song folder.
- Q: What does the approval of a result do when the result has other locks than the song? → A: It is refused with
  `ws.service.locked`, as in a song folder; the text says that only a lock change may change locks.

## User Scenarios & Testing *(mandatory)*

The studio keeps a song in one of two forms. A **classic song** is one project file. A **song folder** keeps every version.
The musician can lock a track, a chord, a note, a region of bars or a section in both. In a song folder every edit is
checked against the locks. In a classic song only some panels check, so other panels change locked music without a word.

### User Story 1 - No edit changes locked music in a classic song (Priority: P1)

The musician has a classic song open with a locked section. They move a note of that section in the piano roll, change a
chord in the harmony lane, apply a generator, or let the register planner move notes. Each is refused with a sentence that
names the lock, and the song stays as it was.

**Why this priority**: it is lost work. The musician locked the music because it is finished, and it changes anyway.

**Independent Test**: for each way to edit, make an edit that reaches a locked track, note, chord, section or region in a
classic song and the same edit in a song folder; compare the answers and the song.

**Acceptance Scenarios**:

1. **Given** a classic song with a locked section, **When** a note, chord, expression value or generated part would change
   in its bars, **Then** the edit is refused, the message names the section, and the song, its undo steps and its project
   file are unchanged.
2. **Given** the same song as a song folder, **When** the same edit is made, **Then** the refusal has the same code and
   names the same lock.
3. **Given** a lock elsewhere in the song, **When** an edit leaves the locked music alone, **Then** it is stored as before.
4. **Given** a note moved in bar 5 and then a region lock set on bar 5, **When** the musician undoes the last change *in
   this passage*, **Then** it is refused, because that is a new change to locked bars.

---

### User Story 2 - An approved AI change cannot replace locked music (Priority: P1)

The musician starts a composer session in a classic song that has a locked track. They approve a change that the session
offers. The change replaces the song. If it changes the locked track, it is refused and the track stays.

**Why this priority**: an approval replaces the whole song, so one press can lose every locked bar.

**Independent Test**: approve a prepared song that differs in a locked track, in a classic song.

**Acceptance Scenarios**:

1. **Given** a classic song with a locked track and a prepared result that changes it, **When** the result is approved,
   **Then** it is refused, names the track, and the song is unchanged.
2. **Given** a prepared result that also sets or clears a lock, **When** it is approved, **Then** it is refused: only the
   person's own lock commands change locks. A song folder does the same.

---

### User Story 3 - Locks can still be set, cleared and undone (Priority: P1)

The musician locks and unlocks music freely, goes back and forward with Undo and Redo, and opens other songs.

**Why this priority**: a check that is too strict would trap the musician behind their own lock.

**Acceptance Scenarios**:

1. **Given** any lockable music, **When** the musician only locks or only unlocks it, **Then** it is done, in both forms.
2. **Given** a locked note, **When** one step both unlocks it and changes it, **Then** it is refused in both forms with the
   advice to unlock first and edit in a second step.
3. **Given** scenario 4 of story 1, **When** the musician presses the plain Undo twice and then Redo, **Then** the song
   goes back over the lock and the move, and forward again, as before.
4. **Given** a classic song with locks, **When** the musician starts a new song, opens, imports or composes one, or
   recovers one after a crash, **Then** the new song replaces it as before.
5. **Given** two songs with different locks, **When** they are compared side by side, **Then** both are shown as they are.
6. **Given** a locked track in a classic song, **When** the musician mutes it, plays it solo or puts it in a group,
   **Then** it is done as before (listening aids, not music).

---

### User Story 4 - One answer to a tempo or key change (Priority: P2)

Today the studio asks "Change anyway?" when a tempo, metre or key change reaches locked music. In a song folder, "Change
anyway" is then refused for locked bars, so the question promises something that cannot happen.

**Acceptance Scenarios**:

1. **Given** a region lock or a locked section, **When** a tempo change reaches its bars, **Then** it is refused at once,
   naming the lock, and no question is asked, in both forms.
2. **Given** only a locked track, **When** the tempo changes, **Then** the question of MG-2213 is asked as before, and both
   of its answers work as before.

### Edge Cases

- The stored region locks of the song cannot be read: nothing but going back and loading is allowed, as in a song folder.
- Two sections have the same name and one is locked: only the locked one is protected.
- An edit changes nothing in the locked music but moves a controller, tempo or key that sounds in it: refused, because the
  locked bars would be heard differently.
- An operation itself refuses (for example the piano roll's own region lock answer of MG-3928): its answer is shown, and
  the central check adds nothing.
- A song without locks: every edit gives the same song and the same project file as before.
- A shared workspace song has no undo in a passage; that stays so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a classic song every edit made through the studio's edit path MUST be checked against the locks of the
  song shown at that moment, before anything changes. Undo in a track or passage is such an edit. The ways to edit that have no complete check of
  their own today are: notes in the layered piano roll, its expression lanes, undo in a track or passage, the generator
  browser, the harmony lane, the chord editor, the register planner, the older single-track roll, and the inspector.
- **FR-002**: The check MUST be the rule of a song folder, taken from there unchanged and used by both, so that the two
  forms cannot drift apart: locked tracks, notes, chords, sections and regions keep their content, their locks are changed
  only by a step that changes nothing else in the locked music, and locked bars are heard as before. A step may set a new
  lock and change music that was not locked before it. The two forms differ only where FR-005, FR-006 and FR-009 say so,
  and in that a shared workspace song has no undo in a passage.
- **FR-003**: A refusal MUST carry the same code in both forms (`ws.service.locked`, or `ws.service.lock_change_content`
  for a step that changes locks and locked music together), name each lock that is touched, with the reason of a region
  lock, and leave the song, its undo steps, its unsaved mark and its files unchanged.
- **FR-004**: Approving a prepared result in a classic song MUST be checked by the same rule and, as in a song folder,
  MUST be refused when the result sets or clears a lock.
- **FR-005**: Plain Undo and Redo MUST NOT be checked: they go back to a state the person already had.
- **FR-006**: Loading a song (new, open, import, compose, recover) into a classic song MUST NOT be checked against the
  locks of the song it replaces.
- **FR-007**: The side-by-side comparison MUST load its two private copies without the check, by one separate operation
  whose name says so. A test MUST fail when any other place in the product uses it.
- **FR-008**: A tempo, metre or key change that the rule forbids MUST be refused before the question of MG-2213, in both
  forms. Where the rule allows it, the question stays as it is.
- **FR-009**: Mute, solo and group of a locked track MUST stay possible in a classic song when nothing else of the track
  changes. Its name, instrument, channel, MIDI volume, pan, notes and controllers MUST NOT change. The song folder keeps its present answer here; MG-3938 changes it.
- **FR-010**: Song folders MUST keep their results, codes and texts (the text about other locks also names them now), and stored projects MUST replay unchanged.
- **FR-011**: A classic song without locks MUST give the same song and the same project file as before for every edit.

### Key Entities

- **Lock**: a mark on a track, note, chord or section, or a region of bars with a reason. Set and cleared by the person.
- **Step**: one change of the song. It is an edit, a change of locks, an approval, or going back.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a table of the nine ways to edit named in FR-001 against every kind of lock it can reach, 100% of the edits
  are refused in both forms (undo in a passage only in a classic song, because a song folder has none), with the same code,
  and 0 change the song or its file.
- **SC-002**: 0 of the lock-only steps, undo and redo steps, song loads and comparisons of story 3 are refused.
- **SC-003**: With the check taken out, the classic half of the table fails; with it taken out of the approval, the approval
  test fails; with the comparison sent through the check, the comparison test fails; with undo in a passage treated as
  plain Undo, its test fails.
- **SC-004**: For a song without locks, 100% of the edits in the table give the same project file as
  the same edit made on a plain copy of the song.

## Assumptions

- MG-3928 answers first in the piano roll with its own code `pianoroll.region_locked`; this check stands behind it and
  covers the other ways to edit and locked sections. The code compared in SC-001 is the one the edit path returns in each
  form; for the roll's region locks both forms give MG-3928's code.
- The composer session's own record of a refused approval is MG-3932.
- What the song folder does with an edit that is refused later, while it waits to be stored, is MG-3934.
- MG-2213 stays the warning rule; this feature replaces its question for locked sections and regions, as ruled by the lead.
- Command line and MCP already check before saving (MG-3558) and are out of scope.
- No new command, setting or stored field. Offline; the core stays free of Qt.
