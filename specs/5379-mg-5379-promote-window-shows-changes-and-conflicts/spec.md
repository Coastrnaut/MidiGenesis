# Feature Specification: Promote candidate shows the changed notes, their places and the conflicts before the choice (MG-5379)

**Feature Branch**: `feat/night-group-2-ways`

**Created**: 2026-12-31

**Status**: Draft

**Input**: User description: "MG-5379: the way in for MG-3025. Edit > Promote candidate shows the changed notes with bar, beat and
length before and after, and the conflicts with the active branch, before the person chooses how to promote."

**Builds on**: MG-3025 (the preview, a library part; recorded together with this, ruling 581), MG-5350 (a branch that another writer changed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the change before choosing (Priority: P1)

The musician chooses Promote candidate and picks a candidate. The window that asks how to promote it now shows above the
buttons which notes the candidate changes, where each one is and how long, before and after, and which places conflict
with the active branch and why.

**Why this priority**: Today the window gives a number, and the person decides without seeing what changes.

**Independent Test**: The real window, with a candidate that moves, lengthens, changes and removes a note; the text is compared with one written by hand.

**Acceptance Scenarios**:

1. **Given** a candidate, **When** the person is asked how to promote it, **Then** every changed note stands there with part, bar, beat and length before and after.
2. **Given** a conflict with the active branch, **When** the list is shown, **Then** it names the item, its place and the reason, and it lists exactly what stops the promotion.
3. **Given** that the conflicts could not be checked, **When** the list is shown, **Then** it says so with the code and never that there are none.

---

### User Story 2 - Nothing happens by accident (Priority: P1)

The person reads the list, also with the keyboard alone or a screen reader, and presses Enter or Esc.

**Why this priority**: The window stands between a draft and the song.

**Independent Test**: Enter and Esc from the list and from each button; then the versions and branches of the song are counted.

**Acceptance Scenarios**:

1. **Given** the open window, **When** the person presses Enter or Esc, **Then** nothing is promoted or stored, whatever has the focus.
2. **Given** a list longer than the window, **When** the person uses the keyboard, **Then** it scrolls, and Tab goes on to the buttons; Space presses one.

---

### User Story 3 - The branch moves on (Priority: P1)

Another program changes the active branch while the person reads.

**Why this priority**: The person's choice was made for another state of the song.

**Independent Test**: A second writer stores a version while the window is open: once a conflicting note, once another note.

**Acceptance Scenarios**:

1. **Given** that the branch changed after the list was made, **When** the person chooses to promote into it, **Then** nothing is stored; the list is made again and shown with a sentence that says so.
2. **Given** that the change makes a conflict, **When** the new list is shown, **Then** the conflict stands in it.
3. **Given** that the change makes none, **When** the person goes on, **Then** the question of MG-5350 names the other writer's change before anything is stored.

### Edge Cases

- The person's own edits aren't stored yet: they are stored after the choice, as today; the branch then has a newer version, so the list is made again and says why. After Cancel
  the window says that these edits were saved and nothing else was changed.
- The candidate is the last of several versions of a draft: the list has the changes of all of them, because the promotion takes them all.
- An older program took only a part of the draft and didn't record what it left out: the list says that it may be incomplete.
- The versions can't be read: the window says why there is no list; the promotion's own checks stay.
- A note that goes to another part: both parts are named. A bar with another metre: the beat is that metre's beat.
- Changes that are no notes (chords, sections, parts, locks, settings) are counted.
- The way is given by the program and not asked (tests, no window for a person): as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the choice how to promote, the window MUST show every changed note with its part and with bar, beat and length before and after, or as new or removed (AC-1). The changes are those since the last version that the candidate and the branch share, not only those of the draft's last version. When an older
  program recorded a limited merge of the draft as a whole one, the promotion also takes what that merge left behind; the list can lack it, so it MUST say that it may be incomplete, and nothing is taken before the person's choice.
- **FR-002**: It MUST show every conflict with the active branch by item, place and reason. These MUST be the conflicts of the promotion's own preparation, not of a second rule (AC-1, AC-2).
- **FR-003**: Conflicts that could not be checked MUST be said with their code, never as none (AC-3).
- **FR-004**: Enter and Esc MUST promote and store nothing, whatever has the focus (AC-4).
- **FR-005**: A promotion into the branch MUST be stored only when the shown list was made for the branch's current version; otherwise the list is made and shown again first. The question of MG-5350 stays (AC-5). When the branch is newer only because the person's own unsaved edits were stored, the new list and the message after Cancel MUST say just that.
- **FR-006**: The list MUST scroll and be readable by keyboard and assistive technology (AC-6).
- **FR-007**: The reasons MUST have the words of Merge from branch, so that one reason is never said in two ways.

## Success Criteria *(mandatory)*

- **SC-001**: For five hand-made pairs of changes (the same change on both sides, a lock on the branch only, a note removed on the branch, a chord and a note changed on both sides) the shown text is the written one, and it lists as many conflicts as the promotion has. For a draft of two versions the list names the changed notes of both.
- **SC-002**: Twelve ways to press Enter or Esc leave the song with the same versions and branches.
- **SC-003**: With a change of the branch between list and choice, no promotion is stored on the first list.
- **SC-004**: Planted faults: the list left out; notes changed on both sides as the rule for conflicts; the first list kept. Each turns a named test red.

## Assumptions

- Lengths are given in quarter notes: they don't depend on the metre, and the person needs no ticks.
- The two ways to promote keep their words. They are buttons now, not a list with OK, because OK would be pressed by Enter.
- A note that lies in a locked section of the branch is left out by the promotion, as today, and doesn't stop it. The list names it as a change of the
  candidate, not as a conflict. Saying that it is left out isn't part of this id. The same holds for a changed metre and for region locks: the promotion's own rules decide, and the list doesn't say what stays out.
- Known limit: there is no test that ends the studio between the list and the choice. Before the choice nothing is stored, so nothing can be half done.
- Known limit: the sentence about an incomplete list names an older program also when the cause is a version that can't be read.
- `midigenesis_ws promote` isn't changed; its text belongs to MG-3025.
- Known limit: when another program made the branch newer while the list was open, the list is made again for that version. After Cancel on
  this second list nothing is promoted, but the window still shows the older version of the branch, as it did before the promotion.

## Clarifications

### Session 2026-12-31

- Q: A draft can have several versions: which changes are listed? → A: All since the last version it shares with the branch; the promotion takes just these (FR-001). Found while clarifying; the first code listed only the last version's.
- Q: Does choosing "named alternative" need a new list when the branch moved? → A: No. The alternative starts from the candidate and doesn't touch the branch.
- Q: Can the person still press the stage button when conflicts are listed? → A: Yes; the promotion then stops with today's sentence, which names Merge from branch.
