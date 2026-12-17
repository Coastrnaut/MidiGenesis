# Feature Specification: Recurrence by transposed sequence operator, variety-safe

**Feature Branch**: `feat/mg-3643-seq-recurrence`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3643 Recurrence by transposed sequence operator, variety-safe. A new generator catalogue operator that repeats a varied four-interval cell, transposed as a sequence, on one lane, keeps the result in key, raises the CHART recurrence term and keeps the drop of the normalised lead interval entropy at or below 0.2."

## Context

CHART v1 weights the recurrence term (`melody.motif_recurrence`: the share of signed interval 4-gram occurrences of a
lead line that belong to a 4-gram occurring more than once) at 2. Every earlier improvement pass bought recurrence by
flattening the lead: the lead interval entropy fell on 23 of 23 steps. Owner decision 160 now blocks a new crossing
whose normalised lead interval entropy (`melody.interval_entropy`: interval sizes binned 0..11 plus one bin for 12 and
above, 13 bins, Shannon entropy in bits divided by log2(13)) drops by more than 0.2. This feature earns recurrence the
way composers do, with a melodic sequence of a varied cell, instead of repeating identical small intervals.

## Clarifications

### Session 2026-12-17

Autonomous run (no questions asked; each answer is the recommended default, a reversible lead-side decision).

- Q: Where does each phrase of the sequence start in the register? → A: At the scale degree that centres the whole
  phrase's tonal realisation in [low, high] (ties: the lower start); a statement that would still leave the register
  moves by whole octaves, keeping its intervals.
- Q: When several exact transpositions qualify for a statement, which one is used? → A: The one nearest the statement's
  scale-step target (in semitones); ties: the one equal to the tonal shift, then the lower one.
- Q: Does the operator follow the chord map (chord-tone snap)? → A: No; it is chord-agnostic and in key only, so the
  exact interval pattern is never broken by a snap. Chord fitting stays with the existing apply and guard paths.
- Q: Which velocities are written? → A: 90 on the first note of each statement, 80 on the others.
- Q: What are the dev fixtures? → A: Three synthetic 8-bar leads on the catalogue fixture context (a varied stepwise
  line, an arch line with leaps, a wide-interval line); the window replaced is bars 5..8 (the last four bars).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - State a varied cell as an in-key melodic sequence (Priority: P1)

A person (or the Music session, an agent or an experiment) asks the generator catalogue for the operator
`seq_recurrence` on one lead lane over a span of bars. The lane receives a five-note cell with four varied intervals,
stated again and again, each statement moved by a fixed number of scale steps up or down (a melodic sequence), and every
note is a pitch of the key.

**Why this priority**: it is the operator itself (AC-1); nothing else works without it.

**Independent Test**: run the operator on the catalogue fixture context and check the notes: statements of five notes,
the cell's four intervals use the requested number of distinct interval sizes, every note is in the key's scale and in
the register, statements move by the requested scale step.

**Acceptance Scenarios**:

1. **Given** the catalogue fixture context (D minor, 8 bars, register 60..91) and default parameters, **When** the
   operator runs with seed 1, **Then** every note's pitch class is in D natural minor, every note lies in 60..91, the
   notes form consecutive five-note statements, and each statement's start degree differs from the previous one by the
   requested scale step (restarting at each phrase).
2. **Given** the same input, **When** the four intervals of the first statement are read, **Then** they contain no
   repeated pitch (no zero interval) and exactly `variety` distinct interval sizes (absolute semitones).
3. **Given** any statement whose exact (real) transposition of the first statement stays in key and in register within
   two semitones of its scale-step target, **When** the output is read, **Then** that statement repeats the first
   statement's four intervals exactly; otherwise it is the scale-step (tonal) transposition, still in key.

---

### User Story 2 - Raise recurrence without flattening the lead (Priority: P1)

A person replaces a span of an existing lead lane with the operator's output and checks the two CHART lead terms:
recurrence rises, and the normalised interval entropy falls by no more than 0.2 (owner decision 160).

