# Feature Specification: MG-1477 Harmonicity dial on the melody generator

**Feature**: `1477-mg-1477-evaluation-melody-and-motif-musician-interact-part-2` · **Created**: 2026-12-13 · **Status**: Implemented (tests written, not run)
**Input**: ledger AC-2 of MG-1477; lead's sorted list of 2026-12-12 21:17 EST, group 5.

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a songwriter or an AI writing a melody I want one dial for how strongly the line sits on the chords, and the measured chord-tone share should follow it.

1. **Given** the `chord_tone_weighted` melody engine with `harmonicity` 16 and the same seed as with 1, **Then** `harmony.chord_tone_ratio` is higher (AC-2).
2. **Given** no dial, **Then** the notes are exactly those of every stored song (the 4:1 weight it always used).

### Edge Cases

- Values outside 1..16 are refused by the engine registry (`registry.param_range`).
- No chord map: the dial has no effect (every pitch weighs 1), as before.

## Requirements

- **FR-001**: `chord_tone_weighted` takes an opt-in parameter `harmonicity` (1..16, default 4): the weight of a chord tone of the sounding chord against other scale pitches.
- **FR-002**: Default 4 gives the output every stored song was made with.
- **FR-003**: Reachable wherever engine parameters are (MGL `PARAM harmonicity`, the strategy catalog row).

## Success Criteria

- **SC-001**: `core.melody.harmonicity_dial` (the ledger name) passes in the owner's final test run: per seed 1..5, ratio at 16 > ratio at 1; pooled 1 < 4 < 16; default equals 4; 17 refused.
- **SC-002**: Stored outputs unchanged (the strategy hash in the catalog stays `20e29f21dcd1`).

## Clarifications

### Session 2026-12-13

- Q: Which melody generator gets the dial? → A: `chord_tone_weighted`, the lead/winds/brass engine whose choice is already a chord-tone weight; the dial exposes that weight.
- Q: Range? → A: 1 (no preference) to 16 (nearly only chord tones), default 4.
