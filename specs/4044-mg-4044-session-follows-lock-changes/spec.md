# Feature Specification: Roles that still have to run in a session know the locks as they are

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger entry MG-4044: "Locking and then unlocking during a session leaves the session out of date; roles that still have to run know
only the locks from the start." AC-1: each role gets the locks as they are when it starts, and the record names them [planted: the locks from
the session's start are used]. AC-2: a lock set during a role's work still refuses that role's change.

## Background

A composer session works on its own copy of the song. Its roles run one after another, which can take minutes, and in between it can wait for
the person to approve a plan. Since MG-3947 the copy has the locks that the open song had at the start, and each request says what is locked.
What the person locks or unlocks afterwards reaches neither the copy nor the requests: a role that starts later proposes changes to music that is
locked by now (paid for, and then refused by the song), or leaves alone what the person has just released. And a lock that was taken away again
leaves the whole session out of date, although not one note of the song has changed.

This feature lets the session follow the locks of the open song: its copy takes them over before each role.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Do proposals made before a new lock lose their place? → A: No. Those that leave the locked music alone stay. Those that change it are refused in
  the review of the session, with the lock named.
- Q: Does a lock stop a role that is working already? → A: No. Its request is paid. Its change is judged by the locks at the end of its work.
- Q: What happens to a change that waits for the person when they set a lock after all roles have ended? → A: As in MG-3932 and MG-3947: the song
  refuses the approval, names the lock, and the change keeps waiting.
- Q: Is a session out of date after an edit that was taken back? → A: No. The song counts as changed only when its music or its other content
  differs. This replaces FR-009 of MG-3947 for cleared locks.
- Q: Which locks does the copy of a session get that writes a different song? → A: Those of the open song that have their counterpart in the copy, by
  the rule of MG-3947. The others cannot be kept there, and the song refuses such a change at the approval.
- Q: Do the roles learn of edits to the music, too? → A: No. Such an edit still leaves the session out of date.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A lock set while the session runs reaches the next role (Priority: P1)

The analysis of a song runs. The person likes the lead and locks it. The role that proposes changes next is told that the lead is locked, and works
on a copy in which it is locked.

**Why this priority**: today that role is paid for changes that the song refuses.

**Independent Test**: a stand-in for the AI locks a track in the open song while it answers the first role; read the request of the next role and
the record of the session.

**Acceptance Scenarios**:

1. **Given** a session without locks, **When** the person locks a track, a section, a chord, a note or a region while one role works, **Then** the
   request of the next role names it, and the role works on a copy that has the lock.
2. **Given** a locked track at the start, **When** the person unlocks it while one role works, **Then** the request of the next role does not name it any
   more, and the copy has no lock there.
3. **Given** scenario 1 or 2, **When** the person reads the record of the session, **Then** it says from which role on what was locked, or that nothing
   was locked any more.
4. **Given** a plan of a session that waits for approval, **When** the person sets a lock and approves the plan, **Then** the roles that follow know the
   lock.
5. **Given** a session during which no lock changes, **When** it runs, **Then** its requests have the same bytes as before.

---

### User Story 2 - A lock set during a role's work holds against its result (Priority: P1)

A role works on a new bass line. Meanwhile the person locks the bass. The role's change is refused, and other changes stay.

**Why this priority**: this is the promise of a lock; following the locks must not weaken it.

**Independent Test**: the stand-in locks the track that its own answer changes; look at the list of changes and at the song.

**Acceptance Scenarios**:

1. **Given** a role that works on a change of a track, **When** the person locks this track before the role has ended, **Then** the change is refused in
   the session's review with the lock as the reason, also when it was the last role, and it is not offered for approval.
2. **Given** a change of another track from before the lock, **When** the review runs, **Then** it is offered for approval and can be approved.
3. **Given** a lock that is set and taken away again before the role has ended, **When** the review runs, **Then** the change is offered.

---

### User Story 3 - A lock that came and went leaves the session usable (Priority: P2)

