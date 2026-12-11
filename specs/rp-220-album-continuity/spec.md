# Feature Specification: Album continuity (RP-220)

**Feature Directory**: `specs/rp-220-album-continuity`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-220 (P3; bound 2026-12-10 from `C:/GIT/MidiGenesis-tmp/alloc-research.md`, owner 18:05 EST
"Draft and bind tonight"). steer.md 844e3741f §8 "Research order after T6 ($0)" item 11 "album continuity". Origin
rows: IDEA-24 (row 61, "album cross-file identity/transition oracle after 1111/1136-1138, declared constraints only",
steer.md 93335f23b) and row 23 (R-11a hook diversity guard, merged into E32's follow-up as "a cross-seed and
cross-track hook slice of the same guard. Not a new metric", `steer12-6-research-input.md` §1, §5 item 12, after E31/E32
report). Acceptance: "Cross-track measures committed (sha) before the run and computed on B12 (MG-1161) fixtures".

## Context

An album in MidiGenesis is a set of tracks made under one album plan, which declares things that should hold across
tracks: a tempo and key per track, the relation at each seam between consecutive tracks, motifs shared between tracks,
an instrument palette and the track order. This feature checks whether the realised tracks keep those declared
constraints, track to track. It checks declared constraints only; it makes no claim that an album sounds coherent.

Engineering's album stage contract (MG-1161, B12) brings versioned fixtures. Each cross-track measure is first checked on
those fixtures, with a planted pass and a planted fail, so a measure is known to work before it is read on any album
output. The hook slice reuses E32's near-duplicate guard at E32's frozen threshold; it is not a new metric.

This feature fixes the measure list and decision rules now, outcome blind; the run is later.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which cross-track measures are in the list? → A: Seven: A1 track count and order, A2 per-track tempo, A3 per-track
  key, A4 seam relation (tempo and key relation between the end of track i and the start of track i+1), A5 shared-motif
  presence where the plan assigns a motif to a track, A6 palette (each track's instrument programs within the declared
  palette), H1 the row 23 hook slice.
- Q: What rule decides "holds" for each measure? → A: A1, A3, A6 exact; A2 exact to 0.01 bpm; A4 within the declared
  seam band (or exact relation where the plan declares one without a band); A5 the released all-voices motif finder at
  its shipped threshold finds the declared motif in the track; H1 E32's guard at E32's frozen threshold.
- Q: Which album outputs are measured after the fixtures? → A: Only a list the lead names with hashes after T6 (for
  example E31's recorded offline albums after E31/E32 report), one table per build and arm; none otherwise.
- Q: How is the hook slice reported? → A: As the count of flagged cross-track and cross-seed hook pairs over pairs
  checked, per album and arm, with a Wilson interval; it is E32's guard reused, not a new metric, and never a quality
  claim.
- Q: Where does the report live? → A: In the same protocol file, as an empty "Report" section now.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cross-track measures fixed before any run (Priority: P1)

**Why this priority**: the acceptance needs the measures committed (sha) before the run, written blind.

**Independent Test**: The protocol lists each measure with its id, the declared field it reads, the realised field it
compares, the rule (exact or a stated band), the planted-pass and planted-fail fixture it needs, and the output labels;
it holds no run value.

**Acceptance Scenarios**:

1. **Given** IDEA-24 and row 23, **When** the measures are written, **Then** each measure names its origin and reads
   only a declared constraint (or, for the hook slice, E32's frozen guard).
2. **Given** each measure, **Then** it names a planted-pass and a planted-fail MG-1161 fixture case.
3. **Given** the protocol file, **Then** it contains no number from any run.

### User Story 2 - Compute the measures on MG-1161 fixtures, then on named album outputs (Priority: P2)

**Why this priority**: needs T6, MG-1161 and (for the hook slice) E32's report.

**Independent Test**: each measure's fixture rows show the planted pass passing and the planted fail failing before any
album output row is written; each album row cites its input hash.

**Acceptance Scenarios**:

1. **Given** MG-1161 fixtures, **When** a measure runs, **Then** its planted pass gives `holds` and its planted fail gives
   `violated`; otherwise the measure is `invalid (fixture check failed)` and is not read on any album.
2. **Given** a measure that passed its fixture check, **When** album outputs named by the lead are measured, **Then** each
   row gives `holds`, `violated (where)` or `not_applicable (not declared)`.

### Edge Cases

- A constraint the album plan does not declare: `not_applicable (not declared)`, never `holds`.
- The fixture schema version is refused by MG-1161: the measure is `not_run (schema version)`.
- E32 has not reported: the hook slice H1 is `not_run (E32 pending)`; other measures proceed.
- Album outputs from different builds or arms (frozen, optimised, E31 arms): separate tables, never pooled.
- Holdout albums: never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be in `docs/lab/research-review-audit/after-t6/rp-220-album-continuity.md`, with the
  measure list, fixture cases, rules, labels and report shell.
- **FR-002**: Each measure MUST read a declared album-plan constraint and the realised tracks only; the hook slice reads
  E32's guard at E32's frozen threshold; no new quality metric.
- **FR-003**: Each measure MUST name a planted-pass and a planted-fail MG-1161 fixture case and MUST pass both before it
  is read on any album output.
- **FR-004**: The protocol MUST be committed by the research lead and its sha recorded in the report header before the
  first measure runs; an edit after that is a new dated version.
- **FR-005**: Labels per row: `holds`, `violated (where)`, `not_applicable (not declared)`, `not_run (reason)`; per
  measure: `valid` or `invalid (fixture check failed)`.
- **FR-006**: Claims are limited to "declared constraint X held / was violated in k of n tracks or seams"; no album
  coherence, quality or listening claim; no pooling across builds or arms.
- **FR-007**: Outcome blind until the run: no run folder, cells file, lane-log result field or rulings file is read;
  holdout pruned and never opened; E31/E32 results read only after they report and T6.
- **FR-009**: The measures MUST be A1-A6 and H1 with the rules of the Clarifications; a measure added later is a new
  dated protocol version.
- **FR-010**: The report MUST record the released binary sha256 and the MG-1161 schema version used; rows from
  different binaries are reported separately.
- **FR-008**: 0 USD; no build, token, provider call or commit by this agent; asks go to
  `specs/rp-220-album-continuity/handoff.md`.

### Key Entities

- **Measure**: id, origin, declared field, realised field, rule, fixture pass case, fixture fail case, status.
- **Fixture case**: MG-1161 fixture id, schema version, planted property, expected label, sha256 (at run).
- **Row**: measure, input (fixture or album output with build and arm), label, location of violation.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of measures name an origin, a declared field, a rule and two fixture cases.
- **SC-002**: The protocol sha is recorded before the first measure row (0 rows before it).
- **SC-003**: 0 album-output rows for any measure that has not passed both fixture cases.
- **SC-004**: 0 coherence or quality claims and 0 pooled numbers in the report.

## Assumptions

- MG-1161 ships a versioned album-stage contract with fixtures that can carry planted cases (or engineering adds them on
  research's list in handoff.md).
- The released binaries can realise a fixture album and expose per-track tempo, key, programs, motifs and order.
- Times EST. Exploratory, $0.
