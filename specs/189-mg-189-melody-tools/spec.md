# Feature Specification: MG-189 Melody tools

**Feature Branch**: `worktree-agent-a1868057dddcdd166` (spec directory `189-mg-189-melody-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-189 Melody tools: Expose motif generation, phrase development, constrained melody, variation and counterpoint. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Exact spans, pitch range and deterministic seed. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, classes and capabilities? → A: Read-only (`catalog.read`): `melody.motif`, `melody.phrase`,
  `melody.constrained`, `melody.vary`, `melody.counterpoint`. Candidate write (`candidate.write`, `score.read`):
  `melody.apply_motif` (MGL `replace_motif`).
- Q: How exactly is the span defined and enforced? → A: Span = ticks [start of `start_bar`, start of `start_bar + bars`)
  from the stated meter (MG-187 context: `start_bar` 1-based, `bars` 1..64). After generation every note is post-processed in
  this order: notes starting outside the span are dropped; notes ending after the span end are shortened to end exactly there;
  pitches outside `low..high` are moved by octaves into the register when it spans at least 12 semitones, otherwise dropped. The
  result reports `adjustments` {`shortened`, `folded`, `dropped`}. Each tool's oracle in tests is independent: span and register
  are recomputed from the request and every note checked.
- Q: Where does the motif's tonic pitch come from? → A: The tonic pitch class of the key placed in the octave nearest the
  centre of the register (at or below the centre); reported in provenance as `tonic_pitch`.
- Q: What does the counterpoint tool take and return? → A: `cantus` 2..64 MIDI pitches (one per bar from `start_bar`, each
  lasting one bar), `strict` (default true); the counterpoint is written above the cantus (the theory library writes the upper
  voice; a lower counterpoint is obtained by passing the upper line as the cantus), register `low..high` for the counterpoint (default 48..84);
  returns the counterpoint pitches, notes for both voices, and the first-species rule violations found by the checker (expected
  empty in strict mode). The cantus itself must lie in 0..127; `bars` is derived from the cantus length.
- Q: What does variation accept? → A: `notes` 1..512 {`start`, `duration`, `pitch`, `velocity`} in ticks (PPQ 480) that must lie
  inside the span and register (else `mcp.melody.span`/`mcp.melody.register`), amounts `ornament`, `passing`, `neighbor`,
  `syncopation`, `octave` 0..1 (library defaults 0.2, 0.3, 0.2, 0.2, 0.1). Output is confined like every other tool.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write melodic material that fits exactly where it is asked (Priority: P1)

Claude asks for a motif, a pair of developed phrases (call and response, antecedent and consequent, question and answer), a
melody that obeys stated constraints (range, largest leap, ending note, chord tones on strong beats), a variation of a given
line, or a first-species counterpoint above a given line. Every request names a key, meter, chords, a bar span and a register.
The returned notes lie exactly inside the bar span and the register, and the same request with the same seed always gives the
same notes.

**Why this priority**: "Exact spans, pitch range and deterministic seed" is the acceptance; material that spills past its bars
or register cannot be placed safely in a song.

**Independent Test**: For each tool and several seeds, spans, meters and registers, check every note's start and end against the
span boundaries and its pitch against the register; repeat requests and compare byte for byte.

**Acceptance Scenarios**:

1. **Given** a span of bars a..b and a register low..high, **When** any melody tool runs, **Then** every note starts at or after
   the start of bar a, ends at or before the end of bar b, and has a pitch within low..high.
2. **Given** the same request and seed twice, **Then** the results are identical; **given** different seeds, **then** at least one
   of several seeds gives different material for the random tools.
3. **Given** a constrained-melody request, **Then** no leap exceeds the stated maximum and the last note has the requested
   pitch class.
4. **Given** a cantus firmus, **Then** the counterpoint has one note per cantus note above it, inside the range, with
   no first-species rule violation reported.
5. **Given** a line to vary, **Then** the variation stays inside the line's span and register.

---

### User Story 2 - Put a motif into a project as a candidate (Priority: P2)

Claude replaces the motif of a plan theme in an opened project with a new pitch and rhythm sequence (for example one produced by
the motif tool). The change is a temporary candidate made by the transactional change mechanism; locks and the base revision are
respected and nothing is written to disk.

**Independent Test**: Replace a theme's motif (candidate created, project unchanged, the theme's track re-tiled); repeat with
the theme's track locked and with a stale revision (refused, no candidate).

**Acceptance Scenarios**:

1. **Given** a plan theme and a valid motif, **Then** a candidate holds the new theme and the project is unchanged.
2. **Given** a locked track playing the theme, a stale revision or an unknown theme, **Then** the request is refused with a typed
   reason and no candidate is stored.

### Edge Cases

- Register narrower than an octave: notes outside it cannot be folded by octaves and are dropped (reported), never clamped silently.
- A generated note beginning before the span or at/after its end is dropped; a note reaching past the end is shortened; counts
  are reported.
- A line to vary with notes outside the stated span or register is refused.
- A constrained melody that cannot satisfy its constraints, or a counterpoint that cannot be found: typed refusal.
- Motif pitch names and rhythm lengths must match; invalid pitch names or durations are refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST offer motif generation (length, seed, context) returning the motif (scale degrees, durations) and its
  placement as notes, plus pitch names and rhythm values usable as an MGL theme.
- **FR-002**: The server MUST offer phrase development of a seed motif into a pair of phrases of a chosen type and length.
- **FR-003**: The server MUST offer constrained melody generation with range, largest leap, ending pitch class, chord tones on
  strong beats, grid density and search width.
- **FR-004**: The server MUST offer variation of a given line with ornament, passing, neighbour, syncopation and octave amounts.
- **FR-005**: The server MUST offer first-species counterpoint above a cantus firmus with range limits and report any rule
  violations of the result.
- **FR-006**: Every note returned by these tools MUST lie within the requested bar span (start inclusive, end inclusive of the
  last bar) and register; generator output outside them is shortened, octave-folded or dropped and the adjustments are reported.
- **FR-007**: All randomness MUST come from the explicit seed; identical requests MUST give identical results.
- **FR-008**: A motif replacement tool MUST create a workspace candidate replacing a plan theme's motif only through the
  transactional change mechanism (locks and base revision enforced; nothing written to disk).
- **FR-009**: Melody tools are read-only except the replacement tool (candidate write); no shell, file, network or process
  capability; results are bounded.

### Key Entities

- **Span**: start bar, bars, register (low, high); derived tick window.
- **Melody result**: notes (start, duration, end, bar, tick in bar, pitch, velocity), adjustments (shortened, folded, dropped),
  provenance (tool, seed, parameters, context).
- **Motif**: degrees, durations, pitch names, rhythm values.
- **Motif replacement**: theme name, pitch names (or rests), rhythm values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Across at least 5 tools × 5 seeds × 3 span/register/meter settings, 100% of returned notes lie inside the span and
  register.
- **SC-002**: 100% of repeated requests are identical; random tools produce different output for at least one of five seeds.
- **SC-003**: Constrained melodies respect the maximum leap and ending pitch class in 100% of successful runs; counterpoints report
  no rule violations in strict mode.
- **SC-004**: Motif replacement creates a candidate with the project unchanged; locked and stale requests are refused 100% of the
  time; existing tests stay green in Debug, Release and core-only builds.

## Non-goals

- No new melodic algorithms, no audio, no writing candidates to disk (MG-194), no exact-note patch insertion into tracks (not in
  the transaction vocabulary).

## Assumptions

- MG-183..MG-188 exist; the melody generators (motifs, phrase pairs, constrained search, variation, first-species counterpoint) and
  the MGL `replace_motif` transaction are reused unchanged.
