# Feature Specification: MG-013 Composition schema

**Feature Branch**: `main` (spec directory `013-mg-013-composition-schema`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-013 Composition schema: Versioned song, sections, motifs, chords, track roles, constraints, seed and metadata. Acceptance: JSON schema migration and unknown-version refusal with deterministic serialization."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Unknown newer schema version? → A: Refused with schema.unknown_version; never guessed.
- Q: Serialization order? → A: Sorted keys, shortest round-trip doubles, compact positional note arrays.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Versioned, deterministic song documents (Priority: P1)

Songs serialize to versioned JSON including sections, motifs, chords, roles, constraints, seed and metadata; older versions migrate and unknown versions are refused.

**Why this priority**: Projects, exports and reproducibility depend on stable serialization.

**Independent Test**: Round trip byte-identical; v0 migration; v99 refusal; parser negative cases.

**Acceptance Scenarios**:

1. **Given** a composition, **When** serialized, parsed, re-serialized, **Then** the bytes are identical
2. **Given** a schemaVersion 99 document, **When** loaded, **Then** it is refused

### Edge Cases

- Duplicate keys, deep nesting, oversized input and unpaired surrogates are rejected.
- Out-of-range field values fail load.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Documents MUST carry schema id and integer version.
- **FR-002**: Serialization MUST be deterministic.
- **FR-003**: Older versions MUST migrate; newer/unknown MUST be refused.
- **FR-004**: Parsing MUST be bounded (bytes, depth, elements).
- **FR-005**: All score fields incl. locks, motifs, chords, key changes MUST round trip.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Byte-identical round trip.
- **SC-002**: v0 migration preserves PPQ and tempo.
- **SC-003**: 6 parser negative cases rejected.

## Assumptions

- Constraint objects beyond locks arrive with generator settings (MG-051).
