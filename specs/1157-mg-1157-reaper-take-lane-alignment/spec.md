# Feature Specification: REAPER take-lane alignment

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1157-mg-1157-reaper-take-lane-alignment`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1157 (engineering allocation draft alloc-eng.md, research table B11, origin rows R-11d and IDEA-09;
priority P2; batch S5). Scope as drafted: aligned take lanes with independent offsets and source identities; automated
only. Acceptance as drafted: `daw.take_lane_alignment`: a planted offset error and a planted identity swap fail; the
aligned fixture passes; no manual step. Predecessors: MG-1156 (DAW sandbox and writer receipt), MG-1090 (scripted DAW
edit, reimport and delta compare). Research input (research/paper, input files, not ledger edges): RP-218 comparison C6
(`docs/lab/research-review-audit/after-t6/rp-218-reaper-comparisons.md`): take-lane offsets and loop-source identity of
every take, offsets exact in ticks, identity exact, receipt from MG-1157; research review item 218-3 (major,
`docs/lab/research-review-audit/after-t6/review-rp208-222.md`): C6 and C7 have no fixtures yet, so this feature defines
the take-lane fixtures. Owner rules: no manual DAW steps; the REAPER install and licence are owner-gated (allocation
table E); no "tested in Live" claims.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: How does the host learn the take layout, given that a MIDI file has no take lanes? → A: MidiGenesis writes one MIDI
  file per take source plus a small sidecar file `takes.json` (lane, offset in ticks, source file, source content hash,
  ticks per quarter note); the scripted host step reads the sidecar to place the takes; the sidecar is a `writer`
  output in the receipt.
- Q: What is the aligned fixture? → A: One part with three takes of distinct note content at 480 ticks per quarter note:
  offsets 0, 480 (one quarter) and 1,927 (one 4/4 bar plus 7 ticks, off the grid); the planted fixtures shift the third
  take by one tick, and swap the sources of takes one and two.
- Q: How is a take's source identity read back from the host? → A: The host script computes the sha256 of the item's note
  list in the same canonical form MidiGenesis uses for the source (pitch, channel, onset, duration, velocity sorted),
  never from file or item names, which the host may change.
- Q: What if two takes have identical content? → A: Identity is then ambiguous: the comparison reports
  `not_run (ambiguous identity)` for those takes instead of guessing; fixtures use distinct content.

## User Scenarios & Testing *(mandatory)*

The users are the lead (Windows operator), who runs the scripted host step, and research (RP-218 C6), who compares
take-lane offsets and source identities from receipts.

### User Story 1 - Take lanes land where the export says (Priority: P1)

A MidiGenesis export that describes several takes of a part (each take a separate source clip placed at its own
offset) is imported by the scripted REAPER step into take lanes; the readback lists every take with its offset in
ticks and the identity of its source, and these equal the export exactly.

**Why this priority**: IDEA-09; take lanes are how alternative takes reach a DAW user.

**Independent Test**: run the aligned fixture through the sandbox; the comparison reports every take matched.

**Acceptance Scenarios**:

1. **Given** the aligned take-lane fixture, **When** the scripted host step and comparison run, **Then** every take's
   offset (ticks) and source identity match the export, and the result is `match`.
2. **Given** a planted fixture with one take offset shifted by one tick, **Then** the comparison reports `mismatch`
   naming the take and the offset difference.
3. **Given** a planted fixture with the sources of two takes swapped, **Then** the comparison reports `mismatch` naming
   both takes and the swapped identities.

---

### User Story 2 - Receipts and NOT RUN like the sandbox (Priority: P1)

Every take-lane run produces an MG-1156 receipt; without a sandbox the check is NOT RUN (skipped), never passed.

**Why this priority**: the same host-claim rule as MG-1156.

**Independent Test**: run the check without a sandbox (skipped); validate a planted receipt (pass/fail as planted).

**Acceptance Scenarios**:

1. **Given** no configured sandbox, **Then** `daw.take_lane_alignment` prints NOT RUN, exits 77 and CTest shows skipped.
2. **Given** a take-lane run, **Then** its receipt has every MG-1156 field and lists the take-lane readback as a `host`
   output.

---

### User Story 3 - Fixtures defined for C6 (Priority: P2)

The feature defines and writes the take-lane fixtures with their sha256 values, closing research review item 218-3
for C6.

**Why this priority**: research cannot run C6 without them.

**Independent Test**: the fixture step writes the take-lane fixtures; each is confirmed by the independent SMF reader.

**Acceptance Scenarios**:

1. **Given** the fixture step, **Then** the aligned fixture and the two planted-failure fixtures are written with sha256
   values and a description of each take (offset, source identity).

### Edge Cases

- Two takes at the same offset: both are listed; alignment compares each by identity, not by position in the list.
- A take with zero length: listed with offset and identity; its comparison is exact like any other.
- Takes whose offsets are not on a bar line: offsets are compared in ticks after rescaling to the export's resolution.
- A host that merges identical sources into one: reported as `mismatch (host import setting)`, never as a match.
- No sandbox configured or no owner approval yet: NOT RUN.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST define a take-lane export description listing, for each take, its lane, its offset in
  ticks and a source identity that does not depend on the take's position (the source clip's content hash).
- **FR-002**: The scripted host step MUST import the take-lane fixture into take lanes with no manual step and read back
  each take's lane, offset and source identity.
- **FR-003**: The comparison MUST match takes by source identity and report, per take, `match` or `mismatch` with the
  cause (offset difference, identity swap, missing take, extra take).
- **FR-004**: Offsets MUST be compared exactly in ticks after rescaling to the export's ticks per quarter note.
- **FR-005**: Every run MUST produce an MG-1156 receipt; a readback without a valid receipt MUST NOT be reported as a
  host result.
- **FR-006**: `daw.take_lane_alignment` MUST print NOT RUN and exit 77 without a sandbox, pass on the aligned fixture
  receipt and fail on the planted offset and identity-swap receipts.
- **FR-007**: The fixture step MUST write the aligned fixture and the two planted-failure fixtures with sha256 values.
- **FR-008**: A planted-receipt test MUST run without a host on every platform.

- **FR-009**: MidiGenesis MUST write one MIDI file per take source and a sidecar `takes.json` (lane, offset ticks,
  source file, source content hash, ticks per quarter note); the scripted host step places takes from the sidecar,
  which the receipt lists as a `writer` output.
- **FR-010**: The aligned fixture MUST have three takes of distinct content at 480 ticks per quarter note with offsets
  0, 480 and 1,927; the planted fixtures MUST shift the third take by one tick and swap the sources of takes one and two.
- **FR-011**: The host script MUST compute source identity as the sha256 of the item's canonical sorted note list, never
  from names.
- **FR-012**: Takes with identical content MUST be reported `not_run (ambiguous identity)`.

### Key Entities

- **Take**: lane, offset (ticks), source identity (content hash), length.
- **Take-lane comparison row**: take identity, export offset, host offset, outcome, cause.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The aligned fixture gives `match` for 100% of takes.
- **SC-002**: Both planted fixtures (one-tick offset, identity swap) are reported as mismatches with the right cause.
- **SC-003**: 0 manual steps in the run (receipt shows a scripted run only).
- **SC-004**: Without a sandbox the check is skipped in 100% of runs, never passed.

## Assumptions

- MG-1090's scripted edit/reimport path and MG-1156's sandbox and receipt exist first.
- Source identity is the sha256 of the source clip's note content, so swaps are detectable even when takes have equal
  length.
- REAPER's take-lane support in the owner-approved build is used; if that build cannot hold take lanes, the result is
  `not_run (host build)` and is reported, not worked around.
