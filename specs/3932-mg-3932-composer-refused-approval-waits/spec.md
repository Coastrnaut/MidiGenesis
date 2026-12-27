# Feature Specification: A composer change that the song refuses stays waiting

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-3932: "Composer session: a change the song refuses stays waiting for approval, never shown as approved."

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: Does a refused change get a state of its own in the list? → A: No. It is "waiting for approval" as before; the reason
  is in the status text and in the notice for AI changes. A new state would change the stored session record.
- Q: May a plan that the song refused be approved again? → A: Yes, as often as the person wants, or rejected; the session
  goes on only after one of the two succeeds.

## User Scenarios & Testing *(mandatory)*

A composer session prepares changes with AI roles or offline engines. They wait in a list until the person approves or
rejects each one. The session keeps its own record of the song it works on, and the open song is the person's. Today an
approval is written into the session's record first and only then put to the song. When the song refuses it, for a lock or
because it cannot be saved, the session already counts it as approved: it cannot be approved again, and every later change
builds on it. Changes that were paid for are lost. The studio keeps a song as a **classic song** (one project file) or as
a **song folder** (every version kept); this is so in both.

### User Story 1 - A refused change is still there (Priority: P1)

As a musician I approve a change that touches a locked track. The song refuses it and tells me which lock. The change is
still in my list, waiting.

**Why this priority**: it is the loss of paid work.

**Independent Test**: a session with staged changes over a song with a locked Lead track; approve the one that touches it.

**Acceptance Scenarios**:

1. **Given** a song folder with a locked Lead track and a session with two staged changes that do not keep it, **When** I
   approve one, **Then** the refusal names the lock, the row still waits for approval, the session record stored with the
   song says "staged", and the song has no new version.
2. **Given** the same in a classic song, **When** I approve it, **Then** the answer is the same, and the song, its undo
   steps and its unsaved mark are unchanged.
3. **Given** a plan of the lead composer that waits for approval and that the song refuses, **When** I approve it, **Then**
   the session still waits for that plan, and no further role runs.

---

### User Story 2 - The other changes stay usable (Priority: P1)

As a musician I approve another change after the refusal. It goes into the song and brings nothing of the refused one.

**Why this priority**: today every later change contains the refused one and is refused too.

**Independent Test**: after a refusal, the other prepared change is the same as before; after a refused save it is approved.

**Acceptance Scenarios**:

1. **Given** a change that the song refused, **When** I approve another one that the song takes, **Then** it is applied as
   one undo step and the song is exactly what that change was prepared to be, without anything of the refused one.
2. **Given** the refusal of story 1, **When** I unlock the track and approve the refused change again, **Then** it is not
   applied because the song changed since, the text says to review again, and the change stays in the list. (Replaced by
   amendment 003: after an unlock the change can be approved; after an edit of the music it is out of date.)
3. **Given** the refusal of story 1, **When** I reject the change, **Then** it is recorded as rejected, as before.

---

### User Story 3 - A failed save can be tried again (Priority: P2)

As a musician I approve a change while the disk is full. After making room I approve it again.

**Why this priority**: rarer, same loss. It concerns song folders: approving in a classic song changes the open song only,
and the file is saved later by the person, so a full disk cannot refuse the approval there.

**Independent Test**: let one save fail, approve twice.

**Acceptance Scenarios**:

1. **Given** a song folder whose next save fails, **When** I approve a change, **Then** the row waits, the text gives the
   reason, and the song has no new version.
2. **Given** that failure, **When** I approve the same row again, **Then** exactly one version is stored and the row says
   it was applied.

### Edge Cases

- The session's own record cannot take the approval (the change is no longer waiting, or the record is full): refused
  before the song is asked, so the song never holds a change that the session does not know as approved.
- The song took a change and the session still cannot record it (not expected, because of FR-004): the text says that the
  change is in the song and can be undone, and that the session did not record it. Nothing is applied a second time.
- The session record itself cannot be saved after a decision: said as MG-1590 defines, unchanged.
- An approval that the song accepts: same song, version author, notice and session record as before this feature.
- A session reopened from a stored song: it already asks the song first and keeps the row, and stays as it is. A change
  that touches a lock was never stored with the session, because the song folder refuses it as a candidate; after reopening
  its row cannot be approved, as today.
- The notice of an AI change that was not applied is given once per attempt, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An approval in a composer session MUST be put to the open song first. The session MUST record it as approved
  only after the song took it.
- **FR-002**: When the song refuses, for whatever reason, the change MUST keep its number, content and state "waiting for
  approval", in the list and in the session record stored with the song.
  The list MUST NOT get a new state for this.
- **FR-003**: When the song refuses, the session's own copy of the song MUST stay as it was, so that no other change
  contains the refused one.
- **FR-004**: Whether the session can take the approval MUST be known before the song is asked. An approval that the
  session would refuse MUST NOT reach the song.
- **FR-005**: The text shown after a refusal MUST name the reason that the song gave, including the lock.
- **FR-006**: After a refused save the same row MUST be approvable again, and the second approval MUST store one version.
- **FR-007**: An accepted approval MUST have the same result as before this feature in both forms of a song.
- **FR-008**: A refusal MUST NOT send any request to a provider and MUST NOT continue a session that waits for its plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the refused cases of stories 1 and 3, 100% of the refused changes are still in the list with their
  content. While the music is unchanged they can be approved again or rejected; after the music changed they can be rejected.
  (A lock that is set or taken away does not change the music: amendment 003.)
- **SC-002**: After a refusal the next accepted change differs from the song by its own content only (compared as whole
  songs).
- **SC-003**: With the old order planted (session first), the tests of stories 1, 2 and 3 fail.
- **SC-004**: The existing composer session tests pass unchanged, except where they pinned the old order.

## Assumptions

- The lock check of a classic song is MG-3931, built just before on the same branch. MG-330 and MG-1590 define the stored
  session record and its save outcome; they are used, not changed.
- The changes of a session keep the locks that the session's own plan has, not a lock set in the open song. A song with
  such a lock therefore refuses every change of the session, not only one; that another change is accepted after a refusal
  is seen with a refused save (story 3). Preparing sessions with the locks of the open song is not part of this feature.
  (Replaced by amendment 002 and MG-3947: a session starts with the locks of the open song, or not at all.)
- After an unlock the refused change is refused as out of date, because a session is tied to the version it was prepared
  on. Preparing it anew for the changed song is not part of this feature. (Replaced by amendment 003: after an unlock the
  change can be approved; after an edit of the music it is out of date.)
- Offline default, consent, no silent provider switch and no automatic resend are untouched: approving never sends
  anything by itself.
