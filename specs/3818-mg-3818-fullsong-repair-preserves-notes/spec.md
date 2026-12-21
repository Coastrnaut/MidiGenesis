# Feature Specification: Full-song repair reports changes to notes that were correct

**Feature Branch**: `feat/g-fullsong-repair`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-3818 (split from MG-1144 criterion 2: nothing notices when a repaired answer changes notes that were correct)

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: Do the wrong entries take part in the matching? → A: No. A corrected wrong note can therefore stand in for a removed correct
  note at the same start, which is then listed as changed. It is reported either way.
- Q: In which order are entries matched? → A: First all exact matches, then same track and start (nearest pitch), then same track
  and pitch (nearest start); the entry with the lower number goes first, and so does the earlier note of the repair on a tie.
- Q: How are removed and changed-note entries compared? → A: By the note id they name. The same id with other fields is changed; an
  id that is no longer named is removed.
- Q: Does a comparison that finds a change stop the repair? → A: No, it is only recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a repair did to the correct notes (Priority: P1)

A researcher reads the record of a full-song study run. For every repaired answer of a window it says which notes of the rejected
answer had no issue, and whether each of them is unchanged, changed or removed in the repaired answer.

**Why this priority**: a repair that passes the checks can still have lost good notes, and today nothing shows it.

**Independent Test**: run one window with a scripted wrong answer and a scripted repair that also changes one correct note, and
read the record.

**Acceptance Scenarios**:

1. **Given** a rejected answer with one wrong note, **When** the repair corrects only that note, **Then** the record lists every
   other note as unchanged and none as changed or removed.
2. **Given** the same rejected answer, **When** the repair also gives one correct note another pitch, **Then** the record lists
   that note as changed and says that its pitch changed.
3. **Given** the same rejected answer, **When** the repair leaves one correct note out, **Then** the record lists it as removed.
4. **Given** the same answers in the plan, plan-with-feedback and tool arms, **When** the runs end, **Then** the three records of
   the repair are equal.

---

### User Story 2 - The repair was judged against the same song (Priority: P1)

The record names the song version that the rejected and the repaired answer were checked against and says whether it was the same.

**Why this priority**: notes can only be compared when both answers were written for the same version.

**Independent Test**: read the version of both checks of a repaired window and compare it with the version the stage before
finished with.

**Acceptance Scenarios**:

1. **Given** a repaired window, **When** the run ends, **Then** the record names one song version for both answers and says that it
   was kept.

### Edge Cases

- The rejected answer is not JSON: there is nothing to compare; the next readable answer is not compared with it.
- An unreadable answer lies between two readable ones: the later one is compared with the last readable rejected answer.
- The repair only changes the order of the notes: all are unchanged.
- Two equal notes in the rejected answer and one in the repair: one is unchanged, the other removed.
- The check found more issues than it keeps: the record says so, because some notes without an issue may have been wrong too.
- The rejected answer has no patch, or no entry without an issue: the lists are empty.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every readable answer that follows a rejected readable answer of the same window MUST be compared with the last such
  answer, in every arm and in the same way.
- **FR-002**: The comparison MUST cover every entry of the rejected answer's patch (added, removed and changed notes) that no issue
  names, and put each in exactly one of three lists: unchanged, changed, removed. A changed entry MUST name the fields that differ.
- **FR-003**: An added note is unchanged when the repair has a note with the same track, start, duration, pitch and velocity. Else
  it is changed when a note of the repair that is not yet used has the same track and start, or the same track and pitch with the
  nearest start. Else it is removed. Every note of the repair is used at most once.
- **FR-004**: The record MUST name the entries by kind and number in the rejected answer, never by track name or model text.
- **FR-005**: The record MUST hold, for every check, the identity of the song version it was made against, and for every
  comparison whether both were the same.
- **FR-006**: The record MUST say when the check had more issues than it keeps.
- **FR-007**: The comparison MUST NOT change what is sent, accepted, repaired or stored in the song.
- **FR-008**: The comparison appears in the study record (the runs that already hold the per-window checks). Other runs keep their
  result as it is.
- **FR-009**: Tests MUST use scripted answers only; no provider is contacted.

### Key Entities

- **Rejected answer**: a readable answer with at least one issue.
- **Entry**: one added, removed or changed note of an answer's patch, with its number counted from 0.
- **Repair comparison**: rejected and repaired answer numbers, the three lists, the song version.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every entry of a rejected answer that no issue names is in exactly one of the three lists.
- **SC-002**: A repair that changes one correct note gives exactly one changed entry with the right number and field.
- **SC-003**: The comparisons of the three arms for the same answers are equal.
- **SC-004**: Leaving the changed note out of the record makes `fullsong.repair_preserves_notes` fail.

## Assumptions

- "Notes no issue named" is read literally: an entry is named when an issue's path points at it or into it. An issue about the
  whole answer names no entry.
- A note has no identity in an answer, so "changed" and "removed" are told apart by the rule of FR-003. Both mean that a correct
  note is no longer as it was.
- A track named by the alias the model was given and the same track named as in the song are one track. A name that is not a track
  of the song is compared as it is written.
- The report is a record, not a refusal: a repair that changes correct notes is still accepted when it passes the checks.
- Depends on MG-1144 (per-window checks). Out of scope: MG-3817, MG-3819.
