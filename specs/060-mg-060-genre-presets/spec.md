# Feature Specification: MG-060 Genre presets

**Feature Branch**: `main` (spec directory `060-mg-060-genre-presets`)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-060 Genre presets: Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental. Acceptance: All presets generate valid MIDI with documented style targets and no copied songs."

## Clarifications

### Session 2026-11-29

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: Artist references? → A: None: presets describe genre traits only (tempo, harmony, rhythm, texture); no artists or songs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Original genre presets (Priority: P1)

Ten presets generate valid multitrack MIDI with documented style targets through a deterministic song engine.

**Why this priority**: Mathematical composition engine required by the catalog and song engine.

**Independent Test**: 10 presets with ≥3 style targets; all generate valid MIDI that round-trips; deterministic; five-minute reference spec; request validation.

**Acceptance Scenarios**:

1. **Given** each preset, **When** composed with seed 11, **Then** valid MIDI with all roles non-empty
2. **Given** the 160-bar trance spec, **When** composed, **Then** 300 s, seven roles, recurring theme, climax densest

### Edge Cases



## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Ten genre presets MUST exist with documented style targets and no artist imitation.
- **FR-002**: Every preset MUST generate valid, round-trippable MIDI.
- **FR-003**: The song engine MUST be deterministic for a seed.
- **FR-004**: Invalid tempo, form, strategy or role requests MUST be refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10/10 presets valid.
- **SC-002**: Reference fixture passes.

## Assumptions

- Listening quality of generated songs is unverified; only structural/technical acceptance is claimed.
