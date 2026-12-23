# Feature Specification: "Change anyway" over a lock acts on the song as it is now, and says the truth about what was stored

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger entry MG-4077, from the re-check of MG-2213 on 2026-12-22 (gaps G1 to G4). AC-1: when the song changed while the question
was open, the change is applied to the new song or refused with the reason, never stored over it. AC-2: in a song folder a refused change is
shown as refused, and every other waiting edit is stored. AC-3: with unreadable region locks an edit that touches none asks nothing. AC-4: a
test covers the place in the main window that installs the question, on a song folder.

## Background

Before a tempo, metre or key change reaches a locked track, the studio asks: Cancel or "Change anyway". While the question is open the program
goes on: a composition that was started earlier can end, or another program can change the song. The answer "Change anyway" then stored the
old song with the change, on top of the new one. Undo brings the new song back, but nothing says what happened.

MG-3931 and MG-3934 already refuse at once what a lock forbids and keep the good edits that wait. This feature adds what they leave open and
proves the whole path in the window.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Is the change applied to the new song, or refused? → A: Refused, with the reason. The change was made while looking at the old song; its
  bar or note may be another one in the new song. The person can make it again in one step.
- Q: Is it a changed song when only an earlier edit of the person was stored meanwhile? → A: No. The music shown is the same, so the change is
  done.
- Q: What happens to an ordinary edit when the region locks cannot be read? → A: It is refused with that reason, as MG-3931 decided, because
  nobody can say what is protected. It is never put as a question.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The song changed behind the question (Priority: P1)

A person starts a composition, then changes the tempo of the song shown. The question about the locked bass opens, and the person reads it.
Meanwhile the composition ends and shows the new song. The person presses "Change anyway". The new song stays as it is, and the studio says
why the change was not made.

**Why this priority**: the new song disappears from view without a word.

**Independent Test**: load another song while the question is open and answer yes.

**Acceptance Scenarios**:

1. **Given** the open question, **When** the song shown becomes another one and the person says "Change anyway", **Then** the other song stays, no
   version and no undo step is added, and the message says that the song changed while the question was open.
2. **Given** scenario 1 with Cancel, **Then** the other song stays and the message says that the change was cancelled.
3. **Given** the open question and an earlier edit that is stored meanwhile, **When** the person says "Change anyway", **Then** the change is made.
4. **Given** a song folder that another program changed while the question was open and that the studio already shows, **When** the person
   says "Change anyway", **Then** scenario 1 holds.

---

### User Story 2 - In a song folder the answer is the truth (Priority: P1)

What the studio reports as done is stored; what is refused is shown as refused; the other edits of the same moment are stored.

**Why this priority**: a song folder is the normal kind of song in the studio.

**Independent Test**: in the main window over a song folder, change the key between two note edits, wait, open the folder again.

**Acceptance Scenarios**:

1. **Given** a locked section, **When** the person changes a key that reaches it, **Then** the change is refused at once by the name of the section,
   without a question, and both notes are stored.
2. **Given** only a locked track in reach, **When** the person says "Change anyway", **Then** the change is a stored version, and so are both notes.
3. **Given** scenario 2, **When** the person says Cancel, **Then** only the notes are stored.

---

### User Story 3 - No needless question (Priority: P2)

A song has region locks that cannot be read. Moving a note does not open a question about tempo, metre or key.

**Why this priority**: rare, and nothing is lost.

**Independent Test**: move a note in such a song and count the questions.

**Acceptance Scenarios**:

1. **Given** unreadable region locks, **When** the person changes a note, **Then** no question opens.
2. **Given** the same song, **When** a change of tempo, metre or key is looked at, **Then** the warning text still names the unreadable locks as
   possibly affected; in the window the change is refused before any question (FR-005).

### Edge Cases

- The song changes and changes back to the same music while the question is open: the change is made.
- The question is open and the edit does not reach any lock in the new song: refused all the same; the person looked at the other song.
- The edit is refused because of a lock before any question: nothing is open, nothing can change behind it.
- Another program stored a version that the studio does not show yet: the change waits like any edit and is taken back with the notice of
  MG-3934; FR-004 and SC-002 do not count it as made.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After the answer "Change anyway" the change MUST be made only when the song shown has the same content as when the question opened.
- **FR-002**: Otherwise the change MUST be refused with a reason that says that the song changed while the question was open; the song shown, its
  versions and its undo steps MUST stay as they are.
- **FR-003**: Storing an earlier edit while the question is open MUST NOT count as a changed song.
- **FR-004**: In a song folder a change reported as made MUST be stored, a refused one MUST be shown as refused, and other waiting edits MUST be stored.
- **FR-005**: The question MUST open only for a change of tempo, metre or key. With region locks that cannot be read, such a change is
  refused at once by the rule of MG-3931 and no question opens; the warning text names the unreadable locks only for a change of tempo, metre
  or key.
- **FR-006**: The main window MUST ask the question over a song folder, and a test MUST fail when it no longer does.

### Key Entities

- **Question**: the window with Cancel and "Change anyway".
- **Song shown**: the song with all edits that the person sees, stored or still waiting.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the cases where the song changed behind the question, in a classic song and in a song folder, the newer song is unchanged
  after the answer and 0 versions are added.
- **SC-002**: 100% of the changes reported as made are there after the folder is opened again, and 0 other edits of the same half second are lost.
- **SC-003**: 0 questions for note edits, with readable and unreadable region locks.
- **SC-004**: Each of these planted faults makes a test fail: the old song is stored; the refusal costs the waiting edits; the warning is set for every
  edit when the locks cannot be read; the window does not install the question.

## Assumptions

- MG-3931 and MG-3934 are in the same batch.
- While the question is open the person cannot edit; only finished work and other programs can change the song.

## Out of Scope

- A warning for a prepared result that changes the tempo under a locked track.
- Making the change again in the new song by itself.
