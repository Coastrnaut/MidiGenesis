# Feature Specification: MG-2472 critique loop review (missing context, superseded constraints, rejected history, round statuses, false chromatic edits)

**Feature**: `2472-mg-2472-extends-mg-374-critique-revision-loop-r8-199` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger MG-2472 (rule-8 addition to the passed MG-374, source R8-199). Twelve acceptance items; this id builds the
five that stand alone as a read-only review over a song and the MG-374 loop records and lists the rest as a proposed
split (see Assumptions). Tests backlog.r8_199.ac01, ac02, ac07, ac10, ac11.

## Clarifications

### Session 2026-12-22

- Q: Is "out of key" judged against the song's declared key or an estimate? → A: The declared key (tonic and scale of the
  song); a song with no declared key uses C major, the score default, and the report states the key used.
- Q: Does a later hard constraint replace an earlier soft one of the same kind? → A: Yes; only an earlier hard constraint
  blocks replacement (then the pair is a conflict).
- Q: What does reopening return? → A: The loaded MG-202 transaction and the round's base token, for the caller to stage
  as a proposal; nothing is staged or applied by the review.
- Q: Where is the review reachable? → A: As Qt-free library calls only; CLI and MCP surfacing is in the proposed split.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Does the false-edit result name the key it used? → A: Yes: the result names the key it was judged against (FR-006).
- Q: What happens to a third constraint of the same kind after a conflict? → A: A later one of the same kind replaces the last soft one and conflicts with the hard one (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A diagnosis says what context it lacks (Priority: P1)

As a composer reading a critique, I want cadence points that have no chord mapped named as missing context, so the
diagnosis does not read as complete when the harmony at a cadence was never known (backlog.r8_199.ac01).

**Independent Test**: a song with two sections whose second section's last bar has no chord gives one missing-context item
`unmapped_cadence` for that bar and section; with chords everywhere it gives none.

**Acceptance Scenarios**:

1. **Given** sections A (bars 1-4) and B (bars 5-8) and chords covering bars 1-6 only, **When** the review runs, **Then**
   it lists `unmapped_cadence` at bar 8 for section B and nothing for bar 4.
2. **Given** chords covering every bar, **When** the review runs, **Then** the missing-context list is empty.
3. **Given** a song with no sections, **When** the review runs, **Then** the song's last bar is the one cadence point.

### User Story 2 - A newer intent replaces an older one, visibly (Priority: P1)

As a composer who changes their mind, I want a later constraint of the same kind to be chosen over an earlier one, with
the earlier one reported superseded, and a hard earlier constraint never silently dropped (backlog.r8_199.ac02).

**Independent Test**: constraints tempo=100 (soft) then tempo=120 (soft): 120 chosen, 100 superseded; key=C (hard) then
key=D (soft): both kept as a conflict, nothing chosen silently.

**Acceptance Scenarios**:

1. **Given** soft tempo 100 then tempo 120, **When** resolved, **Then** chosen holds tempo 120 and superseded holds tempo 100
   with the id of the constraint that replaced it.
2. **Given** hard key C then key D, **When** resolved, **Then** the pair is listed under conflicts and neither is in
   superseded.
3. **Given** constraints of different kinds, **When** resolved, **Then** all are chosen.

### User Story 3 - Rejected rounds can be found and reopened (Priority: P1)

As a composer, I want the rolled-back rounds of a loop listed with their finding, patch hash and reason, and one of them
reopened as its stored transaction for me to approve or not, never applied by itself (backlog.r8_199.ac07).

**Independent Test**: a loop state with rounds 1 kept, 2 and 3 rolled back lists rounds 2 and 3; reopening round 2 with
its stored patch bytes returns the transaction; wrong bytes or a kept round are refused.

**Acceptance Scenarios**:

1. **Given** a loop state, **When** the rejected history is asked for, **Then** each rolled-back round appears with round,
   finding, patch hash and reason, in round order.
2. **Given** a rolled-back round and the bytes whose content hash equals its patch hash, **When** reopened, **Then** the
   transaction is returned unapplied.
3. **Given** bytes with another hash, a kept round or an unknown round, **When** reopened, **Then** it is refused with
   `orch.critique.review.patch`, `orch.critique.review.kept` or `orch.critique.review.round`.

### User Story 4 - Kept and unheard rounds survive reconstruction (Priority: P2)

As a researcher reconstructing a loop from its stored records, I want every round id mapped to `kept` or `unheard`
(rolled back, so never offered for listening), and those statuses to survive a save and load of the records
(backlog.r8_199.ac10).

**Independent Test**: records for rounds 1-3 (kept, rolled back, kept) give statuses kept, unheard, kept; after each record
is written to JSON and read back the statuses are the same and map to the same round ids.

**Acceptance Scenarios**:

1. **Given** a loop state, **When** statuses are asked for, **Then** one entry per round with its round id and status.
2. **Given** the records saved and loaded, **When** statuses are asked for again, **Then** they are identical.

### User Story 5 - Edits to intentional chromatic notes are counted per round (Priority: P2)

As a composer who wrote deliberate chromatic notes, I want each round to count and list the intentional chromatic notes
it changed, so a "wrong key" repair that edits them is visible (backlog.r8_199.ac11).

**Independent Test**: a C-major song with an F# marked intentional; a round that moves that F# to G is counted as one false
edit naming the note; a round that moves an in-key note is not; with chromaticism `passing` every out-of-key note counts
as intentional.

**Acceptance Scenarios**:

1. **Given** intentional note ids and a before/after pair, **When** checked, **Then** each intentional out-of-key note
   whose pitch, start or duration changed, or that was removed, is listed.
2. **Given** chromaticism `passing` and no ids, **When** checked, **Then** every out-of-key note of the before song counts
   as intentional.
3. **Given** chromaticism `none` and no ids, **When** checked, **Then** nothing counts.

### Edge Cases

- Chords are mapped to a bar when any chord event overlaps the bar.
- Drum and percussion tracks never count for chromatic edits.
- Constraints of kind Other with different ids are not treated as the same kind for superseding.
- A reconstruction with no rounds gives an empty status list and an empty rejected history.
- No constraints give an empty resolution; a song with no chords at all lists every cadence point as unmapped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Missing context lists `unmapped_cadence` items (bar 1-based, section label) for each section's last bar, or
  the song's last bar without sections, that no chord overlaps.
- **FR-002**: Constraint resolution keeps input order; for each kind other than Other, a later constraint replaces an
  earlier soft one of the same kind (superseded, with the replacing id); an earlier hard one is never replaced: the pair
  is listed as a conflict and both stay chosen. After a conflict, a later one of the same kind replaces the last soft
  one and conflicts with the hard one.
- **FR-003**: Rejected history lists every round with kept false: round, finding id, patch hash, reason.
- **FR-004**: Reopen takes a round and patch bytes; it refuses an unknown round, a kept round, or bytes whose content hash
  (kind patch) differs from the round's patch hash; otherwise it returns the loaded transaction without applying it.
- **FR-005**: Round statuses give `kept` or `unheard` per round id; JSON save and load of the records keeps them.
- **FR-006**: False chromatic edits per round: notes of pitched tracks out of the song's key that are intentional (listed
  ids, or any out-of-key note when chromaticism is `passing`) and are removed or changed in pitch, start or duration;
  the result names the key it was judged against.
