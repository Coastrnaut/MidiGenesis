# Feature Specification: Composer session starts with the locks of the open song, or refuses before any request

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger entry MG-3947 (lead decision of 2026-12-22 on a finding of the MG-3931 and MG-3932 build): "The session starts
with the locks of the open song in its starting score, and its roles are told what is locked. Where the session's plan
cannot be compiled over a lock, the session refuses to start, before any request, and names the lock and what the person can
do."

## Background

A composer session works on a score of its own, made from its own plan. Today that score knows nothing of the locks of the
open song. Every change the session prepares is a whole song without those locks, so the open song refuses every one of them
when the person approves it. With an AI connection the person has paid for all of them by then. This is so in song folders
today, and MG-3931 brings the same rule to classic songs. Both must reach main in one batch.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Which locks does a session know, those at its start or also those set later? → A: Those at its start. A later lock counts
  when a change is approved. MG-4044, in the same batch, lets the roles that still have to run know it too.
- Q: What happens to a waiting change when a lock was added and also a note was changed? → A: It is out of date, as today. Only
  a song that differs by its locks and nothing else is accepted (added locks here, cleared ones since MG-4044).
- Q: What does the message say when the plan has an error that has nothing to do with a lock? → A: What it says today. The
  sentence on locks is only for a lock that is in the way.
- Q: What happens when an interrupted run is resumed and the song has a lock that the plan cannot keep? → A: The run does not
  start and its record stays as it is. This can only be a run from before this feature: a run is resumed on exactly the version
  of the song it started on.
- Q: Does the lock text name the reason that the person wrote for a region lock? → A: No. The reason is the person's own note
  and the role does not need it. The refusal message on screen does show it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A session over a song with locks gives changes that can be used (Priority: P1)

A person has locked the part of the song that is finished and starts a session from the plan of that song. The session knows
the locks, leaves the locked music alone, and its other changes can be approved.

**Why this priority**: without it a paid session over a locked song yields nothing at all.

**Independent Test**: lock one track of a song made from a plan, run a session with the practice provider from that plan,
approve a change to another track, and compare the locked track before and after.

**Acceptance Scenarios**:

1. **Given** an open song with a locked track, **When** a session starts from the plan of the song, **Then** the starting
   score of the session has the same locked track with the same notes, and every role request says that the track is locked.
2. **Given** the same with a locked section, and with a region lock, **When** the session starts, **Then** the same holds for
   the section and for the region.
3. **Given** a finished session of scenario 1 or 2, **When** the person approves a change to unlocked music, **Then** the
   song takes it, and the locked music and the locks are as before.
4. **Given** scenarios 1 to 3, **When** they are run in a classic song and in a song folder, **Then** the outcome is the same.

---

### User Story 2 - A session that cannot keep a lock costs nothing (Priority: P1)

A person starts a session whose plan does not contain what is locked, for example a session from a brief. The session does not
start. No request is sent, and the message says which lock is in the way and what the person can do.

**Why this priority**: the person must not pay for changes that the song is certain to refuse.

**Independent Test**: lock a track, start a session from a brief with a counting practice provider, and read the message and
the count.

**Acceptance Scenarios**:

1. **Given** a song with a locked track that the session's plan lacks, **When** the person starts the session, **Then** it does
   not start, the provider has received zero requests, and the message names the track.
2. **Given** a song with a locked section or a region lock that the session's plan would change, **When** the person starts the
   session, **Then** the same holds and the message names the section or the region with its reason.
3. **Given** any refusal of this story, **When** the person reads the message, **Then** it names both ways on: unlock it, or
   start from a plan of the open song.
4. **Given** a refusal of this story, **When** a session was already listed in the panel, **Then** that session, its waiting
   changes and the song are as before.

---

### User Story 3 - A lock set during the session stops only what it protects (Priority: P2)

While a session runs, or while its changes wait, the person locks something in the open song. A change that would alter it is
refused. A change that leaves it alone can still be approved.

**Why this priority**: a lock is a small protective act. It must not throw away the rest of a paid session.

**Independent Test**: start a session over a song without locks, lock one track, then approve a change that alters this track
and one that does not.

**Acceptance Scenarios**:

1. **Given** a session with two waiting changes, **When** the person locks a track that only the first one alters and approves
   the first, **Then** it is refused, the message names the lock, and the change keeps waiting.
2. **Given** scenario 1, **When** the person approves the second change, **Then** the song takes it, and the new lock is still
   in the song.
3. **Given** scenario 2, **When** a further change that alters the locked track is approved, **Then** it is refused as in
   scenario 1.
4. **Given** a waiting change, **When** the person changes a note instead, **Then** the change is refused as out of date, as
   today. (A cleared lock did the same until MG-4044.)

