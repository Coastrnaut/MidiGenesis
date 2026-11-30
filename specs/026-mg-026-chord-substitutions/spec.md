# Feature Specification: MG-026 Chord substitutions

**Feature Branch**: `main` (spec directory `026-mg-026-chord-substitutions`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-026 Chord substitutions: Implement diatonic substitutions, borrowed chords, tritone substitution as optional jazz rule. Acceptance: Preserve locked harmony and report substitutions and constraints."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Is tritone substitution default? → A: No; it is an optional jazz rule (opt.tritone).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Substitutions colour harmony without touching locks (Priority: P1)

Diatonic, borrowed and optional tritone substitutions apply to unlocked chords and every change is reported.

**Why this priority**: Variation without breaking user locks.

**Independent Test**: Locked chords unchanged; records match changes; tritone only when enabled.

**Acceptance Scenarios**:

1. **Given** locked chords, **When** substitution runs at probability 1, **Then** they are unchanged
2. **Given** V7 with tritone disabled, **When** substitution runs, **Then** no change

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Diatonic, borrowed and tritone substitution rules MUST be available and individually switchable.
- **FR-002**: Locked chords MUST never change.
- **FR-003**: Each substitution MUST be recorded with index, from, to and rule.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 locked changes.
- **SC-002**: Records 100% consistent.

## Assumptions

- Western 12-TET theory; microtonal systems out of scope.
