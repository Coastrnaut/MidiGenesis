# Feature Specification: Export occurrence sidecar with lineage-stable logical ids

**Feature Branch**: `feat/mg-3677-occurrence-sidecar`

**Created**: 2026-12-17

**Status**: Draft

**Input**: MG-3677 (round 9, Codex R9-19 and R9-44: the exporter owns note identity, the scorer consumes it, the store
preserves it). midi-export writes a sidecar keyed to the MIDI sha256: ordered stream position, source span, expanded
occurrence, lane, note-on and note-off ids and a logical id; the logical id survives a re-pitch, move and trim along a
recorded lineage and is never derived from pitch or time alone; MG-3649 traces, the research oracle and the
conformance companion join on it; a planted lineage fixture and two runs give byte-identical sidecars. Includes an
MG-3649 amendment: version markers for the trace's matcher and id fields, so MG-3676 (mg.match/1) can name its mode.

## Clarifications

### Session 2026-12-17

Autonomous run; each answer is the recommended default, recorded as a reversible lead-agent decision.

- Q: How does a person ask for the sidecar and the lineage? → A: `midi-export CHART --dialect D --out FILE.mid
  --occurrences SIDECAR.json`, plus `--lineage-sidecar PREV.json --lineage-trace TRACE.json` together (one without the
  other is a usage error). The join is `midigenesis occurrences join --trace TRACE.json --before PREV.json --after
  NEW.json`.
- Q: What exactly is the logical id? → A: "L" followed by the first 16 hex of sha256(lineage root chart sha256, a unit
  separator, the expanded occurrence key). The root is the chart sha256 of the export that first gave the id; a
  lineage export copies inherited ids unchanged and roots new ones at sha256(its chart sha256, a unit
  separator, the trace file's sha256), so a note removed and added again in an unchanged chart gets a fresh id (implement
  refinement). Pitch and time are never inputs.
- Q: What is the source span? → A: the first and last chart line of the statement that placed the root written event
  (MG-3595 placement), from 1; a derived note has the span of its root event (the chart records no line for a
  derivation; implement refinement). Columns are not recorded.
- Q: What trace files does the lineage accept? → A: a bare mg.edit.trace/1 object, a command result holding
  `edit_trace`, or a chart-replace result holding several scope traces (all are applied; an occurrence id listed twice
  is refused).
- Q: How are note-on and note-off ids written? → A: "t<track>.m<message index>" over every MIDI message of the track
  in file order, from 0, so they name exact messages; an unterminated note's note-off id is empty.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One identity record per exported note (Priority: P1)

A reviewer exports a chart to MIDI and asks for the occurrence sidecar. For every note in the file the sidecar says
where it sits in the file, which chart line and expanded occurrence produced it, which lane it plays in, the ids of its
note-on and note-off messages, its events id (the id the `events` command prints), and its logical id. The sidecar names
the sha256 of the MIDI bytes it describes, so it can never be paired with another file.

**Why this priority**: four unlinked id schemes exist today (decision 193). Without one record per note, labels,
coverage receipts and traces cannot be joined.

**Independent Test**: export a dev fixture chart with the sidecar twice; both sidecars are byte-identical, list every
note of the MIDI file once, and their MIDI sha256 equals the file's.

**Acceptance Scenarios**:

1. **Given** a dev fixture chart, **When** it is exported with a sidecar, **Then** the sidecar holds one row per note-on
   in the file, in file order, and its `midi_sha256` equals the sha256 of the exported bytes.
2. **Given** the same chart exported twice, **When** the sidecars are compared, **Then** they are byte-identical.
3. **Given** an export without the sidecar option, **When** it runs, **Then** the MIDI bytes are the same as before
   this feature.

---

### User Story 2 - Logical ids survive an edit along a recorded lineage (Priority: P1)