Changes wait for approval. The person locks a track, thinks better of it and unlocks it. The changes can still be approved.

**Why this priority**: today the person has to start, and perhaps pay for, a new session although the song is the same.

**Independent Test**: lock, unlock, approve; and unlock what was locked at the start, approve.

**Acceptance Scenarios**:

1. **Given** changes that wait, **When** the person locks something and unlocks it again, **Then** each change can be approved as if nothing had
   happened, and the song has no lock afterwards.
2. **Given** a song with a lock at the start, **When** the person takes it away while changes wait, **Then** a change can be approved, and the approval
   does not bring the lock back.
3. **Given** changes that wait, **When** the person edits a note, **Then** an approval is refused as out of date, as before.

### Edge Cases

- The person locks music of the song that the session's copy does not have: the copy goes on without that lock; the song refuses at the approval.
- The stored region locks of the song become unreadable during a session: they are taken over as they are; from then on every change of the session is
  refused, because nobody can tell what is protected, and the record says so.
- Several analysis roles run at the same time: all of them get the locks from the moment when they start together.
- The person switches to another branch while the session runs: the session keeps the locks it has, as it belongs to the first branch.
- Another song takes the place of the open one while the session runs: the session keeps the locks it has.
- The person changes the music while the session runs: the later roles still get the locks; an approval is refused as out of date.
- A saved session that is opened again after a restart: its changes are tied to the exact version of the song, as before.
- An interrupted run is resumed: only for the exact version of the song, as before; from then on it follows the locks too.
- The session is cancelled: nothing is taken over any more.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before each role starts, and before the session reviews its proposals, the session's copy MUST take over the locks of the open song as
  they are at that moment: tracks, sections, chords, notes and regions, set ones and removed ones.
- **FR-002**: Taking over locks MUST change nothing else in the copy, and MUST NOT change the open song.
- **FR-003**: The request of a role MUST name the locks of the copy it works on, with the text and the limits of MG-3947.
- **FR-004**: The record of the session MUST name what is locked before the first role that works with it: once at the start when something is locked,
  and again whenever it changes. It MUST NOT give the reason that the person wrote for a region lock.
- **FR-005**: Proposals from before a change of locks MUST be judged by the new locks: one that alters locked music is refused in the review with the lock
  named, any other keeps its place.
- **FR-006**: An approval MUST be refused as out of date only when the open song differs from the version the session was prepared on in more than its
  locks.
- **FR-007**: An approved change MUST leave the locks of the open song exactly as they are at that moment.
- **FR-008**: Without a change of locks, requests MUST be byte for byte those of before; without any lock the record too.
- **FR-009**: The rules MUST be the same in a classic song and in a song folder, and for a lock that the folder has not stored yet.
- **FR-010**: Taking over locks MUST never contact an AI and MUST NOT count as a step of a role.

### Key Entities

- **Copy**: the score that the roles of a session work on.
- **Lock text**: the sentences in a request that say what is locked (MG-3947).
- **Record**: the list of what happened in the session, shown to the person.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 5 of 5 kinds of lock (track, section, chord, note, region), set and removed while a role works, the next request and the record
  tell the locks as they are.
- **SC-002**: A change of music that was locked during the role's work is offered for approval in 0 cases.
- **SC-003**: After locking and unlocking, 100 % of the waiting changes can still be approved, and the song has 0 locks more than before.
- **SC-004**: When the locks from the start of the session are used instead, the tests of SC-001 and SC-002 fail.

## Assumptions

- MG-3947 and MG-3932 are in the same batch; their lock text, their rule for counterparts and their order of approval are used.
- Only the open song gives a session its locks. A plan cannot set one.
- The number of locks a person changes during a session is small, so taking them over takes no noticeable time.

## Out of Scope

- Stopping a request that is under way because of a new lock.
- Saved sessions and interrupted runs after a restart, which keep their tie to the exact version of the song.
- Telling an AI in the song page's planning request what is locked.
- Sessions that a program starts without the studio: they have no open song beside them.
