# Feature Specification: MG-1473 Restyle selected bars, keeping motif relations

**Feature**: `1473-mg-1473-evaluation-melody-and-motif-musician-create` · **Created**: 2026-12-13 · **Status**: Implemented (tests written, not run)
**Input**: ledger AC-1 of MG-1473 (source CAP-0150); lead's sorted list of 2026-12-12 21:17 EST, group 5.

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a songwriter I want to restyle a few bars of my melody without touching the rest, and a sequence I wrote should stay a sequence.

1. **Given** `midigenesis restyle SONG --track lead --bars 1-5`, **Then** only bars 1-5 change (AC-1).
2. **Given** bars 2 and 3 are a sequence of bar 1 (same rhythm, one scale step up each) and bar 5 repeats bar 4, **Then** after restyling they still are: same rhythm as the restyled bar before, every pitch moved by the same scale steps (AC-1).

### Edge Cases

- Relations are found between selected bars of equal length; a pitch out of the scale prevents a relation.
- A relation between the bar before the selection and its first bar is not kept (the first bar is restyled on its own).
- A locked note in the selection, a locked track, a reversed or negative selection, amounts outside 0..1: refused.

## Requirements

- **FR-001**: Relation of bar b to b-1: same onsets and durations relative to the bar, every pitch moved by the same number of scale steps (0 = repetition).
- **FR-002**: The first bar of each chain is restyled with the seeded variation (ornament, passing, neighbour, syncopation, octave amounts), notes kept inside the bar; each later bar of the chain is rebuilt from the restyled bar before it by the same move.
- **FR-003**: Notes outside the selection are returned exactly; the command prints the relations kept.

## Success Criteria

- **SC-001**: `core.melody.restyle_bars_keeps_relations` (the ledger name) and `cli.restyle` pass in the owner's final test run.
- **SC-002**: No existing output changes (new command and functions only).

## Clarifications

### Session 2026-12-13

- Q: Which restyle? → A: the existing seeded variation (`gen::vary`) with its five amounts; the person picks the amounts and seed.
- Q: Relations across the selection edge? → A: not kept (documented edge case); only relations among selected bars.