A reviewer edits a chart (re-pitch, move, trim, add, remove) with chart-morph, chart-write or chart-replace, which
records an edit trace (MG-3649). Exporting the edited chart with the previous sidecar and that trace as its lineage
gives every note that the trace links to a previous note the previous note's logical id. Unchanged notes keep theirs,
added notes get new ones, and removed notes' ids are not reused.

**Why this priority**: a logical id that changes when a note is re-pitched cannot follow a note through revisions,
which is the point of R9-19.

**Independent Test**: a planted lineage fixture (export, edit with a recorded trace, re-export with lineage) shows the
re-pitched, moved and trimmed notes keep their logical ids, the added note gets a new one and the removed note's id is
absent.

**Acceptance Scenarios**:

1. **Given** a previous sidecar and an edit trace that re-pitches, moves and trims notes, **When** the edited chart is
   exported with that lineage, **Then** each such note keeps its previous logical id.
2. **Given** a note the trace marks as added, **When** exported with the lineage, **Then** it gets a new logical id
   that no previous row carries.
3. **Given** a note the trace marks as removed and a new note at the same position and pitch, **When** exported with
   the lineage, **Then** the new note does not inherit the removed note's logical id.
4. **Given** a lineage whose previous sidecar lacks a note the trace names on its before side, **When** exported,
   **Then** the export refuses with a named reason and writes no sidecar.

---

### User Story 3 - Traces and other readers join on the logical id (Priority: P2)

A reviewer joins an edit trace with the sidecars of its before and after exports and gets each traced occurrence
annotated with its logical id. Research's oracle and the no-LLM conformance companion read the documented sidecar keys
without engineering code that judges outcomes.

**Why this priority**: the ids only pay off when the readers use them; the join is the proof.

**Independent Test**: joining the planted fixture's trace with its two sidecars gives every changed, reverted and
trimmed occurrence one logical id on both sides, added ones an after id only, removed ones a before id only.

**Acceptance Scenarios**:

1. **Given** a trace and the before and after sidecars, **When** joined, **Then** every occurrence gets the logical
   ids of its before and after notes, and the output repeats byte for byte.
2. **Given** a sidecar that lacks a note the trace names on that side, **When** joined, **Then** the join refuses
   with a named reason.

---

### User Story 4 - The trace names its matcher and id scheme (Priority: P2)

Every edit trace (MG-3649 amendment) names how its before and after notes were paired and which id scheme its ids
follow, so MG-3676's versioned matcher can later name its own mode in the same place without a schema break.

**Why this priority**: the lead asked for it so MG-3676 and MG-3677 share one place for the mode; without it a label
cannot say which matcher produced it.

**Independent Test**: a morph trace names the index pairing and a write or replace trace names the event pairing; both
name the occurrence id scheme.

**Acceptance Scenarios**:

1. **Given** a chart-morph result, **When** its trace is read, **Then** it names the matcher (schema and mode "index")
   and the id scheme.
2. **Given** a chart-write or chart-replace result, **When** its trace is read, **Then** it names the matcher (mode
   "events-pair") and the id scheme.

### Edge Cases

- A chart with no notes: the sidecar has no rows and still names the MIDI sha256.
- Two notes with the same lane, onset and pitch (a doubling): they have different events occurrence numbers, different
  stream positions and different logical ids.
- A note cut short by the writer's same-pitch overlap trim: its note-off id names the message that ends it.
- An unterminated note: its note-off id is empty and the row says so.
- A lineage trace that pairs one previous note with two new notes: the export refuses (a logical id is never
  duplicated).
- A previous sidecar that lacks a note the trace names: refused by name.
- A note the compiler gives no expanded occurrence key (none is expected; the trace covers written, derived and layered
  notes): its logical id is null with origin "untraced", and the sidecar counts it; it is never given a position-based
  id.
- A lineage refusal writes neither the MIDI file nor the sidecar.
- Paths inside out/r6-holdout are refused, as for every other command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: midi-export MUST write an occurrence sidecar when asked (`--occurrences`), and only then; without the option the MIDI
  bytes MUST be unchanged.
