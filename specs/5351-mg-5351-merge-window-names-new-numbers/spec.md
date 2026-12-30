# Feature Specification: The merge window names the new numbers

**Feature Branch**: `feat/g18-audit-faults-3` (ledger id MG-5351, spec folder `specs/5351-mg-5351-merge-window-names-new-numbers`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5351; row MG-3559 of the test audit (`audit-700/open-rows.tsv`). MG-3559 FR-003: the result MUST name old and new number of everything that came
in with a new one.

## Background (facts at 50381219bd)

When two versions of a song each added a track or a note, both can have the same number. The merge keeps both and gives the one from the other version a new number.
The command line and the server for assistants list the pairs of old and new numbers. The merge window said only how many changes come, and after the merge
"Merged into main.". The guide said so as a gap. A person who works with the numbers, for example in commands or in a note to someone, wasn't told.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: When are they named? → A: Twice. After Prepare, those known then; after Merge, all of them, because an answer to a question can bring a copy with new numbers.
  The window closes after Merge; the studio's status line shows its last sentence, as before.
- Q: How are notes named? → A: By track and bars, as this window does since MG-4263 (FR-004), with the pairs of numbers of the first five notes of a track and the number
  of the others. A long list would hide the rest of the text. The full list stays in the answer of the command line and of the server.
- Q: Tracks? → A: All, with name, old and new number.
- Q: What else can get a new number? → A: Nothing: in a song only tracks and notes have numbers.
- Q: Whose number is the old one? → A: The one in the version that is merged in (for a copy that an answer brings from the common version: the one there). In the current version another track or note may still have it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person reads which numbers are new (Priority: P1)

**Why this priority**: it is the feature.

**Independent Test**: two versions that each added a track, merged in the window.

**Acceptance Scenarios**:

1. **Given** both versions added a track with the same number, **When** the merge is prepared, **Then** the window names the track, its old and its new number, and its notes
   by bars.
2. **Given** the same, **When** the person merges, **Then** the sentence after the merge names them too, and the song has these numbers.
3. **Given** an answer that brings an old note back beside the moved one, **When** the merge is finished, **Then** the copy is named with both numbers.
4. **Given** nothing got a new number, **When** the merge is prepared and finished, **Then** the text is as before.

### Edge Cases

- More than five notes of one track: five pairs, then "and N more".
- The old number still belongs to a track or note of the current version, and nothing changes there: the text names only what came in.
- A track without a name is named by its number only.
- A track that doesn't come (left out, or outside the chosen part) isn't named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After Prepare the window MUST name every track that gets a new number, with name, old and new number.
- **FR-002**: It MUST name the notes that get new numbers, by track, bars and count, with the pairs of the first five of each track.
- **FR-003**: After Merge the last sentence MUST name the same for the finished song, including copies that an answer brought.
- **FR-004**: Without new numbers no text MUST change.
- **FR-005**: The merge itself, its result and the other surfaces MUST stay as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Tracks with a new number that the window doesn't name: 0 (before: all).
- **SC-002**: Named numbers that the merged song doesn't have: 0.
- **SC-003**: Merges without new numbers whose text changed: 0.

## Assumptions

- MG-3559 is the parent and stays as it is; this closes its FR-003 for the window.
- The status line may cut a long sentence; the names of tracks come first.