---

### User Story 4 - Songs without locks are untouched (Priority: P1)

A person without locks notices nothing of this feature. Recorded sessions can still be replayed.

**Why this priority**: recorded and replayed sessions compare request bytes.

**Independent Test**: run the same session over a song without locks before and after the change and compare the requests.

**Acceptance Scenarios**:

1. **Given** an open song without locks, **When** a session runs, **Then** every request has the same bytes as before this
   feature.

### Edge Cases

- The song has several locks and the plan breaks one of them: the message names those it breaks.
- The plan has another tempo, metre or resolution than the locked song, so it cannot be compiled over it at all: the session
  does not start, and the message names the locks of the song.
- The plan has an error of its own: the message is the one of today, whether or not the song has locks.
- The stored region locks of the song cannot be read: the session does not start, as nobody can tell what is protected.
- A track name is withheld from the provider by the privacy setting: the lock text uses the same stand-in name as the rest of
  the request.
- The song has very many locks: the lock text has a fixed greatest length and ends by saying how many more there are.
- An interrupted run is resumed over a lock that its plan cannot keep: it does not start, and its record stays as it is.
- A song folder that stores the waiting changes: after a lock was set during the session and another change was approved, the
  waiting changes that keep the lock are stored as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the open song has a lock (track, section, region, chord or note), a session, whether it starts from a
  brief, from a plan or is resumed, MUST build its starting score from its plan over the open song, so that the score has the
  locked music and the locks of the open song.
- **FR-002**: When that score cannot be made, or would alter locked music, the session MUST NOT start, MUST NOT send a
  request and MUST NOT ask for consent to use a provider.
- **FR-003**: The message of FR-002 MUST name the lock or locks in the way and both ways on: unlock it, or start from a plan of
  the open song.
- **FR-004**: A refusal of FR-002 MUST leave the open song, a session already listed, its stored record and an interrupted run
  that can be resumed unchanged.
- **FR-005**: Every request that a role of the session sends MUST say what is locked in the score the role works on: tracks,
  sections, regions with their bars, chords and single notes, and that locked music may not be changed. The text MUST NOT be
  longer than 1500 characters, and MUST NOT give the reason that the person wrote for a region lock. When it does not all fit, tracks come first, then sections, regions, chords and
  single notes, and the text ends with how many are left out.
- **FR-006**: The text of FR-005 MUST pass the same privacy step as the rest of the request.
- **FR-007**: A session over a song without locks MUST send the same request bytes as before.
- **FR-008**: When the open song differs from the version the session was prepared on only by locks that were added, an approval
  MUST be put to the song with those locks: a change that alters what they protect is refused with the lock named and keeps
  waiting; any other change is taken, and the added locks stay in the song.
- **FR-009**: Any difference between the open song and that version in more than its locks MUST be refused as out of date, as
  today. MG-4044 replaces the first wording, by which a cleared lock counted as such a difference.
- **FR-010**: The rules MUST be the same in a classic song and in a song folder.

### Key Entities

- **Starting score**: the song a session works on, made from the session's plan.
- **Lock text**: the sentences in a request that say what is locked.
- **Added lock**: a lock of the open song that it did not have when the session was prepared, or when its last change was
  approved.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a locked track, a locked section and a region lock, in a classic song and in a song folder (6 cases), at
  least one change of the session is approved, and the locked music is the same note for note.
- **SC-002**: A session that does not start sends 0 requests, in each of the cases of story 2.
- **SC-003**: For a song without locks 100% of the request bytes are as before.
- **SC-004**: After a lock is set during a session, 0 of the waiting changes that alter it are taken, and a waiting change that
  keeps it is taken.
- **SC-005**: A planted session that starts without the locks of the song is caught by the tests.

## Assumptions

- The plan of the open song makes the locked music again only where it is copied from the song, so building over the song is
  the only way in which a session can keep a lock. This follows how plans are applied to a song with locks (MG-3558, MG-3933).
- A session from a brief starts from a small plan of its own that has none of the person's tracks. Over a song with a locked
  track it therefore refuses. The lead accepted this on 2026-12-22. Offering the plan of the open song at that point is
  not part of this feature; MG-4045, in the same batch, does it.
- Locks that are set during a session are honoured at approval. By this feature alone, the roles that still have to run are told
  the locks the session started with, and a session is out of date after a lock was set and cleared again. MG-4044, in the same
  batch, replaces both.

## Out of Scope

- The planning request of the AI song page, which comes before the session. Over a song with locks it is still sent, and paid
  for, before the session can refuse. MG-4043, in the same batch, asks before that request.
- Sessions outside the studio, which have no open song.
- Reopened sessions: their stored changes are bound to one version of the song, as today.
