# Feature Specification: MGL decompile keeps unequal chord splits in a bar

**Feature Branch**: `feat/g011-mgl`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-1963 (CAP-0409 part 2, source E-IDEA-0008 from docs/lab/engineering/autocreator.md:616). AC-2:
decompiling a bar with two chords gives a plan with both chords at their beats (test `mgl.decompile_two_chords`; fail:
only the first chord of the bar is kept).

## Background

MGL harmony writes several chords in one bar as equal parts (`F G` = two halves). `midigenesis mgl decompile` keeps a
bar's chords only when they split it equally. A bar holding C for three beats and G for one (common in songs and in
re-imported MIDI with chord marks) makes the decompiler drop the whole harmony of the song with
`mgl.decompile.chord`, so FOLLOW HARMONY, cadence and chord-tone checks lose their reference after re-import.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: Is the same-chord merge of FR-004 applied to both sides of every round-trip comparison? → A: yes; it is part of
  the projection, so plans that already write `C C` compare as before (both sides merge alike).
- Q: Do locked chords change? → A: no; the existing `mgl.decompile.lock` note is unchanged.
- Q: Is the 16-part cap a product limit of MGL? → A: no; it is a decompile limit only; hand-written plans keep their
  current rules.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Unequal chords in a bar survive decompile (Priority: P1)

A musician re-imports a song whose bar holds C for three beats and G for one and gets a plan whose harmony carries both
chords at those beats.

**Why this priority**: the whole harmony is lost today for one such bar.

**Independent Test**: decompile a planted project whose bar 1 has C (beats 1-3) and G (beat 4); read the HARMONY line
and compile it back.

**Acceptance Scenarios**:

1. **Given** a 4/4 bar with C for 3 beats and G for 1 beat, **When** decompiled, **Then** the plan's harmony bar is
   `C C C G` (equal quarter parts), so G starts at beat 4 and C covers beats 1-3 (AC-2).
2. **Given** that plan, **When** compiled again, **Then** the chord facts per tick (symbol sounding at each tick) equal
   the original song's, and the round-trip projection is equal.
3. **Given** bars that already split equally (`F G`), **When** decompiled, **Then** the output is unchanged (`F G`).
4. **Given** a bar whose chords leave a gap or need more than 16 equal parts, **When** decompiled, **Then** the harmony
   is dropped with `mgl.decompile.chord` as today.

### Edge Cases

- A 3/4 bar with C for 2 beats and G for 1 gives `C C G`.
- A 6/8 bar (6 eighth slots) with chords at eighths 1 and 4 gives `C G` (equal halves, unchanged form).
- A chord spanning a bar line is cut per bar first (as today), then the bar is split.
- Parts must be a whole number of ticks; a bar whose length is not divisible by the part count is not represented.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a bar's chord pieces cover the whole bar without gaps but unequally, the decompiler MUST write the bar
  as N equal parts, where N is the bar length divided by the greatest common divisor of the piece boundaries (measured
  from the bar start), each piece's symbol repeated over the parts it covers.
- **FR-002**: N MUST be at most 16 and the bar length MUST divide evenly into N parts; otherwise the existing refusal
  (`mgl.decompile.chord`, harmony dropped) applies.
- **FR-003**: Bars with equal splits MUST decompile exactly as before.
- **FR-004**: The round-trip projection MUST treat adjacent pieces of the same chord within a bar as one piece, so a
  decompiled `C C C G` bar equals the original C (3 beats) + G (1 beat).
- **FR-005**: The MGL versioning record MUST list the decompile output change with a version-corpus note.

### Key Entities

- **Chord piece**: a chord cut to one bar (start, end, symbol).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted 3+1 bar decompiles with both chords at beats 1 and 4 (test `mgl.decompile_two_chords`).
- **SC-002**: The planted song round-trips through decompile and compile with an equal projection.
- **SC-003**: All existing decompile tests pass unchanged.

## Assumptions

- Repeating a symbol is the way MGL 1 expresses an unequal split today; no grammar change (reversible decision; a
  duration form such as `C:3 G:1` can come later as its own MG id).
- 16 parts per bar is the cap (a 4/4 bar in sixteenths); finer splits are rare and stay refused.
