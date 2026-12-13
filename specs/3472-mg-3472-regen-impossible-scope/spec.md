# Feature Specification: A regeneration that cannot be done is refused

**Feature Branch**: `feat/b1000-album-app`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3472: when a person asks for new notes where everything is locked, the app says that it did it and changes nothing. A request whose scope cannot be met is refused with the reason. The report
after a regeneration names only what happened.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: When can a scope not be met? → A: When locked sections and region locks together cover every moment of the chosen bars on one of the chosen tracks. (A locked track is refused today.)
- Q: One of three tracks is fully locked? → A: The whole request is refused. Nothing is done by halves; the message names the track, the bars and the locks.
- Q: And if only a part of the bars is locked? → A: The free part is regenerated, as today, and the report names how many notes were left out because of locks.
- Q: What does the report say when nothing changed although it could have? → A: "unchanged", never "regenerated".
- Q: How are the numbers checked? → A: A separate comparison of the song before and after counts removed, added and changed notes for each track. If a report differs from it, the work is not handed over.

### Session 2026-12-13

Found with `/speckit-clarify`; answered with documented, reversible defaults (no owner question needed).

- Q: What about single locked notes in the chosen bars? → A: They stay, and the notes around them are written again. Only locked sections and bars, or a locked track, can make a request impossible.
- Q: Which bars does a message name? → A: Bars counted from 1, first and last, as a person reads them in the app: "bars 5-8".
- Q: Where does the number of notes left out because of locks stand? → A: In the entry of the track and in its line of text, when it is more than 0.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Be told that it can't be done (Priority: P1)

The musician locked the verse last week and now asks for another bass line there.

**Why this priority**: a success message without a change sends the person looking for a difference that isn't there.

**Independent Test**: regenerate the bass of a locked section.

**Acceptance Scenarios**:

1. **Given** a song whose verse is locked, **When** the bass of the verse is regenerated, **Then** the request is refused, the message names the bass, the bars and the lock, and the song is
   byte-identical.
2. **Given** a song in which two region locks cover the chosen bars together, **When** the bass is regenerated there, **Then** it is refused in the same way.
3. **Given** three chosen tracks of which one is locked for all chosen bars, **When** they are regenerated together, **Then** nothing is changed, and the message names that track and says that the others can
   be regenerated without it.

### User Story 2 - A report that is true (Priority: P1)

The musician, or an assistant, reads what a regeneration did before the next step is planned.

**Why this priority**: the report is what the person, the history and an assistant rely on.

**Independent Test**: compare report and song; plant wrong numbers.

**Acceptance Scenarios**:

1. **Given** a regeneration that worked, **When** its report is read, **Then** the removed and added notes of each track equal a separate comparison of both versions.
2. **Given** a report with one wrong number, or a track named as regenerated that did not change, **When** it is checked, **Then** the check fails and names the track.

### Edge Cases

- A region lock for other tracks, or for chords only, does not cover the notes of this track.
- The chosen bars are free but the engine writes nothing and there was nothing: "unchanged".
- Several copies of one track in the request: one entry in the report.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A request in which locks cover all chosen bars on a chosen track MUST be refused with a code, the track, the bars and the locks. The song MUST stay byte-identical.
- **FR-002**: The report MUST hold one entry for each track: notes removed, notes added, engine, notes left out because of locks, and whether the track changed. Bars in all texts count from 1.
- **FR-003**: The text lines of the report MUST be written from these entries. A line MUST say "regenerated" only when notes changed.
- **FR-004**: Each report MUST be compared with the two versions by code of its own before the result is handed over; a difference is an error and changes nothing.
- **FR-005**: The result of every request that worked before MUST stay note for note the same. One exception: a request, or an offline variant, for several tracks of which one is locked for all chosen
  bars gave a result for the others; now it is refused as a whole. The refusal names the locked track, also in the list of variants, and says how to regenerate the others.

## Success Criteria *(mandatory)*

- **SC-001**: Both refusals of User Story 1 leave the project text unchanged, 0 bytes different.
- **SC-002**: Each planted fault (number of removed notes, number of added notes, changed or not, a missing track) is found.
- **SC-003**: For partly locked bars the counts equal the comparison.

## Assumptions

- The rule holds for every regeneration of bars: in the window, as an offline variant, as an alternative (MG-1663) and as a proposal. Writing bars again through the plan of the song has its own refusals for
  locked parts and sections, which stay as they are.
- A regeneration uses the key at the start of the song, as before, also behind a key change; changing that would change results (FR-005).
- Evidence: `core.regen_impossible_scope`; written and compiled, not run. The run is deferred to the final test run.
