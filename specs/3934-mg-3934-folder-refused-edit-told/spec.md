# Feature Specification: In a song folder a refused edit is told at once, and no waiting edit is lost silently

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger entry MG-3934 (finding 3 of the lock and save audit of 2026-12-22): "With the studio's 500 ms autosave delay
the document answers done before any lock check. The store refuses later and drops every waiting edit, valid ones too, while
nothing is shown. … What the store can still refuse shows one notice with the reason and the labels of all edits taken back.
… When the store in flight turns out to change nothing, the edits made meanwhile are dropped, with no error at all."

## Background

In a song folder every edit is stored by itself, half a second after the person stops. Until then it waits. When the folder
refuses a waiting edit, all edits that wait are taken back, because the later ones were made on top of the earlier ones. Today
the person is not told: the music on screen jumps back, and a chord, a note or a whole minute of work is gone without a word.

MG-3931 gave the studio a lock check that answers at once, before an edit starts to wait. This feature proves that check with
the real delay, and closes what is left: the refusals that only the folder can give, and edits lost beside a change that
changed nothing.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does Undo go on after the waiting edits were taken back? → A: No. The song on screen just became another one, so undoing a
  further step would hit something the person was not looking at. They can press Undo again.
- Q: Is an edit in a folder that can only be read refused at once, or after the delay? → A: After the delay, as today, now with
  the notice. Refusing at once would be a second rule beside the lock rule.
- Q: What does the notice say for a refusal that is neither another writer nor a read-only folder? → A: The names of the edits
  and the words of the folder.
- Q: How long may the list of names be? → A: 300 characters; then the number of names left out.
- Q: Who tells the person when an action such as an approval stores the waiting edits first and that is refused? → A: The notice
  names the edits taken back, and the action says as before why it did not run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A locked edit is refused where it was made (Priority: P1)

A person tries to change something that is locked. The place where they made the change says at once what is locked. Nothing
waits, and the edits before and after it are kept.

**Why this priority**: it is the usual case, and today it costs the valid edits made in the same half second.

**Independent Test**: in the main window with the real delay, change a chord in a locked section, move a note elsewhere, wait,
reopen the folder.

**Acceptance Scenarios**:

1. **Given** a song folder with a locked section and the studio's normal delay, **When** the person changes a chord in that
   section, **Then** the harmony lane refuses at once, naming the section, and the song on screen is unchanged.
2. **Given** scenario 1, **When** the person makes a valid note edit within the same half second, **Then** that edit is stored
   as one version and is there after the folder is reopened.
3. **Given** a region lock on all, on the time or on the content of some notes, **When** the person moves, resizes, transposes,
   makes louder, deletes or adds a note that it protects, **Then** each refusal names the lock and its reason, and the version of
   the song is the same.
4. **Given** a classic song with the same locked section, **When** the person makes the same chord change, **Then** it is refused
   with the same words.
5. **Given** a song folder in the main window with a locked section, **When** the person moves a note, changes the key so that it
   reaches the section, and moves another note within the same half second, **Then** the key change is refused at once with the
   name of the section, nobody is asked, and both notes are stored and there after reopening.
6. **Given** the same with only a locked track in reach, **When** the window asks and the person says "Change anyway", **Then** the
   key change is a stored version beside both notes; after Cancel only the notes are stored.

---

### User Story 2 - Edits that the folder takes back are named (Priority: P1)

Some refusals can only come from the folder: another program changed the song, or the folder may only be read. The person then
sees one notice that names every edit that was taken back and says why.

**Why this priority**: the person can make the edits again only when they know which ones are gone.

**Independent Test**: let another writer change the song while two edits wait, then read the notices.

**Acceptance Scenarios**:

1. **Given** two edits that wait, **When** another writer has changed the song before they are stored, **Then** one notice names
   both edits and says that the song was changed elsewhere, and the song on screen is the one of the other writer.
2. **Given** a folder that is open for reading only, **When** an edit is refused, **Then** one notice names it and says that the
   folder can only be read.
3. **Given** scenario 1, **When** the person presses Undo or Redo while the edits still wait, **Then** the same notice appears,
   and nothing else is undone or redone.
4. **Given** a save that fails because the disk is full, **When** edits wait, **Then** they keep waiting and the save status says
   failed, as today. No notice says that they were taken back.
5. **Given** a refusal of scenario 1 or 2, **When** the person looks at the save status, **Then** it does not say that a save
   failed.

---

### User Story 3 - A change that changes nothing costs nothing (Priority: P1)

A person drops a note where it was and goes on. While the folder finds out that there is nothing to store, they make a real
edit. That edit is stored.

**Why this priority**: the edit is lost today with no error at all.

