# Feature Specification: Chord-conflict refusal proven through the full regeneration path (MG-1062b)

**Feature Branch**: `round8/mg-1062b-1092b`

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1062b: follow-up to MG-1062 (T016 open item in specs/1062-mg-1062-motif-continuity-constraint-conflict-fair/evidence/targeted-tests.md). The final-beat chord-conflict refusal (regen.context_conflict, MG-1062 FR-005) is proven only at step level because no built-in strategy ends a fresh note in the final beat with a pitch class the narrow register keeps (0 of 160 strategy/seed runs). Add a deterministic full-path fixture through selective regeneration with a test-only strategy in a test-local strategy registry; the built-in catalog and every existing caller are unchanged. Prove the refusal, the unchanged song on refusal, and that a wider register lets the same request succeed."

## Clarifications

### Session 2026-12-10

- Q: How does the test reach a strategy that the built-in catalog does not hold: a registry passed to the regeneration call, or a global test switch inside the product? → A: A registry passed to the call (an overload); no global or mutable product state, nothing a product caller can switch on (lead default, the conservative option).
- Q: Is the motif option on or off in the full-path requests? → A: Off: the request uses the context arm with only the hard register, so the fixed strategy notes reach the final-beat check unchanged by motif placement.
- Q: Does the fixture become a new CTest entry or extend the existing MG-1062 check? → A: It extends the existing check `core.motif_continuity` (same fixture and oracle; no new test name to register).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The chord-conflict refusal is proven end to end (Priority: P1)

The reviewer of MG-1062 (and the gate) needs evidence that a person who regenerates part of a song with the context
arm and a hard register that cannot reach any tone of the final-beat chord gets the `regen.context_conflict` refusal
from the regeneration request itself, and that the song is left exactly as it was. Today this is shown only on the
inner step with hand-made notes, because no built-in strategy happens to produce the triggering note.

**Why this priority**: It closes the only open item of MG-1062's convergence (SC-002 at full-path level).

**Independent Test**: Run the motif continuity check: the full-path case refuses, the song's event hash and saved
project text are unchanged, and the wider-register control succeeds with the final note on chord tone 62.

**Acceptance Scenarios**:

1. **Given** the MG-1062 fixture (4 bars, chords C F G C, hook in bar 1, locked cadence in bar 4) and a test-only
   strategy that always ends its notes with pitch 64 starting on the last beat of bar 3, **When** bars 2-3 of the lead
   are regenerated with the context arm, that strategy and register [63,66], **Then** the request fails with
   `regen.context_conflict` and the message names chord `G` and `[63,66]`.
2. **Given** the same refusal, **When** the song is compared with its state before the request, **Then** its event
   hash and its project text are equal (nothing changed, no note added, removed or moved).
3. **Given** the same song and strategy, **When** the request uses register [60,67] instead, **Then** it succeeds and
   the regenerated note on the last beat of bar 3 has pitch 62 (the nearest G-chord tone inside the register), so the
   refusal in scenario 1 is caused by the register and not by the strategy.
4. **Given** the existing regeneration callers (studio, CLI, MCP, workspace, kit operations, variant jobs), **When**
   they regenerate as before, **Then** their results are byte-identical (they keep using the built-in catalog).

### Edge Cases

- The test strategy's final note could be dropped or delayed by the MG-1061 context step before the chord check; the
  fixture must show the note reaches the check (scenario 3 shows it is placed and moved to 62).
- The test strategy must not be reachable by name from any product entry point (studio, CLI, MCP, MGL, catalog).
- An unknown strategy name in the test registry is refused the same way as with the built-in catalog
  (`regen.unknown_strategy`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Selective regeneration MUST be callable with an explicitly supplied strategy registry; without one it
  MUST use the built-in catalog exactly as before (every existing caller byte-identical).
- **FR-002**: The motif continuity check MUST define a test-only strategy, in a registry local to the test program,
  whose fresh notes are fixed (independent of seed): pitch 64 at the region start and pitch 64 starting on the last
  beat of the region (one beat long).
- **FR-003**: With that strategy, the context arm (motif off) and register [63,66] on the MG-1062 fixture, regeneration MUST fail
  with `regen.context_conflict` whose message contains `chord G` and `[63,66]`.
- **FR-004**: On that refusal the song's event hash and project text MUST equal their values before the request.
- **FR-005**: With register [60,67] the same request MUST succeed and the note on the region's last beat MUST have
  pitch 62.
- **FR-006**: No product entry point (studio, CLI, MCP, MGL, built-in catalog listing) MUST change or expose the test
  strategy; MG-1062's existing checks (step-level conflict, 160-run hash sweep) stay as they are.
- **FR-007**: The build and targeted test runs MUST be recorded in this feature's `evidence/targeted-tests.md`.
- **FR-008**: The full-path cases MUST live in the existing check `core.motif_continuity`.

### Key Entities

- **Strategy registry**: the named set of generator strategies a regeneration request may use; the product uses the
  built-in catalog, the test uses a local one that holds only the test strategy.
- **Final-beat chord check**: MG-1062 FR-005's rule that the region's last fresh note in its final beat lands on a
  chord tone within 6 semitones inside the hard register, or the request is refused.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 of 1 full-path conflict request is refused with `regen.context_conflict` naming the chord and the
  register, with 0 changes to the song (event hash and project text equal).
- **SC-002**: 1 of 1 control request with the wider register succeeds with the final note on pitch 62.
- **SC-003**: MG-1062's existing tests and the regeneration area tests pass unchanged (0 new failures).
- **SC-004**: 0 product entry points list or accept the test strategy.

## Assumptions

- A registry-taking form of the regeneration call is an internal library seam (the Qt-free core), not a user feature;
  it adds no command, tool or setting.
- The test strategy's notes are hand-chosen, not musical output; they are not evidence of musical quality.
- Fixture timing: 4/4, 1920 ticks per bar, region bars 2-3 (ticks 1920-5760); the last beat starts at tick 5280.
- All changed code is in the Qt-free core and its Qt-free check; nothing goes online and no provider is called.
- No ledger change on main; MG-1062b is recorded only on the Round 8 branch per the 2026-12-09 rules.
