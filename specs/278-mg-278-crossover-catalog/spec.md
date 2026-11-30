# Feature Specification: MG-278 Crossover catalog

**Feature Branch**: `worktree-agent-aa0a7f043a17cf4b0` (spec directory `278-mg-278-crossover-catalog`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-278 Crossover catalog: Add section, phrase, rhythm, harmonic and motif crossover with alignment and repair. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No invalid score; provenance retained. Use existing MidiGenesis code and preserve historical gates."

## Context

Before this feature there is one crossover: the round-1 MG-090 section-aligned crossover. It requires identical
forms and track roles in identical order, takes whole sections from either parent, and records only a text log.
It stays unchanged, so evolution and campaign fixtures are preserved. This feature adds a separate catalog of
five crossover kinds that align parents that differ (form, key, track order), repair the child, and record
note-level provenance.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: How does an A bar find its B bar? → A: Each A section maps to a B section (first unused same label, else same index, else none). A bar at offset j inside an A section maps to bar (j mod m) of the mapped B section of m bars. Without a mapped B section (or when A has no sections), A bar i maps to B bar i mod (B's bar count). Time shift = A bar start - B bar start.
- Q: What exactly is replaced inside a unit? → A: On the paired child track, A's editable notes (track unlocked, note unlocked, onset in the unit's bars, onset not in a locked section) are removed, and the paired B track's notes whose onset lies in each aligned B bar are inserted, shifted and transposed. Bars inside locked sections are skipped. Chords are handled the same way, with chord locks. Locked A material always stays.
- Q: How are units and tracks chosen? → A: Uniformly by seed among the eligible units (sections, phrases, bars) that have editable A material, or for chords editable A chords, and aligned B material. The track option (-1 = automatic) picks uniformly among A tracks that have a role partner in B and editable material; rhythm and motif use pitched tracks only. With no eligible unit or track: `crossover.locked` when A has material for the kind but all of it is locked, else `crossover.no_material`.
- Q: What does the provenance of rhythm and motif children say? → A: Rhythm: each inserted note's origin is parent B (timing source note) plus the A note whose pitch it takes (pitch source); onset = B onset + shift, duration = B duration (clipped), velocity = B velocity, pitch = the pitch-source pitch. Motif: transposition = A's first pitch in the bar - B's first motif pitch; a note whose pitch then changed by snapping to the scale or octave folding is flagged repaired.
- Q: Can A notes be repaired? → A: Only by harmonic repair. Their origin stays parent A with the same identity and is flagged repaired; only the pitch may differ. Every other A-origin note is identical to A.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recombine two candidates at a musical unit (Priority: P1)

A search procedure (or a producer comparing two candidates) combines parent A and parent B at a chosen musical
unit: whole sections, one melodic phrase, the rhythm of one part under the pitches of another, the chord
progression of a section, or the opening motif. The child is based on parent A. It carries B's material in the
chosen unit, aligned to A's key, bar grid and tracks, and repaired so it is always a valid score.

**Why this priority**: Recombination at meaningful units is the second variation operator of evolutionary
search (after mutation, MG-277). The round-1 operator refuses most real parent pairs.

**Independent Test**: for every kind, many seeds and several parent pairs (same form, different forms,
different keys, different track order), the child passes score validation, keeps A's form, meter and key,
and every note's origin is recorded.

**Acceptance Scenarios**:

1. **Given** two compatible parents and a kind, **When** crossover runs with seed s twice, **Then** both children and both provenance records are identical.
2. **Given** any successful crossover, **Then** the child has no validation errors, keeps A's sections, meter, tempo and key, and has one origin record per note.
3. **Given** B in a different key, **Then** B's material is transposed by the shortest interval between the tonics, and the transposition is recorded.

---

### User Story 2 - Provenance is retained (Priority: P1)

A reviewer must be able to tell, for every note and chord of the child, which parent and which source note or
chord it came from, how it was moved (transposition, time shift) and whether repair changed it.

**Acceptance Scenarios**:

1. **Given** a child, **Then** every note has exactly one origin: parent A with the identical note (same identity), or parent B with the source note identity, transposition and time shift, and a repaired flag.
2. **Given** an origin from B that was not repaired, **Then** child pitch = source pitch + transposition and child onset = source onset + shift, with the same duration and velocity.
3. **Given** a child, **Then** the parents' identifiers and the kind are recorded in the child's lineage metadata, together with a span list (unit, bars, parent).

---

### User Story 3 - Locks and errors (Priority: P2)

A user who locked parts of parent A expects them in the child unchanged. Incompatible parents or impossible
requests return typed errors and no child.

**Acceptance Scenarios**:

1. **Given** locked tracks, notes, chords or sections in A, **Then** that material is in the child unchanged, and no B material is placed in a locked section or on a locked track.
2. **Given** parents with different ticks per quarter or different meters, **Then** `crossover.incompatible`.
3. **Given** a kind whose material is entirely locked in A, **Then** `crossover.locked`; when A or B lacks material for the kind, **Then** `crossover.no_material`.

### Edge Cases

- B shorter or longer than A: bars are mapped by section label, then by index, tiling B's bars cyclically.
- No track of B shares a role with a track of A: track-based kinds return `crossover.no_material`.
- B notes that cross the end of the replaced span are clipped there (repair).
- B pitches outside A's role range are folded by octaves into the range (repair, flagged).
- Inserted notes with the same pitch overlapping a later onset are shortened to end there (repair).
- Children above the size bound: `crossover.size_limit`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST provide five crossover kinds: section, phrase, rhythm, harmonic, motif, each with a stable name.
- **FR-002**: Crossover MUST take parent A, parent B, their identifiers, a kind, an optional track of A, and a seeded random stream, and MUST return a child with provenance or a typed error.
- **FR-003**: The child MUST start as a copy of A. It keeps A's title, tempo map, meter map, key, sections and metadata, and all of A's material outside the replaced units, with A's note identities.
- **FR-004**: Alignment: equal ticks per quarter and equal meters at every bar used (else `crossover.incompatible`); key: B material is transposed by the shortest signed interval (-6..+5) from B's tonic to A's tonic; tracks: each A track pairs with the first unused B track of the same role, in order; bars: an A section maps to the first unused B section with the same label, else the B section with the same index, else the whole of B, with B bars tiled cyclically.
- **FR-005**: Kinds:
  - **section**: each A section independently takes B's material (all paired tracks and chords) with probability 1/2; at least one section comes from B and, when A has two or more sections, at least one from A.
  - **phrase**: on one paired track, A's phrases are split by rests of at least one beat; one phrase's bar span is replaced by B's aligned bars on the paired track.
  - **rhythm**: on one paired pitched track, in one A section, the child takes B's onsets, durations and velocities, and keeps A's pitch sequence in onset order, reused cyclically.
  - **harmonic**: in one A section, the chords are replaced by B's aligned chords (transposed). Repair: unlocked notes of A's harmonic-role tracks (piano, pad, chords, strings, guitar, bass) in that section whose pitch class is not in the new chord at their onset move to the nearest chord tone.
  - **motif**: B's motif (its paired track's notes in its first bar with notes) replaces A's editable notes in one bar of the paired track. It is transposed so its first pitch equals the first pitch A had in that bar, then snapped to A's key scale (repair).
