# Feature Specification: Accept the candidate and Accept part say when the branch changed after the window showed it

**Feature Branch**: `feat/mg-5370-accepts-say-branch-changed`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5370: "The A/B page's **Accept the candidate...** and the decisions window's **Accept part** say when the branch changed and ask as MG-5350 does." Both store into the active
branch as it is stored now. When another program changed it after the studio last showed it, nobody tells the person. The independent reader of MG-5350 found the two (N1 of that report).

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: Does Accept the candidate get a second question? → A: No. It always asks "Accept candidate ... into ...?" already. The changed places stand at the top of that question.
- Q: Accept part asks nothing today. Does it now ask each time? → A: No, only when the branch changed. The person has just looked at the preview.
- Q: The branch gets a new version after **Preview part**. Today Accept part is refused then. What now? → A: The preview is made again. When it takes the same changes and the question can name what
  changed, that is asked at once. When not, nothing is stored; the new preview is shown and the person presses **Accept part** again. That is also so after an edit of the person's own:
  the result is another one than the preview promised, and no question would say it.
- Q: Which version counts as seen in the decisions window, the one at Preview or the one at the press of Accept part? → A: The one the studio shows at the press. This window stays open beside the
  studio while the person goes on editing. With the version at Preview, their own edits would be named as somebody else's change.
- Q: Other ways to accept (the inbox, the composer session, Proof E)? → A: Not covered. They accept a stored draft for exactly one version of the branch and refuse when it moved.
  Also not covered, for the same reason: **Apply** in the Kept candidates tab and **Apply** in the AI verbs panel. Both store into the song, but refuse (`candidate.stale`) as soon as the song is another one
  than the candidate was made on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accept the candidate names the changed branch first (Priority: P1)

A person compares a candidate on the A/B page. Meanwhile another program stores a new version of the active branch; the studio still shows the old one. The person presses
**Accept the candidate...**. The question first says that the branch changed and what changed.

**Why this priority**: a whole candidate goes into a branch the person never saw in this state.

**Independent Test**: open a candidate in the compare window, let another writer change one note of the branch, press the button.

**Acceptance Scenarios**:

1. **Given** another writer changed the active branch, **When** the person presses **Accept the candidate...**, **Then** the question names the changed places (track and bars) above today's text, No is the
   default answer, and nothing is stored yet.
2. **Given** that question, **When** the person says yes, **Then** the candidate's change and the other writer's change are both in the branch.
3. **Given** that question, **When** the person says No or presses Escape, **Then** the branch is as it was, the page says so, and the studio shows the branch as it is now; the next press names no change.

---

### User Story 2 - Accept part names the changed branch first (Priority: P1)

The same with **Preview part** and **Accept part** in the candidate decisions window.

**Why this priority**: today this way asks nothing at all.

**Independent Test**: let another writer change one note of the branch, preview a part of a candidate and accept it.

**Acceptance Scenarios**:

1. **Given** another writer changed the active branch, **When** the person presses **Accept part**, **Then** a question names the changed places, No is the default answer, and nothing is stored yet.
2. **Given** that question, **When** the person says yes, **Then** the part and the other writer's change are both in the branch.
3. **Given** that question, **When** the person says No or presses Escape, **Then** the branch is as it was, the window says so, and the studio shows the branch as it is now. **When** they press
   **Accept part** again, **Then** the part is stored without a question.

---

### User Story 3 - The branch changes while the person decides (Priority: P2)

A yes counts only for the version the question was about.

**Why this priority**: today this ends in a refusal that doesn't say what changed.

**Independent Test**: let another writer store while the question is open, or between Preview part and Accept part.

**Acceptance Scenarios**:

1. **Given** the question of either way is open, **When** the branch changes again and the person says yes, **Then** nothing is stored and the question comes again with the newer change only.
2. **Given** a preview, **When** another writer changes something else in the branch before **Accept part**, **Then** the preview is made again and the change is asked.
3. **Given** a preview, **When** the new version makes the part unsafe or changes what it takes, **Then** nothing is stored, no question comes, and the window shows the new preview and says that it was made again.

