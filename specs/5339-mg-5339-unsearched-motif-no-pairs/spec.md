# Feature Specification: A motif that was not searched gets its status and no pairs

**Feature Branch**: `feat/g18-small-faults-2` (ledger id MG-5339, spec folder `specs/5339-mg-5339-unsearched-motif-no-pairs`)

**Created**: 2026-12-29

**Status**: Draft

**Input**: MG-5339; audit of MG-1415 (`audit-700/music-faults.md`, `closeout/reads-audit-music.md` section 4).

## Background (facts at 21355ace47)

`studio album motif-map --order-links` tells for each motif of the album's bible which neighbouring songs both carry it, in the album's order and
in one shuffled order. A motif with fewer than three pitched notes can't be searched; its status is `not_searchable`. FR-004a of MG-1415 says
that such a motif has its status and no pairs. The report still lists every pair of neighbours with `linked: false`. That reads as "looked for and
not linked", though nobody looked.

## Clarifications

### Session 2026-12-29

Autonomous run: each question is answered with a documented default (reversible).

- Q: Do the members `album` and `shuffled` stay for such a motif? → A: Yes, with an empty list of pairs and `linked` 0, so a reader of the
  report meets the same members for every motif. `status` says why the list is empty.
- Q: Does the schema name change? → A: No. MG-1415 already describes this form; only the content was wrong.
- Q: A searched motif with a song that has no version yet? → A: As before: its pairs are listed, not linked. The motif itself was searched.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The report doesn't claim a search that wasn't made (Priority: P1)

**Why this priority**: it is the whole fault.

**Independent Test**: an album of three songs whose bible holds a five-note and a two-note motif; read the links of both.

**Acceptance Scenarios**:

1. **Given** a motif of two notes, **When** the report with order links is made, **Then** the motif has the status `not_searchable` and no pair,
   in the album's order and in the shuffled one.
2. **Given** a motif of five notes in the same album, **When** the report is made, **Then** its pairs are as before: two in each order.

### Edge Cases

- An album with one song: no motif has a pair and there is no shuffled order, as before.
- Without `--order-links` nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A motif whose status isn't `searched` MUST have no pair and `linked` 0 in both orders, next to its name and its status.
- **FR-002**: The entry of a searched motif, the orders, the seed and the map MUST stay the same, byte for byte.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 pairs for a motif that can't be searched (before: 2 in each order of an album of three songs).
- **SC-002**: 0 changed bytes for albums whose motifs can all be searched.

## Assumptions

- The report is read-only and offline; nothing is sent or stored, there is no privacy effect and no new wording for the person.
