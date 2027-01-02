# Feature Specification: The metric catalogue names the melody it measures (MG-2067)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-2067)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-2067, AC-4: "The catalogue scope text names the MG-617 whole-song melody source." Fail: "It names the old source."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The reader learns which notes were measured (Priority: P1)

Someone looks up a melody metric in the catalogue. The entry must say which notes count as the melody: those of all lead
tracks together. Seven entries still said that one lead track counts, which was true before MG-617.

**Why this priority**: a wrong statement about the measured notes makes every value of the metric misleading.

**Independent Test**: read every entry that speaks of a melody line and compare its statement with what the metrics read.

**Acceptance Scenarios**:

1. **Given** the catalogue, **When** an entry says itself which tracks make the melody line, **Then** it names all lead tracks merged.
2. **Given** an entry with the short words "melody line", **When** the reader looks for their meaning, **Then** an entry of the same kind gives it in full.
3. **Given** a song with a lead in the verse, another in the chorus and a higher pad, **When** the melody is taken, **Then** it has the notes of both leads and none of the pad.

### Edge Cases

- A song without a lead track: the text goes on with "else ..."; that order is not changed here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST NOT name, in any entry, the source from before MG-617 (one lead track).
- **FR-002**: An entry whose scope says which tracks make the melody line MUST name the source of MG-617.
- **FR-003**: At least one entry with the short scope "melody line" MUST say in full which notes that is.
- **FR-004**: The printed catalogue, its exported file and the metric cards MUST carry the corrected text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The old words appear in no entry; before this feature they stood in seven.
- **SC-002**: The old source planted into any one entry that names the new one is found, with the entry's name.

## Assumptions

- Only the description was wrong: all seven metrics already read the melody of MG-617, so no value and no metric version changes.
- Short scopes ("melody line") stay short; they are not wrong.
- The quick classification called this feature complete in the code; it was not, see SC-001.