- **FR-002**: The sidecar MUST name its schema, the sha256 of the MIDI bytes it describes, the sha256 of the chart, the
  dialect, the timing rules and the id scheme.
- **FR-003**: The sidecar MUST hold one row per note-on in the file, ordered by stream position (track, then the note's
  index among the track's note-ons), with: stream position, source span (the chart line of the written event, or of the
  derivation for derived notes), expanded occurrence key (the MG-3595 trace key), lane, note-on id, note-off id, events
  id and logical id.
- **FR-004**: Note-on and note-off ids MUST identify the exact messages in the file (track and message index), so two
  messages never share an id.
- **FR-005**: A logical id with no lineage MUST be derived from the lineage root (the chart sha256 of the export that
  first gave it) and the note's expanded occurrence key, never from pitch or time alone.
- **FR-006**: With a lineage (a previous sidecar and an edit trace), a note the trace links to a previous note MUST
  take that note's logical id; a note whose events id is unchanged and not consumed by a removed or changed occurrence
  MUST keep its previous logical id; an added note MUST get a new one; a removed note's logical id MUST NOT appear.
- **FR-007**: A lineage MUST be refused by name when a trace occurrence's before id is missing from the previous
  sidecar, when its after id is missing from the new export, or when any logical id would be given to two notes. (An
  edit trace names no MIDI file hash, so the ids are the check.)
- **FR-008**: A join command MUST annotate each occurrence of an edit trace with the before and after logical ids from
  the two sidecars, refusing by name a sidecar that lacks a note the trace names on its side.
- **FR-009**: Every sidecar and join output MUST be byte-identical for the same inputs, and a refused export or join
  MUST write no output file.
- **FR-010**: The MG-3649 trace MUST name its matcher (schema and mode) and its id scheme in two additive fields; the
  trace schema stays mg.edit.trace/1. The matcher object
  is open: readers ignore fields they do not know, so MG-3676 can add `version`, `tolerance_ticks` and
  `tolerance_override` beside schema and mode (agreed with slot-2, 17 Dec).
- **FR-011**: The sidecar keys and the join MUST be documented in the CLI guide so research's oracle and the
  conformance companion can consume them; engineering code MUST NOT judge or adjudicate outcomes (decision 209).
- **FR-012**: The feature MUST stay offline and Qt-free in the core: no provider, network or child process.

### Key Entities

- **Occurrence sidecar**: one per exported MIDI file; schema, MIDI sha256, chart sha256, dialect, timing rules, id
  scheme, lineage (absent or the previous sidecar's sha256 and the trace's sha256), rows.
- **Occurrence row**: stream position, source span, expanded occurrence key, lane, note-on id, note-off id, events id,
  logical id, and whether the logical id is new or inherited.
- **Lineage**: the previous sidecar plus the MG-3649 edit trace that turned the previous chart into this one.
- **Trace markers**: matcher {schema, mode} and id scheme on mg.edit.trace/1.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted lineage fixture, 100% of re-pitched, moved and trimmed notes keep their logical ids, 100%
  of added notes get new ones, and no removed note's id appears.
- **SC-002**: Two runs of every export, lineage export and join give byte-identical outputs.
- **SC-003**: Every note of every dev fixture export appears in its sidecar exactly once.
- **SC-004**: Exports without the option are byte-identical to exports before the feature (existing goldens unchanged).

## Assumptions

- The sidecar is opt-in so existing exports, goldens and Music's tooling are unchanged.
- The previous sidecar and the trace are files the person names; nothing is looked up implicitly.
- MG-3676 will later emit `mg.match/1` modes in the same matcher field; until then the trace names the pairing it uses
  today.
- Research owns the oracle and the conformance companion's expected outcomes (decision 209); engineering documents the
  keys and provides the join.
- Dev and synthetic fixtures only.
