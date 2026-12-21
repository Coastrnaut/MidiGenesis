# Feature Specification: Documented tie-break for equal-cost melody routes

**Feature Branch**: `feat/g-engines-2` (spec folder `specs/2121-mg-2121-generation-engines-system-create`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2121 (generation engines, system: create; source CAP-0504; nearest MG-264, MG-635, MG-1063, MG-207).
After the lead split of 2026-12-20 only AC-1 remains here: "When two routes score equally, the generator picks the
route named by the documented tie-break rule, and moving the anchor note changes the phrase." Test
`backlog.cap_0504.ac01_documented_tie_break_route` [fail: the tie is broken by random draw or input order, so the
documented route is not chosen]. AC-2..AC-4 moved to MG-3786, MG-3787 and MG-3788.

**Background**: the exact smoothest-line melody search (the minimum total-motion route through a grid of allowed
pitches, used by the `search_dp_smooth` engine and by the anchored melody of MG-1537) settles equal-cost routes by the
order in which each position's allowed pitches happen to be listed. The anchored melody always adds seeded noise, so
equal-cost routes are settled by a random draw. Neither rule is documented.

**Predecessor divergence**: the anchored melody (MG-1537) is merged on main but not yet recorded in the ledger. This
feature only adds an opt-in choice to it; its default output is unchanged.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Which line wins among equal-cost lines: the lowest pitches compared position by position, or the one with the smaller first step? → A: The lowest pitches compared position by position; it equals what every existing caller (ascending candidate lists) already gets, so no output changes.
- Q: Does the rule also apply when seeded noise is above 0? → A: Yes, it applies to any exactly equal total; with noise above 0 such ties are practically never seen, and the noise then decides, as documented.
- Q: When the anchored melody retries with scale pitches on strong beats (no chord-tone line exists), does the retry use the same noise choice? → A: Yes, both passes use the caller's noise amount.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Equal routes resolve by a stated rule (Priority: P1)

A musician or an AI agent asks for the exact smoothest line through fixed constraints. When two or more lines move by
exactly the same total amount, the line chosen is the one the documented tie-break rule names, so the result can be
predicted and explained without reading code, and it does not depend on how the candidate pitches were listed.

**Why this priority**: it is the core of the criterion.

**Independent Test**: plant a three-position problem whose two middle pitches give routes of equal total motion; list
the middle pitches in both orders; the chosen route is the same and is the one the rule names.

**Acceptance Scenarios**:

1. **Given** positions C4 | {B-flat3, D4} | C4 with no noise, **When** the exact route is solved, **Then** the middle
   note is B-flat3 (the lower pitch), whichever order the two candidates are listed in.
2. **Given** a longer planted problem with several equal-cost lines, **When** it is solved with no noise, **Then** the
   line returned is the lowest one compared position by position (the documented rule), in every listing order.
3. **Given** any existing caller of the solver, **When** it runs with its current inputs, **Then** its output is
   byte-identical to the output before this feature.

### User Story 2 - Anchored melodies can take the exact route (Priority: P1)

A musician fixes a few anchor notes and asks for the exact joining line. With the exact route chosen, the line is the
documented one; moving an anchor note (another pitch or another time) gives a different joining phrase, while every
anchor stays where it was put.

**Why this priority**: the second half of the criterion ("moving the anchor note changes the phrase").

**Independent Test**: build an anchored melody with the exact route twice from different seeds (identical results),
compare it with the line the rule names for the same grid, then move one anchor's pitch and, separately, its time.

**Acceptance Scenarios**:

1. **Given** anchors and the exact route, **When** the melody is built with two different seeds, **Then** both results
   are identical (no random draw settles a tie).
2. **Given** the exact route and anchors D4, A4, D4, **When** the middle anchor moves up to D5 or down to A3, **Then** at
   least one non-anchor note of the phrase changes, and every anchor is present at its time and pitch.
3. **Given** the exact route, **When** an anchor moves to another time, **Then** the phrase changes and every anchor is
   present at its time and pitch.
4. **Given** no route choice (the default), **When** an anchored melody is built, **Then** the output equals the
   output before this feature for the same seed.

### Edge Cases

- A small pitch move may leave the joining notes as they were: the smoothest line to the old and to the new anchor can be
  the same up to the anchor itself (measured on the planted case: A4 moved to any pitch from F4 to G#4). Only the anchor
  note then changes. This is the exact route's correct answer, not a lost edit; the check pins the F4 case.
- A position with a single allowed pitch (an anchor) has no tie to break.
- Equal cost means exactly equal total motion; with seeded noise above 0 the noise decides, as documented.
- Allowed pitches listed with duplicates or in descending order: the rule still compares pitch values.
- No line exists: the solver reports the same infeasible error as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The exact smoothest-line search MUST settle equal-cost routes by one documented rule: among lines with
  exactly the same total cost, the line whose pitches are lowest compared position by position (first position first)
  is chosen. The rule compares pitch values, never the order in which candidates were listed.
- **FR-002**: The rule MUST be stated next to the solver's public description and in this feature's contract.
- **FR-003**: Every existing caller MUST produce byte-identical output (existing callers list candidates in ascending
  pitch order, where the previous behaviour already picked the lower pitch).
- **FR-004**: The anchored melody MUST accept an optional noise amount; the default (0.5) keeps today's output, and 0
  selects the exact route settled by the FR-001 rule; both passes (chord tones on strong beats, then the scale retry) use
  the same noise amount. Values are clamped as the solver already clamps them (0..4).
- **FR-005**: With the exact route, the planted pitch moves (up to D5, down to A3) and the planted time move MUST change
  the joining phrase, and every anchor MUST stay at its time and pitch. No claim is made that every move changes it
  (see Edge Cases).
- **FR-006**: A Qt-free check registered as `backlog.cap_0504.ac01_documented_tie_break_route` MUST cover FR-001,
  FR-003 (default anchored output reproducible), FR-004 and FR-005; it MUST fail if the tie follows listing order or a
  random draw.
- **FR-007**: No CLI, MCP, studio, schema or CHART metric change; the core stays Qt-free.

### Key Entities

- **Route**: one pitch per position of the search grid; its cost is the total motion (plus noise when noise > 0).
- **Tie-break rule**: the lowest line compared position by position among equal-cost routes.
- **Anchor**: a fixed note (time, length, pitch, velocity) the anchored melody must keep.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of planted tie cases the chosen route equals the rule's route in every candidate listing order
  tried (ascending, descending, shuffled).
- **SC-002**: The exact anchored route is identical for two different seeds.
- **SC-003**: Each planted anchor move (pitch up to D5, pitch down to A3, later time) changes at least one non-anchor note
  while 100% of anchors are kept; the documented F4 case keeps the joining notes.
- **SC-004**: The default anchored melody and every existing engine output are unchanged (existing goldens and
  fingerprint tests keep passing).

## Assumptions

- "Routes score equally" means exactly equal cost in the exact (noise 0) search.
- "The generator" is the exact smoothest-line search and the anchored melody built on it; other engines keep their
  own selection rules.
- The opt-in noise choice is a library argument only; exposing it on MCP or CLI is later work.

## Dependencies

- MG-1537 anchored melody (merged, unrecorded; divergence noted above); the constrained-search solver (Round 3 search
  engines).