- **FR-007**: Read-only, offline, deterministic, Qt-free; MG-374 records, events and loop behaviour unchanged; no metric
  change.

### Key Entities

- **Missing context item**: kind, bar, section.
- **Constraint resolution**: chosen, superseded (constraint, replaced by), conflicts (earlier, later).
- **Rejected round**: round, finding, patch hash, reason.
- **Round status**: round, status.
- **False edit**: note id, track, pitch before, pitch after (or removed).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_199.ac01, ac02, ac07, ac10, ac11 pass in the targeted run and the batch gate; MG-374 tests pass.
- **SC-002**: Planted faults: each check reverted to MG-374 behaviour (no check) fails its ac test.
- **SC-003**: 0 USD, no network.

## Assumptions

- Proposed split (not built here): AC-3, AC-4, AC-5, AC-6, AC-8 (constraint identity of citations, model input and
  deterministic repair choice, coverage and grammar of citations, broad role done-claims, fault-set differences); AC-9
  (the revision prompt payload carries the chord-tone fact for the planted bar; needs the provider prompt builder);
  AC-12 (real audio comparison of the changed passage; needs rendering and listening, outside offline tests).
- The key for chromatic edits is the song's declared key (Composition key and scale; C major by default).
- Surfacing these items in the CLI diagnose output is part of the split (the CLI belongs to another group).