**Why this priority**: it is the reason for the feature (AC-2); the operator is only useful if it passes the E1 guard.

**Independent Test**: on each fixture lead, replace the stated bar window with the operator's output and recompute
both terms on that lane the way CHART computes its lead terms (the top line of the lane, the melody metrics).

**Acceptance Scenarios**:

1. **Given** a fixture lead and its replacement window, **When** the window is replaced by the operator's output with
   default parameters, **Then** the lane's recurrence term is higher than before.
2. **Given** the same edit, **When** the normalised lead interval entropy is recomputed, **Then** it is at least the
   original value minus 0.2.
3. **Given** research's fixtures and checks (when supplied), **When** they are run unchanged, **Then** they pass; until
   they arrive the dev fixtures stand in and the README names the slot where research's fixtures go.

---

### User Story 3 - Contract, verification and replay (Priority: P2)

A maintainer finds the operator's parameters in the parameter-contract table, its row in the catalogue verification
matrix, and a deterministic replay test that gives the same notes for the same seed and input every time.

**Why this priority**: catalogue governance (AC-3); every catalogue operator carries these.

**Independent Test**: the catalogue contract and matrix checks pass with fresh committed files that list the operator,
and a replay test runs the operator twice per seed and compares a pinned fingerprint.

**Acceptance Scenarios**:

1. **Given** the committed contract table, **When** the parameter check runs, **Then** it lists one row per operator
   parameter with unit, range, default and the fingerprints at min, default and max, and reports the table fresh.
2. **Given** the committed verification matrix, **When** the matrix check runs, **Then** it has an entry for the operator
   (fixture hash, replay, state isolation, serial versus threaded, edge sweep) and reports it fresh.
3. **Given** a seed and the catalogue fixture input, **When** the operator runs twice, **Then** both outputs are
   identical and equal the pinned fingerprint.

### Edge Cases

- Span shorter than one statement: the statement is clipped at the span end; no note starts at or after the span end
  and a note that would sound past the span end is shortened to end there.
- Register too narrow for the cell: the cell is placed by whole octaves to fit; if no placement fits, the operator
  refuses with error code `seq_recurrence.register` instead of writing out-of-register notes.
- A research fixture on which the rule fails: the fixtures case fails and names the fixture and seed; fixtures and
  checks are never edited to pass (AC-4); the result goes to the lead.
- No real transposition stays in key (most statements of a diatonic sequence): the tonal transposition is used.
- Modes and minor keys: "in key" means the context's scale (the same scale the other catalogue engines use).
- Odd meters: statement length is counted in beats of the meter at the span start.
- Parameter values outside the declared ranges are refused by the registry, as for every catalogue operator.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The catalogue MUST offer a new operator with id `seq_recurrence`, category melody, role Lead, a provenance
  naming the melodic sequence technique (concept only, original implementation), registered beside the existing engines,
  with the open seed policy (the seed chooses the cell).
- **FR-002**: The operator MUST build one cell of five notes (four intervals) from the seed, with no zero interval and
  exactly `variety` distinct interval sizes in absolute semitones as first stated.
- **FR-003**: The operator MUST state the cell repeatedly on the one lane it writes, each statement moved by `seq_step`
  scale degrees from the previous one (downwards unless `ascending` is 1), restarting the sequence after `statements`
  statements (one phrase), until the span ends.
- **FR-004**: Each statement MUST be realised as an exact transposition of the first statement when one stays in the
  key's scale and in the register with its first note within two semitones of the first note of the statement's tonal
  transposition (the scale-step target); otherwise as the
  scale-step (tonal) transposition. Every note MUST be a pitch of the context's scale inside [low, high].
- **FR-005**: Statement rhythm MUST be fixed: a statement lasts `statement_beats` beats; the first four notes each last
  one eighth of the statement and the fifth note the remaining half. Velocity is 90 on each statement's first note and
  80 on the others.
