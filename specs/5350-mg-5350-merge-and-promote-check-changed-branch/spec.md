# Feature Specification: Merge from branch and Promote candidate say when the branch changed after the person saw it

**Feature Branch**: `feat/mg-5350-promote-says-main-changed`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5350: "Merge from branch and Promote candidate say when main changed after the person saw it." Both commands prepare the merge against
the active branch as it is stored now and never compare it with the version the window shows. They follow the rule that MG-5308 gave to Promote draft.

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: Only main, or every branch? → A: The active branch, whichever it is. Both commands store into it, and a draft that another writer changed is no less a surprise.
- Q: When does Merge from branch ask, at **Prepare merge** or at **Merge**? → A: At **Merge**. Preparing stores nothing, and the answer must fit the version that is stored on.
- Q: Does Promote candidate get a second question? → A: No. It already asks "Accept them into branch ...?". The changed places stand at the top of that same question.
- Q: The branch changes after **Prepare merge**. Today **Merge** is refused then. What now? → A: The window prepares the merge again. When the rows with choices and the
  changes taken are the same, the changed places are asked at once. When they differ, nothing is stored, and the person looks at the new rows and presses **Merge** again.
- Q: **Keep as a named alternative**? → A: Not covered. It stores a new branch and leaves the active one as it is.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Merge from branch names the changed branch first (Priority: P1)

A person works in the studio on a branch. Another program, or another part of the studio, stores a new version of that branch. The window still
shows the old one. The person opens **Edit > Merge from branch...**, prepares and presses **Merge**. The studio says that the branch changed, names what
changed and asks whether to merge into it as it is now.

**Why this priority**: today the merge goes into a branch the person never saw in this state. No note is lost, but nobody decided on the result.

**Independent Test**: open a song, let another writer change one note of the active branch, then merge another branch in the real window.

**Acceptance Scenarios**:

1. **Given** another writer stored a new version of the active branch, **When** the person presses **Merge**, **Then** a question names the changed places
   (track and bars), No is the default answer, and nothing is stored yet.
2. **Given** that question, **When** the person says yes, **Then** the merge is stored and the other writer's change is still in the branch.
3. **Given** that question, **When** the person says No or presses Escape, **Then** the branch is as it was, the merge window stays open and says so, and the
   studio shows the branch as it is now.
4. **Given** the person said No, **When** they press **Merge** again and nothing else changed, **Then** the question doesn't come again and the merge is stored.

---

### User Story 2 - Promote candidate names the changed branch first (Priority: P1)

The same with **Edit > Promote candidate...** and "Stage into the active branch".

**Why this priority**: the same surprise, by the other command.

**Independent Test**: save a candidate, let another writer change the active branch, then promote the candidate in the real window.

**Acceptance Scenarios**:

1. **Given** another writer stored a new version of the active branch, **When** the person stages a candidate into it, **Then** the question that asks to accept
   the changes also names the changed places, No is the default answer, and nothing is stored yet.
2. **Given** that question, **When** the person says yes, **Then** the candidate's change and the other writer's change are both in the branch.
3. **Given** that question, **When** the person says No or presses Escape, **Then** the branch is as it was, the status line says so, and the studio shows the
   branch as it is now.

---

### User Story 3 - The branch changes while the person decides (Priority: P2)

A yes counts only for the version the question was about.

**Why this priority**: today this ends in a refusal that doesn't say what changed.

**Independent Test**: let another writer store while the question is open, then answer yes.

**Acceptance Scenarios**:

1. **Given** the question of either command is open, **When** the branch changes again and the person says yes, **Then** nothing is stored and the question comes
   again with the newer change only.
2. **Given** a prepared merge, **When** the branch changes before the person presses **Merge**, **Then** the merge is prepared again and the change is asked.
3. **Given** the newer change brings another conflict into a prepared merge, **When** the person says yes, **Then** nothing is stored, the window shows the new rows
   (choices already made for rows that stayed the same are kept) and says that the merge was prepared again. **When** they press **Merge**, **Then** the newer change is asked.

---

### User Story 4 - Nothing changed, nothing asked (Priority: P2)

**Why this priority**: a question that comes without need is soon answered without reading.

**Independent Test**: both commands on an unchanged branch, and on one with new versions but the same content.

**Acceptance Scenarios**:

1. **Given** the branch is as the window shows it, **When** the person uses either command, **Then** only the questions of today come.
2. **Given** the branch has new versions with the same content, **When** the person uses either command, **Then** no change is named.

### Edge Cases

- An edit of the person that isn't stored yet: it is stored first and is never named as a change. When another writer changed the branch, it can't be
  stored; then nothing is merged or promoted, the edit stays and the reason is said (as today).
- Very many changes: the question names the first 12 places and the number of the others, as for Promote draft.
- After the newer change there is nothing left to take, or the merge can't be prepared: nothing is stored and the window says so.
- The newer change conflicts with the candidate: the refusal of today, with the number of places; nothing is stored.
- The branch goes on changing: each change is asked; every No ends it. Neither command tries again without the person's yes.
- The song is open for reading only: the refusal of today, no question about a change before it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before **Merge** (in Merge from branch) or "Stage into the active branch" (in Promote candidate) stores anything, the studio MUST compare the active branch as stored
  with the version seen (Key Entities).
- **FR-002**: When the content differs, it MUST ask first, with No as the default answer and for Escape, and name the changed places in the same words and with the same limit of 12 as Promote draft.
- **FR-003**: A yes MUST count only for the version that the question was about. When the branch has changed again at the time of the store, nothing is stored and the newer change is
  asked in its turn.
- **FR-004**: A merge that was prepared on an older version MUST be prepared again before it is stored. When its rows with choices or the changes it takes are then different, or the
  branch it takes from has a new version too (then the same change can hold another value), nothing is stored until the person has pressed **Merge** again; choices for rows that stayed the same are kept.
- **FR-005**: After a No, the active branch and the other branches MUST be unchanged, but for an edit of the person that was stored at the press. The studio says that nothing was merged or promoted, and it
  shows the branch as it is now.
- **FR-006**: When the content is the same, no change is named and no new question comes. The person's own edit is never named as a change.
- **FR-007**: The other rules of both commands stay: conflicts, locks, places left out, new numbers, and the note about chords that changed since the draft.
- **FR-008**: The feature sends nothing and stores nothing beyond what the person said yes to.

### Key Entities

- **The version seen**: the version of the active branch that the studio showed when the person first pressed **Prepare merge** (for Promote candidate: when the command starts), or, after
  a yes, the version that the yes was about. When an edit of the person waited to be stored at Prepare, it is the version shown after that edit is stored.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested cases with a branch changed by another writer, no version is stored before a yes to a question that names the change.
- **SC-002**: After a No, no branch has a new version, but for an edit of the person that was stored at the press.
- **SC-003**: After a yes, both the other writer's change and the merged or promoted change are in the branch.
- **SC-004**: With an unchanged branch the number of questions is the same as before this feature.

## Assumptions

- MG-5308 (the words for changed places, and the same rule for Promote draft) is the base and joins with or before this feature.
- Scope: the two menu commands. Not covered are **Accept the candidate...** on the compare window's A/B page and **Accept part** in the candidate decisions window: both merge into the
  branch as it is stored, lose nothing and refuse conflicts, but don't say that it changed (MG-5370 makes them ask in the same way). The compare window's Promote candidate button only
  opens the decisions window. The command line and the tools for a connected assistant already need the reviewed version of the branch.
- "Saw" means that the window showed that version. The studio can't know whether the person looked.
- The new words (W25 to W28 in the list for the owner) wait for the owner's yes before they are pushed.
