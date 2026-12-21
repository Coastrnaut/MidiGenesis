# Feature Specification: Recovery shows the last approved take and what changed since (MG-3816)

**Feature Branch**: `feat/g-workspace-4` (group branch; spec folder `specs/3816-mg-3816-recovery-last-approved-take`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3816 (split from MG-2255, source CAP-0614; extends passed MG-498 and MG-346 without reopening them).
AC-1: last approved take and musical delta shown. Test
`backlog.cap_0614.ac05_show_last_approved_take_delta_recove` [fail: planted recovery screen where the step is skipped].

## Background

When a session did not close normally the studio asks what to do with the song. The question names technical reasons and
counts waiting tasks. It does not say which music the person last approved, nor what was played in or changed after that,
although that is what the person needs to judge the stored song.

## Clarifications

### Session 2026-12-21

Autonomous run; reversible lead defaults.

- Q: Which versions count as approved? → A: Those stored by the person's Approve, by promoting a candidate and by accepting
  part of one. Manual edits, merges and restores do not count.
- Q: On which branch is the take looked for? → A: On the branch that is opened, among its latest 1000 versions.
- Q: Where are the single notes shown? → A: Behind the question's "Show Details..." button; the counts are always visible.
- Q: How is a moved note counted? → A: As one changed note, never as one removed and one added.
- Q: Is the comparison made at every start? → A: Only when the recovery question is due.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Judge the recovered song by its music (Priority: P1)

After a crash a musician reopens the song. The recovery question names the last take that was approved, when that was, and
what has changed in the music since: how many notes were added, removed and changed, and each of these notes with its
track, bar and beat.

**Why this priority**: This is the acceptance.

**Independent Test**: `backlog.cap_0614.ac05_show_last_approved_take_delta_recove`.

**Acceptance Scenarios**:

1. **Given** a song with an approved take, then two edits, then a crash, **When** it is reopened, **Then** the recovery
   question names the take (version number, its label, date and time) and the exact counts of notes added, removed and
   changed since.
2. **Given** the same question, **When** its details are opened, **Then** every changed note is listed with track, bar,
   beat and what changed.
3. **Given** the person chose Recover, **When** the song is open, **Then** the status line names the last approved take and
   the counts too.

### User Story 2 - Honest when there is nothing to compare (Priority: P2)

**Independent Test**: The other cases of `tests/gui/test_recovery_approved_take.cpp`.

**Acceptance Scenarios**:

1. **Given** a song in which nothing was ever approved, **When** it is recovered, **Then** the question says that no
   approved take is stored, and shows no counts.
2. **Given** the approved take is the stored version, **When** the song is recovered, **Then** the question says that
   nothing has changed since.

### Edge Cases

- The approved take was undone later: it is still the last approved take; the difference shows what the undo removed.
- Only something other than notes changed (tempo, chords, a lock): the text says that no note changed and names the other
  kinds of change.
- Hundreds of changed notes: the counts are exact; the list shows the first 200 and says how many more there are.
- The take cannot be read: the question says so with the reason code; recovery works as before.
- More than 1000 versions since any approval: the text says that none is among the latest 1000 versions.
- A session that closed normally: no question and no extra reading, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The recovery question MUST name the last approved take: version number, label, and date and time of approval.
- **FR-002**: The recovery question MUST give the exact number of notes added, removed and changed between that take and the
  stored version, and name other kinds of musical change when there are any.
- **FR-003**: The question's details MUST list the changed notes with track, bar, beat and the change, at most 200, and say
  how many are not listed.
- **FR-004**: After Recover and after Open read-only the status line MUST name the take and the counts.
- **FR-005**: When there is no approved take, no change since, or the take cannot be read, the text MUST say that instead
  of showing counts.
- **FR-006**: Finding and comparing the take MUST only read; no version, task or request may change, and nothing is sent.
- **FR-007**: The choices of the question, their order, default and effect MUST stay as they are.
- **FR-008**: A song whose last session closed normally MUST open without this comparison.

### Key Entities

- **Approved take**: the newest version of the open branch that the person approved, promoted or accepted in part.
- **Difference since the take**: notes added, removed, changed; other kinds of change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The counts and the listed notes equal an independent comparison of the two versions in 100% of the test
  cases.
- **SC-002**: Opening read-only from the question leaves the stored song file byte-identical.
- **SC-003**: The person needs 0 extra steps to see the take and the counts, and 1 step to see the notes.

## Assumptions

- "Take" means a stored version that the person approved, whether it came from an assistant, a candidate or the workbench.
- The command line's recovery output is not part of this feature.
