# Feature Specification: MG-3645 amendment 001 · catalogue migration rows and a regeneration-proof metadata check

**Feature Branch**: `feat/mg-3645-migrations-3695`
**Created**: 2026-12-18
**Status**: Draft
**Parent**: specs/3645-mg-3645-chart-morph-inplace-repitch (gated; not edited)
**Input**: lead, 2026-12-18 (slot-6 finding from the MG-3611 re-check): "MG-3645 moved 29 ids into the profile class
without the metadata-migrations.json rows MG-3617 FR-4 requires: add one migration row per moved id (old class, new
class, commit 8ed8996b1, reason), make catalog.f10_metadata (or the right check) fail when a class changes without a
row, and re-tally SC-002's recorded counts as a dated note, not an edit of the gated spec."

## Background

MG-3617 FR-4 requires a row in the catalogue's migration list before a breaking change to the committed catalogue
snapshot passes. Breaking changes include a removed identity, a removed parameter, a changed unit, bounds, default or
whole-number flag, a lost surface, and a changed class. The metadata check enforces this by comparing the live catalogue
with the committed snapshot.

Commit 8ed8996b1 changed both sides at once. MG-3645's in-place re-pitch adapters moved 29 ids into the profile class:

- 18 from other;
- 10 from selector;
- 1 from action.

The same commit regenerated the snapshot. Live and committed therefore agreed, the check passed, and no row was ever
written.

A comparison against the first gated snapshot (3dfe8f526, MG-3617) found two more changes of the same kind, made later
in c4667ddb0:

- `rg_hemiola.variant` changed unit;
- `rg_hemiola.variant` became a whole number.

## Clarifications

### Session 2026-12-18

Autonomous run. Each answer is the recommended default, recorded as a reversible lead-side decision.

- Q: What should the check compare against so that regeneration cannot hide a change?
  → A: A committed baseline, the first gated snapshot (3dfe8f526), kept as its own file and never regenerated. The
  check runs the same breaking-change comparison from the baseline to the committed snapshot, with the migration rows,
  and every difference needs a row. This covers every FR-4 kind, not only class, so the two rg_hemiola rows are added
  too.
- Q: Should the baseline move forward after each migration?
  → A: No. It stays fixed, and the rows build up. Moving the baseline forward needs its own amendment.
- Q: What should metadata-write do?
  → A: Refuse to write a snapshot that has breaking changes against the baseline with no row. It names each change and
  writes nothing.
- Q: Where does the baseline live: inside the migration list or in a file of its own?
  → A: In its own file, `tests/catalog/metadata-baseline.json`, a byte-for-byte copy of the 3dfe8f526 snapshot. The
  existing comparison can then read it unchanged, and the hand-edited migration list stays small.
- Q: Which commit does a row name when a change was made in one commit and the snapshot was regenerated in another?
  → A: The commit that first put the change into the committed snapshot. That is 8ed8996b1 for the 29 class moves and
  c4667ddb0 for rg_hemiola.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every past class change has its row (Priority: P1)

A maintainer reading the migration list can see, for each of the 29 moved ids:

- the old class and the new class;
- the commit that made the change;
- the reason.

**Independent test**: the metadata check passes with the rows present, and fails naming the id when any one row is
removed.

**Acceptance Scenarios**:

1. **Given** the migration list, **When** the class rows are counted, **Then** there are 29. They split into 18
   other→profile, 10 selector→profile and 1 action→profile, and each names commit 8ed8996b1 and a non-empty reason.
2. **Given** the two rg_hemiola changes, **When** the list is read, **Then** it has a `unit` row and an `integer` row
   for `rg_hemiola.variant`. Each names commit c4667ddb0.

### User Story 2 - Regenerating the snapshot cannot hide a breaking change (Priority: P1)

A developer changes an id's class (or any other FR-4 kind), regenerates the snapshot and writes no row.

**Acceptance Scenarios**:

1. **Given** a regenerated snapshot whose class for an id differs from the baseline, with no row, **When** the check
   runs, **Then** it fails with `metadata: breaking against the baseline class <id>`.
