# Feature Specification: MG-1493 Fewer drum hits at low energy (drum rules 2)

**Feature**: `1493-mg-1493-evaluation-rhythm-musician-create-part-2` · **Created**: 2026-12-12 · **Status**: Implemented (tests written, not run)
**Input**: ledger acceptance of MG-1493; lead direction 2026-12-12 21:19 EST (drums group, one new versioned rule set, the old one stays).

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a musician I want drums at low energy to play fewer hits, not only quieter ones, so an intro or breakdown at energy 0 to 0.5 sounds sparser.

**Acceptance Scenarios**:

1. **Given** a drums_* engine with `rules` 2, **When** a pattern is generated, **Then** FR-001 holds.
2. **Given** the same engine with no `rules` given, **When** a pattern is generated, **Then** its notes equal those before this feature.

### Edge Cases

- Energy exactly at a threshold (0.2, 0.35, 0.5) belongs to the higher tier (`<` comparisons).
- The closing fill bar's tom fill is not thinned.
- A fractional `rules` value is refused by the user-facing checks (integer parameter).

## Requirements

- **FR-001**: With drum rules 2, every drum style plays fewer hits at energy 0 than at 0.25, and fewer at 0.25 than at 0.5, and never more hits at a lower energy (0, 0.1, 0.25, 0.3, 0.45, 0.5), ghost notes and fill aside.
- **FR-002**: The thinning is stepwise and the same in every style: under 0.5 no closed hat between the eighth notes; under 0.35 hats and kicks only on the beats (four_on_floor, whose hats are off the beats, then has none), no open hats, ride on beats 1 and 3; under 0.2 hats on beats 1 and 3, one kick per bar, only the last snare of the bar (beat 4 in 4/4), ride on beat 1.
- **FR-003**: Ghost-note chance scales with energy below 0.5 and is 0 under 0.2.
- **FR-004**: Rules 1 stays the default and unchanged (the old behaviour, same base pattern from 0 to 0.5, is kept for stored songs).
- **FR-005**: Reachable and documented as in MG-1550 (same `rules` parameter).

- **FR-006**: The "fewer hits" ordering holds in whole 4/4 bars. In short metres or parts it can be equal: `ambient_pulse` at 0 and 0.25 in 2/4 or in a one-bar part with a closing fill, and every style in a one-bar 2/4 part with a fill.
- **FR-007**: `rules` accepts only 1 or 2 (1.5 is refused, `registry.param_integer`); reachable from `generate --drum-rules 2` and MCP `rhythm.drums` `rules`.

## Success Criteria

- **SC-001**: `backlog.cap_0161.ac02_drum_density_below_half_energy` passes in the owner's final test run.
- **SC-002**: No existing fixture, golden or fingerprint changes (rules 1 default).

## Clarifications

### Session 2026-12-12

- Q: New strategy id or a versioned rule switch? → A: an opt-in `rules` parameter on the existing engines (lead: "a new strategy version; the old one stays"); ids, versions and defaults unchanged.
- Q: Does the song builder use rules 2? → A: not by default; a role parameter can set it (later step with the defaults question).

## Assumptions

- "Techno strategy" in the acceptance is `drums_four_on_floor`.