---

### User Story 4 - Nothing changed, nothing more asked (Priority: P2)

**Why this priority**: a question that comes without need is soon answered without reading.

**Independent Test**: both ways on an unchanged branch, and on one with new versions but the same content.

**Acceptance Scenarios**:

1. **Given** the branch is as the studio shows it, **When** the person uses either way, **Then** Accept the candidate asks today's question with today's words and Accept part asks nothing.
2. **Given** new versions with the same content, before or after the preview, **When** the person uses either way, **Then** no change is named and the part is stored.

### Edge Cases

- An edit of the person that isn't stored yet: it is stored first and never named as a change. When it can't be stored, today's refusal comes and nothing is asked.
- An edit of the person after the preview, stored or not: the preview is made again and shown; nothing is stored until the next press (as today, but without a second press of Preview part).
- Very many changes: the first 12 places and the number of the others, as in MG-5350.
- The candidate conflicts with the newer branch, or nothing of it is new: today's refusal, no question.
- The window with the question is closed, or another song or branch is opened meanwhile: nothing is stored.
- The song is open for reading only: both buttons are off, as today; when the acceptance is reached all the same, today's refusal comes.
- The studio can't show the new version after a No (it can't be read): the page says only that nothing was stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before **Accept the candidate...** or **Accept part** stores anything, the studio MUST compare the active branch as stored with the version seen (Key Entities).
- **FR-002**: When the content differs, the person MUST be asked first, with No as the default answer and for Escape, and with the changed places in the words and with the limit of 12 of MG-5350.
- **FR-003**: A yes MUST count only for the version that the question was about. When the branch has changed again at the time of the store, nothing is stored and the newer change is asked in its turn.
- **FR-004**: A preview of a part that was made on an older version MUST be made again before anything is stored. The part may be stored or asked about in the same press only when the new preview is safe,
  and either its result is the same as before or it takes the same changes and the question names what changed in the branch. Otherwise nothing is stored until the person has pressed **Accept part** again.
- **FR-005**: After a No, no branch has a new version, but for an edit of the person that was stored at the press. The place where the person pressed says that nothing was stored, and the studio shows the
  branch as it is now.
- **FR-006**: When the content is the same, no change is named. The person's own edit is never named as a change.
- **FR-007**: Today's other rules stay: conflicts and unsafe parts, locks, "Another song or branch was opened meanwhile", one new version for each acceptance, the candidate itself unchanged.
- **FR-008**: The feature sends nothing and stores nothing beyond what the person said yes to.

### Key Entities

- **The version seen**: the version of the active branch that the studio shows at the press, after a waiting edit of the person is stored; within the same press, after a yes, the version the yes was about.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested cases with a branch changed by another writer, no version is stored before a yes to a question that names the change.
- **SC-002**: After a No, no branch has a new version, but for an edit of the person that was stored at the press.
- **SC-003**: After a yes, both the other writer's change and the accepted change are in the branch, in exactly one new version.
- **SC-004**: With an unchanged branch the number of questions is the same as before: one for Accept the candidate, none for Accept part.

## Assumptions

- MG-5350 (the changed places, the sentence and the limit) is the base and joins with or before this feature.
- When the branch changes again after a yes and the new preview differs, the next question names all changes since the version the studio shows, also those of the first yes. They are named twice rather than not at all.
- In the studio this replaces a stated behaviour of two finished features: a part (MG-508) or a whole candidate (MG-1382) that met a newer version was refused as stale. Now the newer change is asked about. The refusal
  below the studio stays: the song service still never stores a result that was prepared on an older version. The older test `acceptKeepsLocksAndNewerEdits` in tests/gui/test_ab_audition.cpp follows the new rule.
- The new words wait for the owner's yes before they are pushed.