2. **Given** the same change with a class row for the id, **When** the check runs, **Then** it passes.
3. **Given** a breaking change with no row, **When** metadata-write runs, **Then** it writes nothing, names each
   change, and exits non-zero.
4. **Given** the selftest, **When** it runs, **Then** both planted regenerations are among its checks: one with no row
   (fails) and one with a row (passes).

### User Story 3 - The recorded census counts are reconciled (Priority: P2)

A reader comparing MG-3611 SC-002's recorded counts with today's catalogue finds a dated note in this amendment. The
note explains the difference with the 29 moves and the ids added since. The gated specs are not edited.

### Edge Cases

- **An id added after the baseline**: it is an addition. Additions never fail (FR-4).
- **An id later removed**: this is a `removed` change against the baseline, and it needs a row.
- **A row without a reason**: it is ignored, as FR-4 already says.
- **A baseline file that is missing or does not parse**: the check fails and names the file.
- **A row whose `from` or `to` does not match the baseline and the snapshot**: the check fails with
  `metadata: class row mismatch <id>`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The migration list MUST hold one `class` row per moved id, 29 in all. Each row has `id`, `kind: class`,
  `from` (the baseline class), `to` (the committed class), `commit: 8ed8996b1` and a non-empty `reason`. It MUST also
  hold a `unit` row and an `integer` row for `rg_hemiola.variant`, each with commit c4667ddb0 and a reason.
- **FR-002**: The committed baseline (`tests/catalog/metadata-baseline.json`) MUST be the snapshot at 3dfe8f526, stored
  byte for byte, and no tool may regenerate it. A missing or unparsable baseline fails the check.
- **FR-003**: The metadata check MUST compare the baseline with the committed snapshot using the FR-4 comparison and
  the migration rows. It MUST report each change that has no row as `metadata: breaking against the baseline <kind>
  <id>[.<param>]`, and fail. It keeps the existing comparison between the live catalogue and the committed snapshot.
- **FR-004**: For each class row, `from` MUST equal the baseline class and `to` MUST equal the committed class.
  Otherwise the check fails with `metadata: class row mismatch <id>`.
- **FR-005**: metadata-write MUST refuse to write a snapshot that has breaking changes against the baseline with no
  row. It names each change, writes nothing and exits 1.
- **FR-006**: The metadata selftest MUST plant three cases: a regenerated class change with no row (detected), the same
  change with a row (passes), and a row whose `from` is wrong (detected).
- **FR-007**: Nothing in the product changes. No class, unit or snapshot entry is altered, and only test tools and
  test data change.

### Key Entities

- **Baseline snapshot**: the first gated catalogue metadata snapshot (3dfe8f526), fixed.
- **Migration row**: `{id, param?, kind, from?, to?, commit, reason}`.

## Success Criteria *(mandatory)*

- **SC-001**: The metadata check passes on the branch, and its baseline comparison reports 0 changes without a row.
- **SC-002**: Removing any one of the 31 rows makes the check fail and name that id. This is shown by the selftest's
  planted case and by one manual removal recorded in the quickstart.
- **SC-003**: Both the metadata selftest and the census tests (catalog.f04/f05/f10) pass.
- **SC-004**: The dated re-tally note shows profile 175→204, action 3→2, selector 11→1, other 103→86 and total 292→293,
  each accounted for.

## Assumptions

- The first gated snapshot is the one MG-3617 recorded (3dfe8f526, 2026-12-16), with 292 ids.
- Later snapshot changes that are only additions need no rows.

## Re-tally note (2026-12-18)

MG-3611 SC-002 recorded the class counts profile 175, action 3, selector 11 and other 103, from 292 ids at 3dfe8f526.
The catalogue at proto/1217 (7128cadfb) has profile 204, action 2, selector 1, other 86, from 293 ids.

The 29 moves of 8ed8996b1 account for the difference:

- profile: 175 + 29 = 204;
- other: 103 − 18 = 85;
- selector: 11 − 10 = 1;
- action: 3 − 1 = 2.

One id was added after the baseline in the other class: other 85 + 1 = 86, and the total 292 + 1 = 293. That id is
`seq_recurrence` (MG-3643).

The gated MG-3611 and MG-3645 specs are not edited.
