# Feature Specification: MG-3073 tonic ending, kept bars and pivot chord asserted (additions to MG-206)

**Feature Branch**: `feat/r7-g056-evaluation` (spec folder `3073-mg-3073-additions-mg-206-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3073, additions to passed MG-206 (harmony specialist). AC-1: tonic ending of
candidates, keeping repeat-group and harmony-locked (vs chord-locked) bars, and the pivot chord of a modulation are
not asserted [research_a R-IDEA-6578]. Tests only, no behaviour change; offline only."

## Clarifications

### Session 2026-12-21

- Q: How many candidates should the tests ask for? → A: The specialist's maximum of 8, so every strategy that yields
  a distinct progression is checked; the test also requires at least one candidate so it cannot pass empty.
- Q: Does "never revises a kept bar" cover the whole transaction or only its chord revisions? → A: Its chord
  revisions (ReviseChord operations); regeneration of tracks is allowed by MG-206 and kept chords stay the same in a
  dry run of the transaction on a private copy.
- Q: When the pivot bar is locked, must the dominant and tonic edits still apply? → A: Yes; only the locked bar is
  kept, so bar 3 still becomes the dominant of D (A) as in the passed MG-206 case.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Candidates close on the tonic unless the last bar is kept (Priority: P1)

A musician asks the harmony specialist for alternative progressions. Every candidate ends on the tonic chord of the
song's key, so each one resolves. When the musician has locked the chord of the last bar, the candidates keep that
chord and are marked as not ending on the tonic.

**Why this priority**: the tonic ending is part of every candidate's score and was never asserted.

**Independent Test**: Ask for candidates on the MG-206 harmony fixture (G major, last bar D), with and without a lock
on the last chord.

**Acceptance Scenarios**:

1. **Given** the fixture with no locks, **When** candidates are made, **Then** each candidate's last chord has the
   root G, is the tonic chord G, and is marked as a tonic ending.
2. **Given** the last chord (bar 4, D) locked through the state, **When** candidates are made, **Then** each
   candidate keeps D in bar 4, lists bar 4 as kept, never revises bar 4, and is marked as not a tonic ending.

---

### User Story 2 - Repeat groups, harmony locks and chord locks are all kept, each with its own reason (Priority: P1)

A musician's harmony has a repeated block, a bar locked in the plan's harmony and a chord locked by hand elsewhere.
Every candidate leaves those bars exactly as they are and says why each one was kept, so the musician can tell a plan
lock from a hand lock.

**Why this priority**: the reasons differ and the candidate rationale is what the musician reads.

**Independent Test**: Plant a plan whose harmony has a repeat group and a plan lock, lock one more chord through the
state, and ask for candidates.

**Acceptance Scenarios**:

1. **Given** a planted 8-bar harmony `G | [ Em | C ] x2 | Am | C | D` with the plan lock on bar 6 (Am) and the chord
   of bar 7 (C) locked through the state, **When** candidates are made, **Then** every candidate keeps bars 2-5, 6
   and 7 unchanged, lists each of them as kept, and has no chord revision on them.
2. **Given** those candidates, **When** the rationale is read, **Then** it names bars 2-5 with "lies inside a repeat
   group", bar 6 with "inside an MGL harmony lock range" and bar 7 with "holds a locked chord".
3. **Given** the same plan without the hand lock, **When** candidates are made, **Then** bar 7 may change and is not
   named as kept, while bars 2-6 are still kept (the plan lock does not depend on the state lock).

---

### User Story 3 - A modulation is prepared by a pivot chord (Priority: P2)

A musician asks to modulate from G major to D major at bar 3. The bar before the modulation holds the pivot chord
that the specialist reports, and that chord belongs to both keys. When that bar is locked, it is kept and named.

**Why this priority**: the pivot is reported but its placement and correctness were never checked.

**Independent Test**: Ask for the modulation on the fixture with and without a lock on bar 2.

**Acceptance Scenarios**:

1. **Given** the fixture, **When** a modulation to D major at bar 3 is proposed, **Then** the result reports a
   non-empty pivot chord, the proposed harmony holds exactly that chord in bar 2, and an independent check confirms
   every note of the pivot chord lies in both G major and D major.
2. **Given** the chord of bar 2 locked, **When** the same modulation is proposed, **Then** bar 2 keeps its chord (Em),
   is listed as kept, and the rationale names bar 2.

### Edge Cases

- The tonic ending is checked against the key's tonic, not the first chord of the harmony.
- Bars inside a repeat group are kept even with no lock at all.
- A plan lock and a hand lock on different bars are both kept; each keeps its own reason.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST assert the tonic ending of every candidate on the fixture and its absence when the last
  chord is locked (US1).
- **FR-002**: A test MUST assert on a planted plan that repeat-group bars, plan-locked bars and hand-locked bars are
  kept by every candidate, listed as kept, never revised, and named with their own reasons (US2).
- **FR-003**: A test MUST assert the pivot chord's placement in the bar before the modulation, its membership in
  both keys by an independent check, and that a locked pivot bar is kept and named (US3).
- **FR-004**: No product behaviour, metric, CHART input, golden, fixture or seeded output changes; the cases are added
  to the existing harmony-specialist test (`test_orch_harmony`) only, so no CTest name is added.
- **FR-005**: Offline only; no provider is used.

### Key Entities

- **Candidate**: an alternative progression with its bars, kept and changed bars, tonic-ending mark, rationale and
  transaction.
- **Kept bar**: a harmony bar the specialist must not change, with a reason (repeat group, plan lock, hand-locked
  chord, locked section).
- **Pivot chord**: a chord in both the old and the new key, placed before the modulation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `test_orch_harmony` passes with the new cases.
- **SC-002**: Planted fault 1: removing the tonic replacement of the last bar makes the tonic-ending case fail.
- **SC-003**: Planted fault 2: removing the repeat-group reason makes the kept-bar case fail.
- **SC-004**: Planted fault 3: dropping the pivot edit makes the pivot case fail.
- **SC-005**: Every existing `test_orch_harmony` case still passes; no golden, fixture or seeded output changes.

## Assumptions

- The planted plan is MGL text inside the test; the fixture file is unchanged.
- The planner's pivot for G major to D major is a chord shared by both keys (G, Bm, D or Em); the test checks the
  property, not one fixed chord.
- Planted faults are temporary local edits, reverted and never committed.
