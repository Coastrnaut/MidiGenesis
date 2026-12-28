# Feature Specification: An approval names only the draft that belongs to it

**Feature Branch**: `feat/mg-4319-4448-no-answer-lost`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4319. The record of an approval may name only the draft that was made for the approved change. Research's sentences AC-1 to
AC-3 (JPEND batch RR, 2026-12-25), and the lead's order of 2026-12-25: the same fault can lose a paid answer.

## What was found

An interrupted run is resumed and gives its changes the same short ids again (s1, s2, ...). The studio looked for a stored draft by that id
alone when the song had changed during the run, or when the new draft could not be stored. Then:

- the new answer counted as stored although only the older draft was; closing the window warned of nothing, and after a restart the answer
  was gone;
- the record of the approval named the older draft.

"Edited" compared the whole stored content, so a lock that was set in between counted as an edit of the music.

MG-4749 stores each answer of a resumed run as it arrives. That covers the normal case. What was left is a store that fails, and
the record of the approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new answer never counts as saved because of an older draft (Priority: P1)

A person resumes an interrupted run. The model answers with other notes than before the interruption, and the song can't take the new draft
at that moment.

**Why this priority**: The answer can be paid for, and it was lost without a word.

**Independent Test**: Resume a run whose record holds an older draft with other notes under the same id, while the song refuses new drafts.

**Acceptance Scenarios**:

1. **Given** the new answer could not be stored, **When** the run has ended, **Then** the answer counts as not saved and closing the window asks.
2. **Given** the same, **When** the song takes drafts again and is saved, **Then** the new answer is stored as its own draft, and after closing
   and opening the song the session shows the new notes.
3. **Given** the person changed the song while the run went on, **When** the song takes drafts again, **Then** scenario 2 holds as well.

### User Story 2 - The record of an approval names the right draft or none (Priority: P2)

A person approves a change and later looks up which draft the version came from.

**Why this priority**: The music is right in any case, but the record tells who wrote it.

**Independent Test**: Approve a change with its own stored draft, with none that can be stored, and with an older one under its id.

**Acceptance Scenarios**:

1. **Given** a stored draft of this change, **When** it is approved, **Then** the version names that draft, also when a lock was set and taken
   away since.
2. **Given** the change has no stored draft and the song takes drafts again, **When** it is approved, **Then** the draft is stored first and named.
3. **Given** the draft still can't be stored, **When** the change is approved, **Then** the approval goes on and the version names no draft.
4. **Given** only an older draft with other notes has its id, **When** the change is approved, **Then** that draft is not named.

### User Story 3 - "Edited" speaks of the music (Priority: P3)

A person reads the history and wants to know whether an approved version is the AI's draft or was changed.

**Why this priority**: Wrong information, but nothing is lost.

**Independent Test**: Approve a draft with one more lock, a part of a draft, and a draft with one note changed; read `edited` of each.

**Acceptance Scenarios**:

1. **Given** the approved version has the draft's music and another lock, **When** it is looked up, **Then** `edited` is no.
2. **Given** a part of the draft was accepted, or one note differs, **When** it is looked up, **Then** `edited` is yes.
3. **Given** the two differ in something and one of them can't be read, **When** it is looked up, **Then** `edited` is left out.

### Edge Cases

- A lock was set during or after the run: the stored draft still belongs to the change, because the music is the same. No second draft is made
  when the song has moved on.
- A stored draft from an earlier version of the studio has no role: its music alone decides.
- The version that the run was made from isn't known any more: an older draft with other music is dropped, and the change counts as not saved.
- A run that was resumed and interrupted again before it reached a role: the drafts of the roles it did not reach stay as versions in the
  song, but the session's list doesn't show them. This is as before and not part of this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A stored draft MUST stand for a change only when role, summary and music are the same; locks and the song's copy of the plan
  text are left aside. A record without a role MUST be judged by its music alone.
- **FR-002**: A change whose own draft isn't stored MUST count as not saved until it is: closing the window asks, and each save of the song
  tries again. An older draft under its id MUST NOT count.
- **FR-003**: The new draft MUST be stored also when the song has moved on during the run, on the version that the run was made from.
- **FR-004**: After closing and opening the song, the session MUST show the stored draft of the new answer, never an older draft under its name.
- **FR-005**: The record of an approval MUST name a stored draft only when it stands for the approved change (FR-001). Otherwise the change MUST be
  stored first and that draft named. If it can't be stored, the approval MUST go on and name none.
- **FR-006**: Every stored draft of the session MUST keep the change's id, role, summary and status with it.
- **FR-007**: `edited` MUST be yes exactly when the music of the approved version differs from that of its draft. It MUST be worked out when the
  version is read; no stored record changes. When the stored contents differ and one can't be read, `edited` MUST be left out.
- **FR-008**: The release notes MUST say that older approvals that differ only in locks change from yes to no in `studio revision show` and
  `studio history list`.

### Key Entities

- **Change**: what one role proposes in a run: id, role, summary, music.
- **Stored draft**: a version of the song that holds a change before it is approved.
- **Record of an approval**: which draft the approved version came from, and whether the music was edited.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested resumed runs whose new draft can't be stored, the answer counts as not saved.
- **SC-002**: After the song takes drafts again, 100% of these answers are there after closing and opening the song, with the notes shown before.
- **SC-003**: 0 tested approvals name a draft with other music; every approval whose draft is stored names it.
- **SC-004**: A difference only in locks gives `edited` no in 100% of the tested cases.
- **SC-005**: The tests fail with each of these faults put back, one at a time: a draft with the id is enough, the draft is named by its id
  alone, the stored contents decide about `edited`, the change is not stored first, a record without a role counts as another role.

## Assumptions

- MG-4749 is joined first: it stores each answer of a resumed run as it arrives, and offers Resume only for the same song.
- MG-4147 (passed) keeps its rule that every approval of a stored draft names it. Its spec folder is not changed.
- The owner sees no new sentence in the window; the existing texts of MG-4399 say what isn't saved.
- The text for the release notes: "`edited` in `studio revision show` and `studio history list` now looks at the music only: a lock alone no longer
  counts as an edit. Older approvals that differ from their draft only in locks now show no instead of yes."
