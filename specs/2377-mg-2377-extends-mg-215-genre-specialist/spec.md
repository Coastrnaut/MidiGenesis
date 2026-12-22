# Feature Specification: MG-2377 Extends MG-215 Genre specialist

**Feature Branch**: `feat/r7-g132-roles` (spec folder `2377-mg-2377-extends-mg-215-genre-specialist`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2377 Extends MG-215 Genre specialist. Rule-8 test-addition (source R8-104; unit CX008-0163). AC-1: check style profile change ranking @ cli-lab-rank-output [test-addition], test backlog.r8_104.ac01 with a planted variant."

**Dependency and data ownership**: Extends MG-215 (pass). The MG-215 genre specialist ranks every catalog genre
(style) profile by how well the song meets its core targets (tempo range, metre, key mode, harmonic rhythm, roles),
shows the best five in its review, and proposes minimal changes (for example a tempo moved into a profile's range) that
the person approves. This feature is a test addition: it adds an acceptance check that the ranking the person reads
follows a style change, and changes no product behaviour, output or golden.

## Clarifications

### Session 2026-12-22

Autonomous run (group agent rules): documented reversible defaults, not owner approvals.

- Q: Which profile does the check move the song toward? → A: The first catalog profile, in ranking order after the best match, whose tempo range excludes the song's tempo and for which the specialist offers a tempo proposal; the fixture fails loudly if none exists.
- Q: Are scores compared exactly or with a tolerance? → A: Exactly: both sides are MG-215's own rounded score of the same stored song, so any difference is a real mismatch.
- Q: Which surface counts as the ranking output? → A: The review's ranking list and its JSON form, read after the change; both must agree entry by entry.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The style ranking follows my change (Priority: P1)

A person reads the genre ranking of their song, asks the specialist to move the song toward a catalog profile that is
not its best match, and approves the proposed tempo change. The ranking they read next must reflect the changed song:
the profile's score in the ranking is the score the proposal promised, the order is by score (equal scores in catalog
order), the review shows the first five of that order, and every profile whose rank moved is explained by a score
change. Asking the review for a different profile changes which profile's targets are listed, never the ranking.

**Why this priority**: AC-1; a ranking that does not follow the person's change would mislead every later choice.

**Independent Test**: backlog.r8_104.ac01 passes; backlog.r8_104.ac01_planted (the ranking from before the change shown
after it) fails its oracle.

**Acceptance Scenarios**:

1. **Given** a song whose tempo lies outside a catalog profile's tempo range, **When** the person approves the
   specialist's tempo proposal toward that profile, **Then** the profile's score in the new ranking equals the
   proposal's stated score and is higher than before.
2. **Given** the new song, **When** the ranking is read, **Then** it lists every catalog profile once, ordered by score
   with ties in catalog order, and the review lists exactly its first five (or all when fewer).
3. **Given** the rankings before and after, **When** compared, **Then** every pair of profiles that changed order also
   changed score in the direction of the new order.
4. **Given** the new song, **When** the review is asked for two different requested profiles, **Then** both reviews hold
   the same ranking while their selected profile and targets differ.

### Edge Cases

- Equal scores keep catalog order, so a tie never reorders between reads.
- A proposal that changes nothing (tempo already in range) is not offered; the fixture picks a profile whose range
  excludes the song's tempo.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The acceptance check MUST change the song only through the specialist's own staged proposal and the
  person's approval.
- **FR-002**: After approval, the chosen profile's score in the ranking MUST equal the proposal's stated score and MUST
  exceed its score before the change.
- **FR-003**: The ranking MUST contain each catalog profile once, ordered by score descending with catalog-order ties;
  the review MUST list its first five.
- **FR-004**: Every pair of profiles whose order differs before and after MUST differ in score in the direction of the
  new order.
- **FR-004a**: The review's ranking list and its JSON form MUST agree entry by entry.
- **FR-005**: The requested profile MUST change the review's selection and targets but not its ranking.
- **FR-006**: No product behaviour, output or golden changes; no provider is called.

## Success Criteria *(mandatory)*

- **SC-001**: In the fixture, 1 of 1 approved proposals raises its profile's score to exactly the promised value.
- **SC-002**: 100% of ranked profiles appear once and in the stated order; 100% of order changes are explained by score.
- **SC-003**: The planted stale ranking fails the oracle (1 of 1 caught).

## Assumptions

- The ranking surface tested is the specialist's review output (its ranking list and JSON). `studio lab rank` ranks
  candidate songs by metric objectives and shows no genre profile ranking, so the cli-lab-rank-output label maps to the
  same "ranking output" family; the CLI itself (owned by another slot this wave) is unchanged.
- The proposal's stated score is MG-215's core-target score after the change.
