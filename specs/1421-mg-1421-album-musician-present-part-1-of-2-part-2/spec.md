# Feature Specification: Album arc, the deciding pair (MG-1421 part 1)

**Feature Branch**: `feat/r7-g146-album`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1421 "album, musician: present" (CAP-0117). Part 1 = AC-4: "The arc report names the adjacent pair and the constraint that separate the chosen order from the next best one." Test `cli.studio.album_arc_deciding_pair` [fail: the report gives only the two scores]. AC-3 (the album panel in the studio window, `gui.album_panel.percentile_and_palette`) is part 2, built by another slot, and is out of scope here.

## Clarifications

### Session 2026-12-22

- Q: Which adjacent pair does each rule name? → A: Pair rules name their own pair: `alternates` the pair after the middle song (k, k+1), `neighbours`, `rise_fall`, `arch_fall_before_peak` and `arch_rise_after_peak` the pair that falls or rises; end rules name the pair at their end: `opener` and `tempo_peak` the first two songs, `closer_calmer` and `closer_not_weakest` the last two, `arch_peak_at_end` the pair that ends on the peak (the first two songs when the peak opens) (lead decision, reversible).
- Q: What happens when the deciding-pair option is given without an order profile? → A: Nothing is scored, as today: the outcome stays "no profile chosen" and there is no deciding-pair member; no error (same as `--rank` and `--suggest-order`) (lead decision, reversible).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Why this order and not the next one (Priority: P1)

A musician runs the album arc check under an order profile and asks why the chosen order beats the next best one. The report names the two adjacent songs and the rule where the next best order breaks the rule and the chosen order does not.

**Why this priority**: Two scores alone do not tell the musician what to listen for; the deciding pair points at one join of the album.

**Independent Test**: `cli.studio.album_arc_deciding_pair` builds a three-song album with clearly different planned energy, runs the arc check under the rise profile with the deciding-pair option, and checks the named pair and rule against the songs' own energy readings.

**Acceptance Scenarios**:

1. **Given** a three-song album and the rise profile, **When** the arc check runs with the deciding-pair option, **Then** the report gives the chosen order, the next best order, both scores, and a deciding site: a rule and two track ids that are adjacent in the next best order, where the next best order fails that rule and the chosen order does not.
2. **Given** the same album, **When** the arc check runs without the option, **Then** the report is exactly as before (no deciding-pair member).
3. **Given** a planted report that gives only the two scores, names the pair reversed, or names a pair that does not fail the rule (or fails it in the chosen order too), **When** it is checked, **Then** the check rejects it.

### Edge Cases

- Every compared order has the same score (for example one track): no next best order; the report says so and names no pair.
- The album order is not the best: the chosen order is the advisory best order (MG-2673), never applied.
- A rule that is judged at the ends of the order (opener, closer) names the adjacent pair at that end.
- The album is never reordered or changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Under each frozen order profile (classic-v1, rise-v1, arch-v1), the product MUST list an order's failure sites: each names its rule and the adjacent pair of positions where it is judged (mapping in Clarifications); the number of sites MUST equal the profile score.
- **FR-002**: The arc check MUST accept a deciding-pair option; it takes effect only with an order profile and at least one compared order (without a profile the outcome stays "no profile chosen", no error); without the option the report is unchanged.
- **FR-003**: The chosen order is the album order when it reaches the best compared score, else the first compared order reaching the best score (the MG-2673 advisory order).
- **FR-004**: The next best order is the first compared order whose score is the lowest score above the chosen order's score (compared orders as in the arc check: every order up to 8 tracks, otherwise the seeded sample).
- **FR-005**: The deciding site is the first site of the next best order (in its order) whose rule and pair of track ids occur more often among the next best order's sites than among the chosen order's sites; the report names the rule, the two track ids and a plain statement.
- **FR-006**: When no compared order scores above the chosen order, the report says there is no next best order and names no pair.
- **FR-007**: Advisory and read-only: the album is never reordered or changed; offline, deterministic for a seed; no metric registry row.

### Key Entities

- **Failure site**: rule name, two adjacent positions (and their track ids).
- **Deciding pair report**: chosen order and score, next best order and score, deciding rule, from and to track ids, statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test, the named pair is adjacent in the next best order, fails the named rule there and does not fail it in the chosen order (checked from the songs' own readings).
- **SC-002**: For every order of the test album under each profile, the number of failure sites equals the profile score.
- **SC-003**: Without the option the report is byte-identical to the report before this feature.
- **SC-004**: 3 of 3 planted reports (scores only; pair reversed; a pair that does not fail the rule) are rejected.

## Assumptions

- The frozen profiles and the arc baseline (MG-695, MG-702) are unchanged; the deciding pair reads the same compared orders.
- Rule names are those of the frozen catalogue's rules, written as plain identifiers (for example `rise_fall`, `opener`).
