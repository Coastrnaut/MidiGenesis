# Feature Specification: MG-153 Motif language

**Feature Branch**: `worktree-agent-adefbcd3f17585aff` (spec directory `153-mg-153-motif-language`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-153 Motif language: Express pitch/interval/rest/duration motif, transform, phrase and recurrence references. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Stable motif identity and exact transforms; circular references refused. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What exactly is the motif identity function? → A: Version-tagged FNV-1a 64-bit over the canonical content string `mot1|` + items joined by `;`, each item `<midi>:<num>/<den>` or `r:<num>/<den>` (reduced whole-note fraction); printed as `mot1-` + 16 lowercase hex digits. Names, spellings, forms and lineage are excluded. A future change of the function must change the `mot1` tag, never silently alter values.
- Q: How are intervals, transforms and phrases written in text? → A: `INTERVALS D5 3 R -4` (start pitch, then signed semitone steps relative to the previous sounding pitch, `R` = rest); repeatable `TRANSFORM TRANSPOSE n | INVERT <pitch> | RETROGRADE | AUGMENT <ratio> | DIMINISH <ratio> | FRAGMENT a..b` items in a theme; `PHRASE name { NAME [op args]... ; REST <duration>; ... }`. New keywords: INTERVALS, PHRASE, REST, TRANSFORM (operation names are ordinary words, upper- or lowercase).
- Q: What is the JSON shape? → A: Theme fields `intervals` {`start` pitch, `steps` [int or "r"] (≥1)} and `transforms` [{`op` enum, `semitones`?, `axis`?, `factor`? (rational string), `from`?, `to`?}]; document field `phrases` [{`name`, `items` [{`ref` id, `transforms`?} or {`rest` duration}] (≥1)}]. Required arguments per op are semantic rules.
- Q: How do FROM, own content and rhythm combine? → A: Own MOTIF/INTERVALS content wins over the FROM source (FROM remains provenance); without own content the source's resolved notes are taken (rhythm included). An own RHYTHM replaces the lengths (count must match); an own motif without rhythm uses quarter notes. Transforms apply after that, in order.
- Q: How are identity stability and cycle refusal demonstrated? → A: Golden identities in `tests/fixtures/mgl/motif/golden.json`, recomputed by an independent FNV-1a implementation in the test; transform oracles hand-computed in `oracle.json`; seeded law checks over 1,000 random motifs; cycle fixtures (self, two-step, three-step, phrase-through-theme) and a negative manifest `cases.json`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write a motif by pitches or by intervals, with rests and durations (Priority: P1)

A composer writes a motif either as absolute pitches (`MOTIF D5 F5 R A5`) or as a start pitch plus
semitone steps (`INTERVALS D5 3 R 4`), each with a rhythm. MidiGenesis resolves both forms to the same
sequence of notes and rests with exact durations.

**Why this priority**: Every other motif operation starts from a resolved motif.

**Independent Test**: Resolve the pitch form and the interval form of the same motif and compare note by note.

**Acceptance Scenarios**:

1. **Given** `INTERVALS D5 3 R 4; RHYTHM 1/4 1/8 1/8 1/2`, **When** resolved, **Then** the notes are D5 (74), F5 (77), rest, A5 (81) with lengths 1/4, 1/8, 1/8, 1/2 of a whole note.
2. **Given** a motif with no rhythm, **Then** every item lasts a quarter note.
3. **Given** an interval motif that leaves the MIDI range, **Then** it is refused naming the item.

---

### User Story 2 - Stable motif identity (Priority: P1)

Every resolved motif has an identity derived only from its musical content (sounding pitches,
rests and exact durations). The same content always yields the same identity, whatever the
spelling (`D#5` vs `Eb5`), the form (pitches vs intervals), the motif's name or the build.

**Why this priority**: Acceptance requires stable identity; recurrence tracking depends on it.

**Independent Test**: Golden identities for fixture motifs are recorded once and compared on every run; equivalent spellings/forms compare equal; any change of one pitch or duration changes the identity.

**Acceptance Scenarios**:

1. **Given** the fixture motifs, **Then** their identities equal the recorded golden values.
2. **Given** `MOTIF D#5` and `MOTIF Eb5` with the same rhythm, **Then** their identities are equal.

---

### User Story 3 - Exact transforms (Priority: P1)

A composer derives motifs with an ordered list of transforms: transpose by semitones, invert around
a pitch, retrograde, augment or diminish durations by an exact ratio, and take a fragment. Results
are exact: pitches by integer arithmetic, durations by exact fractions.

**Why this priority**: Acceptance requires exact transforms.

**Independent Test**: For each transform, compare with a hand-computed oracle; check algebraic laws (retrograde twice = identity, invert twice around the same axis = identity, transpose +n then −n = identity, augment ×r then diminish ×r = identity).

**Acceptance Scenarios**:

1. **Given** D5 F5 A5 inverted around D5, **Then** D5 B4 G4.
2. **Given** lengths 1/4 1/8 augmented by 3/2, **Then** 3/8 3/16.
3. **Given** a fragment 2..3 of a four-item motif, **Then** items 2 and 3 only.

---

### User Story 4 - Phrases and recurrence references, with cycles refused (Priority: P1)

A composer assembles phrases from motif references, transformed references, rests and other
phrases (`PHRASE A { MAIN; MAIN TRANSPOSE 5; REST 1/4; ANSWER }`). MidiGenesis resolves the phrase,
reports every recurrence (which motif occurs where, with its identity), and refuses circular
references between phrases or derived motifs with the cycle named.

**Why this priority**: Acceptance requires circular references to be refused.

**Independent Test**: Resolve fixture phrases against a hand-computed oracle (notes, offsets, recurrence list); feed self-, two- and three-step cycles and check refusal.

**Acceptance Scenarios**:

1. **Given** a phrase with three references to the same motif (one transposed), **Then** the recurrence list has three entries at the correct offsets, two sharing the source identity and the transposed one with a different content identity but the same source identity.
2. **Given** `PHRASE A { B }` and `PHRASE B { A }`, **Then** the plan is refused with `mgl.motif.cycle` naming `A -> B -> A`.
3. **Given** a phrase referencing an undeclared name, **Then** an unknown-reference diagnostic with a suggestion.

### Edge Cases

- Motif given both as pitches and as intervals: refused (contradiction).
- A derived motif (FROM) with its own pitches: its own content is used and the transforms apply to it (the FROM link remains provenance only).
- Empty fragment ranges, zero or negative factors, factors larger than 64/1 or smaller than 1/64, inversion or transposition leaving MIDI 0..127: refused.
- Rest-only motifs are allowed (identity still defined); transposition and inversion leave rests unchanged.
- Theme and phrase names share one namespace; duplicates are refused.
- Very deep but acyclic reference chains (up to 64 levels) resolve; deeper chains are refused as too deep.
- Resolved phrase length is bounded (10,000 items); larger expansions are refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A theme (motif) MUST accept either pitches (`MOTIF`, existing) or a start pitch with semitone steps and rests (`INTERVALS`), plus an optional rhythm (existing), in text and JSON.
- **FR-002**: A theme MUST accept an ordered list of transforms: transpose (semitones), invert (axis pitch), retrograde, augment (ratio), diminish (ratio), fragment (inclusive 1-based range).
- **FR-003**: A new PHRASE statement MUST accept an ordered list of items, each a reference to a theme or phrase with optional transforms, or a rest with a duration.
- **FR-004**: The system MUST resolve each theme and phrase to an ordered list of notes/rests with exact durations (fractions of a whole note), applying derivation (FROM) and transforms in order.
- **FR-005**: Every resolved motif and phrase MUST carry a content identity that depends only on sounding pitches, rest positions and exact durations, computed by a fixed, documented function.
- **FR-006**: Phrase resolution MUST report every recurrence: referenced name, source identity, content identity after transforms, and start offset within the phrase.
- **FR-007**: Circular references among phrases, and among themes through FROM, MUST be refused with the cycle named; unknown references, duplicate names, out-of-range results, invalid transform arguments and over-limit expansions MUST be refused with stable `mgl.motif.*` codes, JSON paths and source locations.
- **FR-008**: Existing MGL fixtures, canonical JSON and diagnostics MUST remain unchanged; additions are optional fields/statements within MGL version 1.
- **FR-009**: Motif resolution MUST be available in the core-only build and perform no I/O.

### Key Entities

- **Motif note**: optional MIDI pitch (absent = rest) and exact length.
- **Resolved motif**: name, notes, content identity, lineage (source name and transform chain).
- **Phrase**: name, items (reference + transforms, or rest + duration).
- **Recurrence**: referenced name, source identity, content identity, offset.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture motifs and phrases match their golden identities on every run and build configuration.
- **SC-002**: 100% of transform oracle cases match exactly, and all four algebraic laws hold for at least 1,000 seeded random motifs.
- **SC-003**: 100% of cyclic fixtures (phrase self-reference, 2-step and 3-step phrase cycles, theme FROM cycles) are refused with the cycle named; no acyclic fixture is refused.
- **SC-004**: 100% of negative manifest cases report the expected code at the expected path.
- **SC-005**: All historical tests and fixtures remain green in Debug, Release and core-only builds.

## Assumptions

- Pitches use scientific pitch notation with C4 = MIDI 60 (existing MG-150 rule); intervals are semitones.
- The existing `DEVELOPMENT` field stays a generator hint; it does not transform the resolved motif.
- Non-goals: generating motifs, melodic analysis, placing phrases on tracks or bars (MG-157), scale-degree (diatonic) transposition, copying melodies from existing works.
