# Feature Specification: Property-based harness with seeded generation and shrinking

**Feature Branch**: `feat/mg-705-730-metric-verification`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-711 (R6-137) Property-based harness with seeded generation and shrinking. Why: theme T24 (Metamorphic and property-based robustness); informs paper reasons C20-R3, C13-R1 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: any relation violation is found by seeded search and reported as a minimal, replayable counterexample, and a clean run states what violation rate it could have detected (C20-R3). Basis: Claessen & Hughes 2000, doi:10.1145/351240.351266; MacIver et al. 2019, doi:10.21105/joss.01891. Acceptance scenarios: A planted bug (a metric that reads absolute pitch while declared transposition-invariant) is found within 200 cases and shrunk to at most 4 notes; a correct metric passes 1,000 cases; same seed gives the same cases and the same counterexample byte for byte. Failure that must be detectable: The planted bug is not found, or the shrunk case does not reproduce the failure."

## Clarifications

### Session 2026-12-06

- Q: C++ or Python? → A: C++ in the Qt-free core so the shrinker can call metrics and engines in process; Python only reads the JSON it writes.
- Q: Shrinking strategy? → A: Greedy delta-debugging passes in fixed order (tracks, sections, bars, notes, durations, values toward simple ones) until a fixpoint; at most 2,000 shrink steps, recorded.
- Q: Floating-point tolerance? → A: Per metric from its card (default absolute 1e-9 for `invariant`); stated in each report row.
- Q: Default case count? → A: 1,000 per relation and checked metric in ctest; E41 sets its own count in the frozen entry.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Seeded search finds a relation violation (Priority: P1)

An experiment runner checks a metric against a metamorphic relation (for example "transposition leaves this metric
unchanged") on many generated songs: from one seed the harness generates songs of bounded size (tracks, metre, tempo
map, notes, drums, sections), applies the relation (MG-707) with generated parameters, computes the metric before and
after, and compares the change with the metric's declared expectation (MG-712). Every run reports the cases tried, the
cases where the relation did not apply, the cases where the declaration makes no checkable claim, and the violations.

**Why this priority**: a relation is only useful if a seeded search can find its violations (C20-R3).

**Independent Test**: `core.r6_property_planted_bug` runs the harness with a test-only metric that reads absolute pitch
while declared transposition-invariant.

**Acceptance Scenarios**:

1. **Given** a planted-bug metric that reads absolute pitch and is declared `invariant` under transposition, **When**
   the harness runs from a fixed seed, **Then** it reports a violation within the first 200 cases, naming the case
   index, the case seed, the relation parameters and the values before and after.
2. **Given** a correct metric (reads only intervals) declared `invariant` under transposition, **When** the harness runs
   1,000 cases, **Then** it reports 0 violations, the counts of applied and inapplicable cases, and the detectable
   violation rate (rule of three: 3 / checked cases, i.e. cases that passed, at 95% confidence).
3. **Given** a relation whose parameters make a case inapplicable (a transposition leaving MIDI 0..127), **When** the
   case runs, **Then** it is counted as inapplicable with its reason, never as a pass or a violation.
4. **Given** a declaration of kind `known-change` or `undeclared`, **When** the case runs, **Then** it is counted as
   not checkable, never as a pass.

---

### User Story 2 - The violation is shrunk to a minimal, replayable counterexample (Priority: P1)

When a violation is found the harness reduces the failing song step by step (drop tracks, sections, bars, notes;
shorten durations; move values toward simple ones) while the same relation with the same parameters still violates
the declaration, until no step helps (a fixpoint) or the step limit (2,000) is reached; it saves the minimal song as
MGL text and as a Standard MIDI File together with the seed, case index, relation, parameters and values.

**Why this priority**: a large failing song hides the cause; a minimal one shows it.

**Independent Test**: `core.r6_property_shrink` shrinks the planted-bug violation and replays the saved counterexample.

**Acceptance Scenarios**:

1. **Given** the planted-bug violation, **When** it is shrunk, **Then** the counterexample has at most 4 notes and still
   violates the declaration when the relation is applied to it again (replay from the saved SMF reproduces it).
2. **Given** a shrink run, **When** it ends, **Then** the report states the number of shrink steps tried and accepted
   and whether the fixpoint or the step limit ended it.
3. **Given** a counterexample, **When** it is saved, **Then** the MGL text, the SMF bytes and a JSON record (seed, case
   index, relation, parameters, values, tolerance, steps) are written, and the MGL compiles back to a song with the
   same notes.

