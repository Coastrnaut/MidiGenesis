# Feature Specification: MG-1550 No closed and open hi-hat on the same tick (drum rules 2)

**Feature**: `1550-mg-1550-lab-tool-studio-lab-musician-persist` · **Created**: 2026-12-12 · **Status**: Implemented (tests written, not run)
**Input**: ledger acceptance of MG-1550; lead direction 2026-12-12 21:19 EST (drums group, one new versioned rule set, the old one stays).

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a musician I want the techno (four_on_floor) drums not to strike a closed and an open hi-hat on the same tick, so the open hat is heard as it would be played on one hi-hat.

**Acceptance Scenarios**:

1. **Given** a drums_* engine with `rules` 2, **When** a pattern is generated, **Then** FR-001 holds.
2. **Given** the same engine with no `rules` given, **When** a pattern is generated, **Then** its notes equal those before this feature.

### Edge Cases

- Energy exactly at a threshold (0.2, 0.35, 0.5) belongs to the higher tier (`<` comparisons).
- The closing fill bar's tom fill is not thinned.
- A fractional `rules` value is refused by the user-facing checks (integer parameter).

## Requirements

- **FR-001**: With drum rules 2, no drum pattern of any style plays a closed hat (42) and an open hat (46) at the same tick; the open hat stays and the closed hat on that step is dropped.
- **FR-002**: Open hats are still present in four_on_floor at energy above 0.6 with rules 2.
- **FR-003**: Rules 1 stays the default and plays exactly the notes it played before (no stored song, seed, fixture or fingerprint changes); the strategy is kept, not dropped.
- **FR-004**: Rules 2 is reachable by a person (`midigenesis preview drums_four_on_floor --param rules=2`) and by the AI (MCP `params`, MGL/AI role parameters).
- **FR-005**: The parameter is documented in the registry (`rules` [1, 2], opt-in) and in the strategy reference.

## Success Criteria

- **SC-001**: `backlog.cap_0186.ac01_techno_hihat_no_collision` passes in the owner's final test run.
- **SC-002**: No existing fixture, golden or fingerprint changes (rules 1 default).

## Clarifications

### Session 2026-12-12

- Q: New strategy id or a versioned rule switch? → A: an opt-in `rules` parameter on the existing engines (lead: "a new strategy version; the old one stays"); ids, versions and defaults unchanged.
- Q: Does the song builder use rules 2? → A: not by default; a role parameter can set it (later step with the defaults question).

## Assumptions

- "Techno strategy" in the acceptance is `drums_four_on_floor`.