**Independent Test**: while an edit without effect is being stored, make a real one, and reopen the folder.

**Acceptance Scenarios**:

1. **Given** an edit without effect that is being stored, **When** the person makes a real edit meanwhile, **Then** the real edit
   is stored as one version and is there after reopening.
2. **Given** an edit without effect and nothing after it, **When** it is stored, **Then** there is no new version and no notice, as
   today.

### Edge Cases

- One edit is being stored and others wait: when the first is refused, the notice names all of them, oldest first.
- Very many edits wait: the notice names the first ones, up to 300 characters, and says how many more there are.
- An edit is refused at once and also other edits wait after a failed save: the panel tells the refusal of its own edit, and
  the notice names the edits that were taken back with it.
- A save was reported as failed but was stored: when it is confirmed later, there is no notice (MG-563).
- The refusal comes while the window closes: the window stays open once, with the notice; the next close leaves. Until now the
  window closed and the edits were gone without a word. The end of the computer's session is not held up.
- Undo is refused by the folder itself with no edit waiting: a notice says why nothing was undone.
- There is nothing to undo or redo: no notice, as today. That is not a refusal.
- A save failed, and the edits that wait since then are taken back at the next try: the notice names them. The save status goes
  on saying that the earlier save failed until something is stored, as today (MG-337), because that fault was real.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: In a song folder with the studio's normal delay, an edit that the lock rule refuses MUST be refused at once, in the
  place where it was made, with the lock named. It MUST NOT wait, and later edits MUST NOT build on it.
- **FR-002**: Edits made before or after an edit that FR-001 refuses MUST be stored as if the refused one had never been tried.
- **FR-003**: When the folder refuses edits that waited, the studio MUST show exactly one notice that names every edit taken back
  (oldest first, by the name it has in the undo list) and the reason in words. For a song changed by another writer the reason
  says that the song was changed elsewhere; for a folder open for reading only it says so; for any other refusal it gives the words of
  the folder. The names take at most 300 characters; the number of names left out follows.
- **FR-004**: FR-003 MUST hold wherever the refusal comes up: by the delay, by Undo or Redo, by a retry, or by any other action
  that first stores what waits. Undo and Redo then MUST NOT undo or redo anything.
- **FR-005**: When Undo or Redo is itself refused by the folder, a notice MUST say that nothing was undone or redone, and why.
- **FR-006**: A refusal MUST NOT be shown as a failed save; an earlier failed save stays shown until something is stored. A failed save MUST keep the edits waiting and MUST NOT be shown as
  edits taken back.
- **FR-007**: When a store in progress turns out to change nothing, edits made meanwhile MUST stay and be stored in their turn.
- **FR-008**: The notice MUST be a normal notice of the studio: shown in the status bar, kept in the list of notices, and
  readable by a screen reader in the same way.
- **FR-009**: A classic song MUST refuse the same locked edit with the same words.

### Key Entities

- **Waiting edit**: an edit that is on screen and not yet stored in the folder.
- **Taken back**: a waiting edit that the folder refused; it is no longer on screen.
- **Refusal**: a decision about the edit itself, which no repetition can change. A **failed save** is a fault of the storage,
  after which the same edit can be stored later.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the normal delay, 100% of the refused edits of story 1 are refused before the person can make the next one,
  with 0 new versions, and 0 valid edits are lost beside them.
- **SC-002**: Each refusal by the folder gives exactly 1 notice, and it names 100% of the edits taken back (up to 300
  characters, after which the number left out is given).
- **SC-003**: 0 real edits are lost beside an edit without effect.
- **SC-004**: 0 refusals are shown as a failed save, and 0 failed saves take an edit back.
- **SC-005**: Planted faults (no check before waiting, no notice, waiting edits dropped after an edit without effect) are each
  caught by a test.

## Assumptions

- MG-3931's check runs for every edit of the studio before it waits. Loading another song is not an edit of this kind; what the
  person is told there is MG-3935.
- The later edits are taken back together with the refused one, because each was made on top of the one before (MG-342).
- The names of the edits are those of the undo list. They are the person's own actions and contain no private data that the
  studio does not show already. The same holds for the reason. It names the lock (with the reason that the person gave it), says
  that the song was changed elsewhere, or says that the folder is open for reading only. In the rare other refusals it says what
  is wrong with the song or its branch, for example that the song does not validate, with names, numbers and places from the song.
- The matrix of story 1, scenario 3 is the one of MG-3928, which decides which edit each kind of region lock refuses.

## Out of Scope

- Keeping refused edits for a second try, or merging them with the other writer's song.
- What other panels say about their own refusals.
- Refusals of commands outside the studio.
