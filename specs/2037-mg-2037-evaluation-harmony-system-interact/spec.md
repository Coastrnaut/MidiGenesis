# Feature Specification: MG-2037 Half-cadence note on the bar's chord

**Feature**: `2037-mg-2037-evaluation-harmony-system-interact` · **Created**: 2026-12-13 · **Status**: Implemented (tests written, not run)
**Input**: ledger AC-1 of MG-2037 (CAP-0455); lead's sorted list of 2026-12-12 21:17 EST, group 5.

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a songwriter using phrase pairs I want the half-cadence note to belong to the chord of its bar, instead of a fixed scale degree that clashes when the chord is not V.

1. **Given** an antecedent-consequent pair with the opt-in on and F major under the half cadence, **Then** the ending is F (a tone of F), not the fixed G (AC-1).
2. **Given** V under it, **Then** the fixed ending stays (already a chord tone).

### Edge Cases

- No chord under the ending, or no scale tone of the chord within four degrees: the fixed degree stays.
- Off (default): every stored song and seed keeps its notes.

## Requirements

- **FR-001**: Opt-in `cadenceOnChord`: the first phrase's ending moves to the nearest scale degree whose pitch is a tone of the chord sounding at the ending's start (ties go down); the result reports the degree used and whether it moved.
- **FR-002**: Reachable from the phrase-pair engines (`cadence_on_chord` parameter on `call_response`, `antecedent_consequent`, `question_answer`) and the MCP tool `melody.phrase` (`cadence_on_chord`, output `first_end_moved`).

## Success Criteria

- **SC-001**: `backlog.cap_0455.ac01_choose_half_cadence_note_bar_chord` (the ledger name) passes in the owner's final test run.
- **SC-002**: Default outputs unchanged (strategy hashes in the catalog unchanged).

## Clarifications

### Session 2026-12-13

- Q: Which note is "the half-cadence note"? → A: the ending note of the first phrase of a phrase pair (antecedent's half cadence; call and question endings follow the same rule).
- Q: Which chord tone? → A: the nearest scale degree to the fixed one, ties down (a step down to a chord tone is the usual voice-leading choice).