---

### User Story 3 - Runs are deterministic (Priority: P2)

**Why this priority**: a counterexample is only evidence if it can be replayed exactly.

**Independent Test**: `core.r6_property_harness` runs the generator and the harness twice with the same seed and once
with another seed.

**Acceptance Scenarios**:

1. **Given** the same seed and size, **When** the generator runs twice, **Then** the generated songs are byte-identical
   (same SMF bytes); another seed gives different songs.
2. **Given** the same seed, **When** the planted-bug run and its shrink run twice, **Then** the reports and the saved
   counterexample files are byte-identical.
3. **Given** the size control, **When** songs are generated, **Then** no song exceeds the stated track, bar and note
   bounds, and every generated song has a tempo map, a metre, at least one pitched track and, by size, drums and
   sections.

### Edge Cases

- A metric returning "unknown" on either side: the case is counted as unknown, not checked.
- Section reorder and enharmonic respelling act on MGL documents; on a generated score the respelling case is the
  identity (checked as such) and the section reorder case is inapplicable (counted) unless a document is given.
- The velocity perturbation of MG-287 (`velocity_scale`) is applied by the harness as MG-287 applies it (x0.82).
- Shrinking never produces an empty song: a step that removes the last pitched note is rejected.
- A shrink step that makes the relation inapplicable is rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A seeded generator MUST produce songs from (seed, case index, size) with tracks (pitched and drums on
  channel 10), metre (with an optional meter change), a tempo map (with optional tempo changes), notes, chords, a key
  and sections, bounded by the size control.
- **FR-002**: The harness MUST apply a relation of the declared relation set (MG-712 keys) with parameters drawn from
  the case seed, compute a metric before and after, and judge the case against the declaration: `invariant` within the
  tolerance, `equivariant` by the map (tempo: `x 1/f`), others counted as not checkable.
- **FR-003**: Every run MUST report cases tried, applied, inapplicable (by reason), unknown, not checkable, passed and
  violations, and, when no violation is found, the rule-of-three upper bound 3 / checked (passed) cases at 95% confidence.
- **FR-004**: A violation MUST be shrunk greedily in a fixed order (tracks, sections, bars, notes, durations, values)
  until a fixpoint or 2,000 steps; each accepted step keeps the violation and the applicability.
- **FR-005**: The counterexample (no exit or diagnostic code is added; inapplicable reasons are the MG-707 codes plus
  `section_reorder.needs_mgl_document`) MUST be saved as MGL text, SMF bytes and a JSON record with seed, case index, relation,
  parameters, before/after values, tolerance and step counts, and MUST reproduce the violation when replayed.
- **FR-006**: Same seed MUST give the same cases, reports and counterexample files byte for byte; no wall-clock or
  global random state is read.
- **FR-007**: The tolerance MUST come from the metric's declaration (MG-712; default 1e-9 for `invariant`) or be given
  explicitly, and every report row states it.
- **FR-008**: The feature MUST stay offline (zero outbound connections, 0 USD), in the Qt-free core, and the planted-bug
  metric MUST live in the test only. Reports and counterexample records hold no user paths, credentials or private data
  (file names only).

### Key Entities

- **Case**: (seed, index, case seed, generated song, relation parameters).
- **Run report**: counts, violations, detectable-rate bound, tolerance.
- **Counterexample**: minimal song (MGL + SMF), JSON record, shrink statistics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted bug is found at a case index below 200 (the first violation's 0-based index < 200) and shrunk
  to at most 4 notes counted over all tracks.
- **SC-002**: A correct metric passes 1,000 applied-or-counted cases with 0 violations and a stated bound.
- **SC-003**: Two runs with the same seed give byte-identical reports and counterexample files.
- **SC-004**: The replayed counterexample violates the declaration again (100% of saved counterexamples).
- **SC-005**: `core.r6_property_harness`, `core.r6_property_shrink` and `core.r6_property_planted_bug` pass.

## Assumptions

- Case seeds come from splitmix64 over (seed, index); the seed family is 20261203.
- E41 sets its own case count in its frozen entry; the ctest default is 1,000 cases per (relation, metric) run.
- The run report and counterexample record are JSON so experiment scripts (Python) read them; no Python computes a case.
- The planted-bug sample counterexample is committed under tests/r6/metamorphic/harness/counterexamples/.