- **FR-005a**: Each phrase starts at the scale degree that centres the phrase's tonal realisation in [low, high] (ties:
  lower); a statement still outside the register moves by whole octaves. Among qualifying exact transpositions the one
  nearest the scale-step target wins (ties: equal to the tonal shift, then lower). The operator does not snap to chords.
- **FR-006**: Parameters (all integers): `seq_step` 1..3 default 1 (scale degrees); `ascending` 0..1 default 0
  (switch); `statements` 2..6 default 4 (statements per phrase); `statement_beats` 2..8 default 4 (beats); `variety`
  3..4 default 3 (distinct interval sizes in the cell). Each MUST have an audited unit in the catalogue metadata.
- **FR-007**: Output MUST be deterministic for a given input, parameters and seed, and MUST NOT depend on unordered
  iteration (stable ordering only).
- **FR-008**: The parameter-contract table and the verification matrix MUST list the operator, regenerated by their
  tools, and every other generated catalogue file that counts or lists the operators MUST be regenerated in the same
  change; existing operators' entries and fingerprints MUST stay byte-identical.
- **FR-009**: A test MUST replay the operator (two runs per seed, seeds 1..3) and compare against pinned fingerprints.
- **FR-010**: A test MUST check AC-1 (in key, in register, five-note statements, cell variety, real/tonal rule) on the
  catalogue fixture input for seeds 1..5 and every parameter at min, default and max.
- **FR-011**: A test MUST check AC-2 on every fixture: replacing the fixture's window with the operator's output (default
  parameters, seeds 1..5) raises the lane recurrence term and keeps the normalised interval entropy at or above the
  original minus 0.2, both computed as CHART computes its lead terms (top line of the lane, the engine's melody metrics).
- **FR-012**: Dev fixtures (three synthetic 8-bar leads on the catalogue fixture context, window bars 5..8) MUST live
  under `tests/catalog/seq_recurrence/` with a README that names the slot
  (`tests/catalog/seq_recurrence/research/`) where research's fixtures and checks go, to be used as given (AC-4).
- **FR-013**: The operator MUST live in the Qt-free core and link no Qt.

### Key Entities

- **Cell**: five scale-degree offsets (four intervals) drawn from the seed; its first statement fixes the exact interval
  pattern.
- **Statement**: one realisation of the cell at a start degree, exact or tonal, with the fixed rhythm.
- **Phrase**: `statements` consecutive statements; the sequence restarts at each phrase.
- **Fixture**: a lead lane in a context plus a bar window to replace; dev fixtures now, research's fixtures later.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the catalogue fixture input, 100% of notes are in key and in register for seeds 1..5 and every
  parameter value at min, default and max.
- **SC-002**: On every dev fixture and seeds 1..5, the recurrence term rises (gain > 0) and the normalised interval
  entropy drop is at most 0.2; the measured gains and drops are recorded in the fixture README.
- **SC-003**: The parameter-contract table has 5 rows for the operator and the verification matrix has 1 entry for it;
  both checks report fresh.
- **SC-004**: Two runs with the same seed and input give identical output on 3 seeds, matching the pinned fingerprints.
- **SC-005**: No existing operator's fixture fingerprint, contract row or matrix entry changes.

## Assumptions

- "Recurrence term" and "interval entropy" are the CHART lead terms: the engine metrics `melody.motif_recurrence` and
  `melody.interval_entropy` on each lead lane's top line; the dev check uses one lead lane.
- The operator is a generator catalogue engine; replacing a window of an existing lane uses the existing apply paths
  (MGL engine cells, generator apply), so no new apply path is added.
- Research's fixtures are not yet supplied; dev fixtures (synthetic, written for this feature, no private chart or
  song) stand in, and research's arrive through the lead into the named slot.
- Exactly `variety` distinct sizes (not "at least") so that each parameter value changes the output, as the contract
  table expects; the lower bound 3 keeps the cell varied.
- The ledger binding and recording are the lead's (this branch does not edit the ledger).