- **FR-006**: Repair MUST guarantee a valid score: durations clipped at the end of the replaced span (minimum 1 tick), pitches folded by octaves into the paired A track's role range, same-pitch inserted notes shortened at the next same-pitch onset (dropped if empty), velocities clamped 1..127. Every repaired note is flagged in its origin.
- **FR-007**: A's locked tracks, locked notes, locked chords and the content of locked sections MUST be identical in the child. Units overlapping a locked section exclude it.
- **FR-008**: Errors: `crossover.incompatible`, `crossover.no_material`, `crossover.locked`, `crossover.bad_options` (track index out of range or without a partner), `crossover.size_limit` (more than 200 000 notes), `crossover.invalid_result` (defensive). No partial child is returned.
- **FR-009**: Deterministic: identical inputs and seed give identical children and provenance.
- **FR-010**: The round-1 crossover is unchanged; the catalog is Qt-free and network-free.

### Key Entities

- **CrossoverKind**: section, phrase, rhythm, harmonic, motif.
- **NoteOrigin**: child note id, parent (A or B), source note id, transposition, time shift, repaired.
- **ChordOrigin**: child chord index, parent, source chord index, transposition.
- **ProvenanceSpan**: kind unit (section label, phrase, bar), child bars, parent, child track (or chords), source bars.
- **CrossoverChild**: child composition, note origins, chord origins, spans, repairs (text), transposition.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 validation errors over at least 500 children (5 kinds × 4 parent pairs × at least 25 seeds).
- **SC-002**: 100% of child notes and chords have an origin; 100% of unrepaired B origins match the exact transposition and shift formula.
- **SC-003**: 100% of A's locked material is identical in the child under lock fixtures.
- **SC-004**: All error cases return their typed error.
- **SC-005**: Existing evolution and campaign tests pass unmodified.

## Non-Goals

- No claim that a child is musically better; no learned recombination; no change to `evolve()`.

## Assumptions

- Phrase rests are measured in quarter notes (one beat = ppq ticks).
- Modes are not reconciled: when A and B use different scale names, only the tonic is aligned and this is recorded as a repair note.
