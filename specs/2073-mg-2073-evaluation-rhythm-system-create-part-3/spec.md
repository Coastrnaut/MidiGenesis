# Feature Specification: MG-2073 Drums follow the bass; fills at section edges

**Feature**: `2073-mg-2073-evaluation-rhythm-system-create-part-3` · **Created**: 2026-12-12 · **Status**: Implemented (tests written, not run)
**Input**: ledger AC-5 and AC-6 of MG-2073; lead 2026-12-12 21:19 EST ("drums follow the existing bass, opt-in").

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a musician I want the kick drum to follow the bass line that is already there, so kick and bass lock together.

**Acceptance Scenarios**:

1. **Given** `midigenesis generate --drums-follow-bass` (or `drumsFollowBass` in a stored request), **When** the song is built, **Then** in every bar where the bass has onsets on the eighth-note grid every kick is on such an onset or on the downbeat, every such onset has a kick, and one `note:` line names each changed section.
2. **Given** the same song, **Then** the kick-bass alignment (`groove.kick_bass_alignment` raw) is at least 0.6 and higher than without the switch.
3. **Given** no switch, **Then** the song is exactly the existing route.

### User Story 2 (Priority: P2)

As a musician I want drum fills only in the last bar before a section change.

**Acceptance Scenario**: every tom of the drum track lies in the last bar of a section, and every section with drums that is followed by another section has its fill there.

### Edge Cases

- A bar without bass onsets on the eighth grid keeps its drums unchanged.
- Off-grid bass onsets (sixteenths, pushes) get no kick.
- Locked kicks are never removed; non-kick notes (hats, snares, toms) are never touched.
- No Bass track: nothing changes.

## Requirements

- **FR-001**: `ComposeRequest::drumsFollowBass` (default false); the CLI switch `--drums-follow-bass` on `generate`; stored in packages and projects only when on.
- **FR-002**: The kick rule of User Story 1, applied per section after every track is built and before groove and humanization.
- **FR-003**: A new kick takes the median velocity of that bar's kicks (100 if none) and duration 60 (shortened at the bar end).
- **FR-004**: The report lists one note per section whose kicks changed, with the count; `generate` prints it.
- **FR-005**: Fill placement (AC-6) is the existing closing fill of each drum section; the test pins it.

## Success Criteria

- **SC-001**: `backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords` and `backlog.cap_0477c.ac02_drum_fill_at_section_edges` pass in the owner's final test run.
- **SC-002**: Without the switch every existing fixture and golden is unchanged.

## Clarifications

### Session 2026-12-12

- Q: "Cross-track rhythm sync check passes" means which check? → A: `groove.kick_bass_alignment`'s raw value, at least 0.6 and above the same song without the switch (its documented target range starts at 0.4).
- Q: Which routes get it now? → A: `generate` and stored requests; MCP and the window are a later step with the defaults question (as for MG-1544).
