# Feature Specification: A merge names the newer notes that it takes out (MG-4929)

**Feature Branch**: `feat/mg-4929-4931-named-losses`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "song.merge, and merging the same draft in the window, name newer notes that they take out, as promote does since
MG-4737."

## Background

A draft can be made from an old copy of the song and stored as if it came from the newest one. Taking it into the song then removes the notes
that were written since. MG-4737 names those notes on every promotion. The same draft taken with a merge loses the same notes without a word.

Two smaller leaks of the same kind: the AI panel's Create and the all-or-nothing script check that the song has not moved, and then read the
song once more to store. A change stored between the two is overwritten without a word.

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: Is such a merge refused or named? → A: Named, as a promotion; a person may want it (FR-003).
- Q: New fields or those of a promotion? → A: The same fields, so that one reader understands both (FR-002).
- Q: Which words? → A: "This merge takes out newer notes of the song: ... What it brings has none of the changes made to the song's notes
  since version N." A merge can also bring the song into a draft, so "this draft" would be wrong (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The merge says what goes (Priority: P1)

A person merges a draft. The preview names the newer notes that the merge would take out: part, bars and number.

**Why this priority**: without it, work disappears unseen.

**Independent Test**: a draft from the score before the newest two lead notes, merged on each route.

**Acceptance Scenarios**:

1. **Given** such a draft, **When** the merge is previewed, **Then** the answer names the part, the bars and the number of notes, and the
   version since which the draft has none of the song's changes; nothing is stored.
2. **Given** the same draft, **When** it is merged, **Then** the merge is stored and the answer names them again.
3. **Given** a draft made from the newest song, **When** it is merged, **Then** the answer is the same as before this feature.

### User Story 2 - The window follows the answers (Priority: P1)

In the merge window the notes are named after Prepare, before Merge. When an answer to a conflict changes what goes, the text follows.

**Why this priority**: the person decides there.

**Independent Test**: the merge window on the planted song, and with a conflict.

**Acceptance Scenarios**:

1. **Given** the draft of story 1, **When** it is prepared, **Then** the window names the notes; **When** it is merged, **Then** the result
   names them.
2. **Given** a merge limited to another track, **When** it is prepared, **Then** nothing is named, because nothing goes.

### User Story 3 - Nothing is stored over a change that was not seen (Priority: P2)

A person presses Apply for a new song from the AI panel, or runs a script as one step, while another window or program stores a change in the
same song.

**Why this priority**: the moment is short, but the loss is complete.

**Independent Test**: the song moves after the check and before the store.

**Acceptance Scenarios**:

1. **Given** a new song from the AI panel that is ready to be applied, **When** the open song changes before it is stored, **Then** it is
   refused as stale and the change stays.
2. **Given** an all-or-nothing script, **When** its target changes before the store, **Then** it is refused as stale, and the script's draft
   is kept.

### Edge Cases

- Conflicts that are still open: the notes that would go with the changes taken so far are named.
- Merging the song into a draft: the same rule; the sentence speaks of the merge, not of a draft.
- A person who took the notes out on purpose: they are named; the sentence states a fact and stops nothing.
- A merge that MG-745 holds for its findings: both are reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge MUST report the newer notes that it takes out, by the rule of MG-4737 FR-009, on these routes: `song.merge`,
  `midigenesis_ws merge`, `studio branch merge` and the studio's merge window, before and after storing.
- **FR-002**: The report MUST use the fields of a promotion, and a sentence in the same form that speaks of a merge.
- **FR-003**: The report MUST be advice only: it refuses nothing.
- **FR-004**: In the merge window the text MUST follow the current answers.
- **FR-005**: When no newer notes go, every answer MUST be as before.
- **FR-006**: The other parts of a promotion's report (chords, plan) MUST NOT be added to a merge; a merge has its own (MG-3050).
- **FR-007**: The AI panel's Create and the all-or-nothing script MUST store only on the version that they checked; otherwise they MUST be
  refused as stale and change nothing.

### Key Entities

- **Newer notes**: notes of the song that a version before the draft's starting point had not, and that the result does not have. As in MG-4737
  FR-009, nothing is named when what comes in kept even one of the newer changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song 4 of 4 routes name the part, the bars and the number before anything is stored, and after.
- **SC-002**: On an unchanged song 0 routes say anything new.
- **SC-003**: With the report taken out, each route's test fails.
- **SC-004**: In both cases of story 3, 0 changes are lost.

## Assumptions

- This replaces MG-4737 FR-008 ("reports of merges stay as they are") for newer notes only.
- What is said when an older version cannot be read is MG-4930.
- MG-2618 owns how clashes are named; this feature owns what goes without a clash.
- New visible wording is listed for the owner.
