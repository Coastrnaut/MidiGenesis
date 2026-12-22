# Feature Specification: MG-3497 7/8 groupings by role, hat density apart, hats rewritten alone

**Feature**: `3497-mg-3497-additive-metre-clauses` · **Created**: 2026-12-12 · **Status**: Implemented (tests written, not run)
**Input**: ledger AC-1..AC-3 of MG-3497 (clauses of MG-1065 its work did not cover); lead 2026-12-12 21:19 EST ("7/8 groupings per role, new hats").

## User Scenarios & Testing

### User Story 1 (Priority: P1)

As a musician writing in 7/8 I want to hear and read how 3+2+2 and 2+2+3 place each part's accents, so I can choose
the grouping.

**Acceptance Scenarios**:

1. **Given** an additive drum request in 7/8, **When** `midigenesis additive-compare --groups 3+2+2 --with 2+2+3` runs, **Then** for each grouping and role (kick, snare, hats) the stated places, the places read from the notes and whether they agree are printed, and the roles that differ are named (AC-1).
2. **Given** the same request, **When** it runs with `--hats-per-unit 2`, **Then** the hats double while kicks, kick accents and snares stay as with 1; every count is read from the notes (AC-2).
3. **Given** a drum part, **When** its hats are written again with another density, **Then** every kick, snare and other note is kept exactly (AC-3).

### Edge Cases

- Groupings that fill different bar lengths, non-numeric or empty groups: refused (exit 5, `additive.bad_groups`).
- Hats per unit outside 1..4 or not dividing the unit: refused (`rhythm.bad_hats`).
- A part with no note on a group start is stated nowhere there (only its notes on group starts are stated).
- `hatsPerUnit` 1 gives exactly the MG-1065 pattern (existing outputs unchanged).

## Requirements

- **FR-001**: `AdditiveDrumSpec::hatsPerUnit` (1..4, default 1, unchanged output at 1).
- **FR-002**: `countAdditiveHits` reads kicks, kick accents, snares, hats and hat accents from notes.
- **FR-003**: `rewriteAdditiveHats` replaces only the hats in the span.
- **FR-004**: `compareAdditiveGroupings` reports per grouping and role the stated and found places, and the roles that differ; other parts are accented with `applyAdditiveAccents`.
- **FR-005**: `midigenesis additive-compare` prints the comparison: exit 0 when every role is as stated, 1 if not, 2 for a
  malformed option, 3 when a file cannot be written, 5 for bad groupings, bars or hats (docs/cli/README.md).
- **FR-006**: A "stated place" is the eighth-note position of a group start in the bar (0, 3, 5 for 3+2+2; 0, 2, 4 for
  2+2+3); a role's found places are the group starts where that role has a note.

## Success Criteria

- **SC-001**: `generators.additive_groupings_by_role`, `generators.additive_counts_from_notes`, `generators.additive_hats_rewrite_keeps_kicks`, `cli.additive_compare`, `cli.song_from_source` and `TestMcpRhythm` (in `test_mcp_rhythm`) pass in the agent's targeted run and the batch gate.
- **SC-002**: The MG-1065 tests and every existing x/8 output are unchanged.

## Clarifications

### Session 2026-12-12

- Q: "for each role" covers which roles? → A: kick, snare and hats of the additive drum part, plus any part passed to the comparison (the core test passes a bass); the command compares the drum roles.
- Q: Should `song-from-source` take the hats density now? → A: yes (lead 23:48): plan keys `additive_groups` and `hats_per_unit`; `hats_per_unit` on a source that is not x/8 is refused. The AI reaches the pattern through MCP `rhythm.drums` (`additive_groups`, `hats_per_unit`), and `additive-compare --out FOLDER` writes both versions as MIDI.
- Q: Locked hats? → A: kept; no new hat on a tick holding one; the rewrite reports replaced, open, pedal, locked and added hats.

### Session 2026-12-21

- Q: Which exit codes does `additive-compare` use? → A: 0, 1, 2, 3 and 5 as documented in docs/cli/README.md (FR-005 had
  listed only 0/1/5; aligned).
- Q: What exactly is a "stated place"? → A: the eighth-note position of a group start in the bar (FR-006).
- Q: Who runs the tests now that the owner's final test run is no longer the plan? → A: the agent's targeted run after its
  final merge of main, then the batch gate (SC-001); T007 is done that way.
- Q: Do the acceptance scenarios need a When step? → A: yes; scenarios 1 and 2 now say when the command runs.
