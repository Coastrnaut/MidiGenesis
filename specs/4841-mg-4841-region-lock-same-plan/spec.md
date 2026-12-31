# Feature Specification: An unchanged plan works over every lock

**Feature Branch**: `feat/mg-4818-song-data-kept` (ledger id MG-4841, spec folder `specs/4841-mg-4841-region-lock-same-plan`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4841; research run R284: `studio plan apply` on a song with a region lock was refused even with an unchanged plan
("lock changes need kind lock_change"), and no lock was named.

## Background

R284 ran a build from before 2026-12-22. There the plan was compiled without the song under it when the only lock was a region
lock, so the lock was lost and the song folder refused. MG-3933 closed this for the case it was found with. No test applies the
same plan again over each kind of lock through the command. One refusal still names no lock: when the lock moves between two
parts of the same name.

## Clarifications

### Session 2026-12-25 (decided by documented default)

- Q: What may an unchanged plan answer when the song is already exactly what the plan makes? → A: as today, that nothing changes;
  the locks stay and nothing is written.
- Q: Must every note keep its number when the same plan is applied again? → A: only the locked notes and the notes of a locked
  track. A compile gives the other notes new numbers (MG-3558); they sound as before. (Added 2026-12-31: the first test asked for
  every number.)
- Q: What does a refusal say when a lock is only set or only taken off on one of two parts of one name? → A: the same as for a
  lock that moves: the part's name with its id or its bar, never the shared name alone. (Added 2026-12-31.)
- Q: Does the refusal keep its code and first words? → A: yes; the names are added after them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same plan again (Priority: P1)

A person locks something and applies the plan the song came from once more.

**Why this priority**: the lock made the plan command useless.

**Independent Test**: for each kind of lock, apply the plan of the song again with the command.

**Acceptance Scenarios**:

1. **Given** a song made from a plan, with a lock on a track, a note, a chord, a section, or bars (all, edit only, time only),
   **When** `studio plan apply` applies the same plan with the same seed, **Then** it isn't refused because of a lock, and
   the locks and the locked notes are as before.

---

### User Story 2 - A refusal names the lock (Priority: P2)

**Why this priority**: without the name the person can't act.

**Independent Test**: a step that changes a lock without being a lock change, for each kind of lock.

**Acceptance Scenarios**:

1. **Given** a song with any lock, **When** a step that may not change locks drops or adds one, **Then** the refusal names the lock.
2. **Given** two parts of the same name, one locked, **When** such a step moves the lock to the other, **Then** the refusal names
   both parts so that they can be told apart.
3. **Given** two parts of the same name, **When** such a step sets or clears the lock of one of them, **Then** the refusal names
   that one so that it can be told from the other.

### Edge Cases

- The plan declares locks itself: unchanged, they become a lock change of their own.
- Region locks that can't be read: every plan stays refused and the lock is named, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Applying the song's own plan again MUST NOT be refused because of a lock, for every kind of lock.
- **FR-002**: After FR-001 every lock MUST be as it was, and every locked note too.
- **FR-003**: Every refusal of a lock change MUST name at least one lock, and parts of the same name MUST be told apart.
- **FR-004**: The code and the first words of the refusal MUST stay.
- **FR-005**: The fault of R284 MUST turn a test red when it is planted.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 refusals because of a lock over all kinds of lock with an unchanged plan.
- **SC-002**: 0 refusals of a lock change without a name.

## Assumptions

- MG-3933's feature folder is closed; this id adds the proof and the missing name.
