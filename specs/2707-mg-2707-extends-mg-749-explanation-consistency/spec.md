# Feature Specification: MG-2707 reclassified-bar explanation in the critique round record

**Feature Branch**: `feat/r7-g060-evaluation` (folder `2707-mg-2707-extends-mg-749-explanation-consistency`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2707, a rule-8 addition to the passed MG-749 (explanation consistency). Ledger AC-1 (residual after MG-749):
"explanation of a reclassified bar (local measurement and changed song reference) in the critique round record; UI
unchecked". AC-2 and AC-3 are marked covered (RR10-0033, codex-wave-027:36).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A round explains bars it reclassified without touching them (Priority: P1)

A person reading a critique round record sees that a bar's finding appeared or disappeared after the round. MG-749 showed
that such flips happen when the bar's own measurement is unchanged but the song's typical value (the reference every bar is
compared with) moved. The record now says so for each such bar: the metric, the bar, its unchanged local value, and the song
reference before and after the round.

**Why this priority**: It is the only open acceptance of MG-2707 (AC-1).

**Independent Test**: backlog.r8_434.ac01 runs a planted durable critique loop and reads its stored round records.

**Acceptance Scenarios**:

1. **Given** a round whose edit changes some bars, **When** a bar whose local value is unchanged (within the MG-749
   precision) is flagged before the round and not after (or the reverse), **Then** the round record lists it under
   `reclassified` with metric, bar, local value, the song reference before and after, flagged before and after, and the
   explanation "local value unchanged; the song reference moved".
2. **Given** a bar whose local value changed, **When** its flag changes, **Then** it is not listed (the edit explains it).
3. **Given** a round with no such bar, **When** the record is written, **Then** it carries no `reclassified` field and is
   byte-identical to the MG-374 record.
4. **Given** an older record without the field, **When** it is loaded, **Then** it loads with an empty list.
5. **Given** a record with entries, **When** it is written and read back, **Then** the entries are equal.

### Edge Cases

- A rejected (rolled back) round still lists reclassifications of the version it measured against the version before.
- An unknown local value on either side is never listed (no number is invented).
- Only bar slices of the metrics the critic localises are compared; part and phrase slices are out of scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each durable critique round compares the bar slices of the critic's localised metrics in the version before
  the round with those of the version the round measured (kept or rolled back).
- **FR-002**: A bar is reclassified when both local values are known, differ by at most the MG-749 precision (0.005), and
  its flagged state differs.
- **FR-003**: Each reclassified bar is recorded with metric, 1-based bar, the local value (before), the song reference
  before and after, flagged before and after, and a fixed plain explanation; entries are ordered by metric, then bar.
- **FR-004**: The list is written only when non-empty; records without it load with an empty list; write then read is
  lossless.
- **FR-005**: Nothing else in the loop changes (decisions, candidates, replay); offline, 0 USD, no metric or CHART change, no UI.

### Key Entities

- **Reclassified bar**: metric, bar, value, reference before, reference after, flagged before, flagged after, explanation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted loop at least one round lists at least one reclassified bar, and every listed bar has an
  unchanged local value and a changed flag (backlog.r8_434.ac01).
- **SC-002**: A planted fault (the list never written, or bars with changed values listed) fails backlog.r8_434.ac01.
- **SC-003**: The existing durable-critique and MG-749 checks stay green.

## Assumptions

- AC-2 and AC-3 are covered elsewhere per the ledger; this feature records that and builds nothing for them.
- "Song reference" is the typical bar value of the metric localisation (MG-272), as MG-749 described.
- No UI shows the list (the ledger marks the UI unchecked).
