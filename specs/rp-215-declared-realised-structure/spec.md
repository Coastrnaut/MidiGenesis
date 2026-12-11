# Feature Specification: Declared vs realised structure (RP-215)

**Feature Directory**: `specs/rp-215-declared-realised-structure`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-215 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §8 "Research order after T6 ($0)" item 6). Merge of rows 22 (R-9 declared vs actual form)
and 25 (R-11c energy arc) in steer12-6-research-input.md (blob at e079b4b8c), "one actual-event model and one fixture
set", and §5 step 5. Related registered entries (not repeated): E03 and E65 in `docs/lab/round6/experiments-r6.md`.
Acceptance: "Scope file of songs and the comparison rule committed (sha) before the run; declared form vs realised
sections compared on every song in that scope file".

## Context

A plan declares its form: an ordered list of sections, each with a type, a length in bars and an energy value. The
realised song is the exported MIDI. This feature compares the two on a fixed list of songs with one rule fixed in
advance: do the realised sections match the declared order, lengths and boundaries, and does the realised energy
follow the declared energy order? It writes the scope file (rule plus the dev-fixture rows now) and the comparison rule
now, outcome blind; the comparison runs after T6.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: What is the realised-event model? → A: Note-on events of the exported MIDI by bar (from the file's tempo and meter
  map); per bar: onset count, mean velocity, active tracks. Realised section boundaries are the bars where the set of
  active tracks changes or onset density changes by at least 30%, matched to declared boundaries within a tolerance.
- Q: Which measures and tolerances? → A: M1 order and count (equal counts, and realised segment lengths in order
  equal the declared lengths within +/- 1 bar), M2 length (per declared section, realised length between the boundaries
  hit at its start and end within +/- 1 bar), M3 boundary hit rate (share of declared boundaries with a realised boundary
  within +/- 1 bar; pass >= 0.75), M4 energy order (Spearman rank correlation between declared ENERGY and realised
  energy = mean onsets per bar x mean velocity / 127 over each declared section's bars; pass >= 0.5 when at least 3
  distinct ENERGY values are declared).
- Q: What are the planted cases? → A: Two hand-written realised-bar tables against one declared form, T-pass (must
  pass M1-M4) and T-fail (must fail M1-M4), with expected values computed in the rule file, so they test the rule
  independently of the product; plus one end-to-end MGL plan (E2E) reported as a finding only.
- Q: Which songs are in scope? → A: Dev: the 4 album dev fixtures now. MIDI lane: every song in the lane's index at its
  committed sha with both a kept plan and a kept .mid, by build stratum, added as rows and committed before the run.
- Q: Who reads MIDI-lane files and when? → A: Only after T6 and the MIDI lane's close, under a scoped brief; until then
  the MIDI-lane table stays empty.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scope file and comparison rule fixed before the run (Priority: P1)

**Why this priority**: the acceptance requires both committed (sha) before the run.

**Independent Test**: The scope file lists the dev-fixture songs now (path and blob hash) and the rule that adds the
MIDI-lane songs, with an empty table for them; the rule file defines the declared form, the realised-event model, each
comparison measure with its formula and pass condition, and planted pass and fail cases.

**Acceptance Scenarios**:

1. **Given** a song in the scope file, **Then** its declared form is read from its plan and its realised form from its
   exported MIDI only, by the fixed rule.
2. **Given** the rule, **Then** each measure (section order, section lengths, boundary positions, energy order) has a
   formula, a tolerance and a planted case that must pass and one that must fail.
3. **Given** the files, **Then** no run value appears in them.

### User Story 2 - Comparison on every song in scope after T6 (Priority: P2)

**Independent Test**: After T6, the report has one row per scope-file song with each measure's value or a reason, and
the scope file's sha.

**Acceptance Scenarios**:

1. **Given** the committed scope file, **When** the comparison runs, **Then** every listed song has a row.
2. **Given** a song whose plan or MIDI is missing or unreadable, **Then** the row says so; it is never dropped.
3. **Given** the MIDI-lane rows, **Then** frozen-build and optimised-build songs are reported in separate tables.

### Edge Cases

- A plan with repeated section names or a section of 0 bars: the rule's handling is fixed in the rule file.
- An exported MIDI with a tempo or meter change: bar positions use the file's own tempo and meter map.
- A song with no ENERGY values declared: the energy measure is "not declared", counted.
- A planted fail case that the rule does not fail: the rule is void for that measure in the run, never a pass.
- A crash or timeout of an analysis step is counted as a technical failure with its exit code and listed, never
  dropped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The scope file and the rule file MUST be research files under `docs/lab/research-review-audit/after-t6/`,
  committed by the research lead before the run; the report cites both shas.
- **FR-002**: The scope file MUST list the dev-fixture songs by path and blob hash now, and state the rule by which the
  MIDI-lane songs are added after T6 (source index by sha, build stratum, plan kept); the added rows are committed
  before the comparison runs.
- **FR-003**: Declared form MUST be read from the plan's SECTION lines (order, type, bars, energy); realised form from
  the exported MIDI by one realised-event model shared by all measures.
- **FR-004**: Each measure MUST have formula, tolerance, and a planted pass and a planted fail case.
- **FR-005**: Every song in the scope file MUST have a report row; missing or unreadable inputs are rows with reasons.
- **FR-006**: MIDI-lane frozen-build and optimised-build songs are reported separately; 0 numbers pooled with each
  other or with RC1.
- **FR-007**: The run is offline, 0 USD, on released or bin-root binaries only, after T6.
- **FR-008**: Outcome blind until the run (no run folder, cells file, MidiGenesis-out content, lane-log result field,
  rulings-2026-12-10.md or holdout path read while writing the files).
- **FR-009**: No quality claim: agreement with the declared form is reported, not musical quality.
- **FR-010**: Measures M1-M4 and the planted cases T-pass and T-fail of the Clarifications MUST be the only
  comparison measures; their formulas and tolerances do not change after the rule file is committed.
- **FR-011**: After the fixing commit the fixed part of the protocol MUST NOT be edited; any change is a dated deviation
  note under it (what, why, before or after any run), and the original text stays. Adding rows by the stated scope or
  enumeration rule before the run, committed before the first case, is not an edit.

### Key Entities

- **Scope row**: song id, stratum, plan path and hash, MIDI path and hash.
- **Declared section**: name, type, start bar, bars, energy.
- **Realised section**: start bar, end bar, event density, mean velocity (from the realised-event model).
- **Comparison row**: song id, each measure's value, pass or fail, reason.

## Success Criteria *(mandatory)*

- **SC-001**: Scope file and rule commit shas earlier than the first run log line.
- **SC-002**: After the run, report rows = scope-file rows (difference 0).
- **SC-003**: 100% of measures have a planted pass and planted fail case, and the run log shows both behaving as
  expected or the measure is void.
- **SC-004**: 0 pooled numbers across strata or with RC1.

## Assumptions

- MIDI-lane plans and MIDI files become readable to research only after T6 and the MIDI lane's close.
- Times EST.
- The run is done by research or the lead under a later scoped brief that names the runner and the copied binary
  (path and sha256); this feature runs nothing now.
- T6 is research's release of RC1 results (alloc-research.md §0); no run starts before it.
