# Feature Specification: "Use variant" refuses a stale variant and adopts only what the variant changed

**Feature Branch**: `feat/mg-3575-3579-protect-writes`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Codex steer d40c4f92a, "Combined decision for PM and engineering", section 1: "Use variant" passes the entire candidate composition to the song (src/gui/panels.cpp:227-230 on integration); if the person edited the song after the preview, refuse stale adoption. Owner, 23:30 EST: only an approved, scoped change reaches the active take.

## Today

Generate > Make variations fills the Variations panel with versions of the open song, each with one part made again. "Use selected" replaces the whole song with the chosen version, even when the person has edited the song since the variations were made. Those edits are lost without a word.

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (BUILD-1000 run).

- Q: When is a variant stale? → A: When the song is no longer the version the variations were made from (another revision of the song). The refusal is `variant.stale`: "the song changed after these variations were made; nothing was changed. Make variations again."
- Q: What is adopted? → A: Only the notes of the parts (tracks) whose notes the variant changed, across the whole song. The variant's other differences (its lineage note, a part's recorded engine name, chords, tempo, other parts) are not adopted.
- Q: What if the variant is not a version of the open song? → A: When its parts are not the open song's parts (by identity), it is refused with `variant.other_song`, and nothing changes. Opening it as a song of its own stays possible elsewhere.
- Q: What if a variant changes nothing? → A: Refused with `variant.unchanged`.
- Q: Locks? → A: Locked notes, locked parts, locked sections and region locks are checked as for any scoped change; a variant that would change them is refused (`regen.lock_violation`) and nothing changes.
- Q: Does a stale list disappear? → A: No. The list stays for listening and comparing; every use is refused until variations are made again.
- Q: How does the person see the refusal? → A: In a line of text under the Variations table.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Use a fresh variant (Priority: P1)

The person makes variations and uses one without editing in between.

**Why this priority**: the normal path must keep working.

**Independent Test**: make variations, use one, undo.

**Acceptance Scenarios**:

1. **Given** fresh variations, **When** the person uses one, **Then** the notes of the part it changed become the song's notes, everything else stays, and it is one undo step.
2. **Given** that step, **When** the person undoes it, **Then** the song is exactly as before.

### User Story 2 - A stale variant is refused (Priority: P1)

**Why this priority**: adopting it would silently drop the person's later edit.

**Independent Test**: make variations, edit a note by hand, use a variant.

**Acceptance Scenarios**:

1. **Given** variations made before a hand edit, **When** the person uses one, **Then** it is refused with `variant.stale`, the hand edit stays, and the song is unchanged.

### User Story 3 - A song that is not a variant is refused (Priority: P2)

**Acceptance Scenarios**:

1. **Given** candidates that were not made from the open song, **When** the person uses one, **Then** it is refused with `variant.other_song` and nothing changes.

### Edge Cases

- A variant that would change a locked note or a note in a locked section: refused, nothing changes.
- Variations made on an empty song: none are made (unchanged behaviour).
- A stale list stays visible; comparing still works; only using is refused.
- The candidate list is replaced by a new "Make variations": the new list records the song as it is then.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Making variations MUST record which version of the song they were made from.
- **FR-002**: Using a variant when the song is another version MUST be refused with `variant.stale`, and the song left unchanged.
- **FR-003**: Using a candidate whose parts are not the open song's parts MUST be refused with `variant.other_song`.
- **FR-004**: Otherwise only the notes of the parts the variant changed MUST be adopted, as one change by the person through the song's approval path, checked as a scoped change (locks, nothing outside the changed parts).
- **FR-005**: A variant that changes no notes MUST be refused with `variant.unchanged`.
- **FR-006**: Undo after use MUST restore exactly the song before.
- **FR-007**: The candidate itself MUST stay unchanged.

### Key Entities

- **Variant adoption**: the base song version, the variant, the parts whose notes differ, the resulting song.

## Success Criteria *(mandatory)*

- **SC-001**: In 100% of the written tests, using a variant after a hand edit leaves the edited song unchanged.
- **SC-002**: In 100% of the written tests, an adopted variant changes notes only on the parts the variant changed.
- **SC-003**: Undo after adoption restores the song exactly.

## Assumptions

- Tests are written and compiled, not run, until the gate after MG-3570..3584 (owner 2026-12-14).
- The existing studio tests that used candidates made outside the open song are changed to expect `variant.other_song`.
