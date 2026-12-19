# Requirements Quality Checklist: final-chorus key lift

**Purpose**: Unit tests for the requirements of MG-1463 (completeness, clarity, consistency, edge cases, default route)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.
Reviewed by the slot agent against spec.md, plan.md and contracts/compose-request.md (CLAUDE.md: review before analyze).

## Requirement Completeness

- [x] CHK001 - Is the range of allowed lift values stated, including the default and its meaning? [Completeness, Spec §FR-001]
- [x] CHK002 - Is "final chorus" defined so that exactly one section qualifies in every form with a chorus? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the requirements for notes, chords and the key record each stated separately? [Completeness, Spec §FR-003..FR-005]
- [x] CHK004 - Are both failure cases named with their error codes? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the user-visible report of the lift specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "pitched note" defined unambiguously (roles and drum channel)? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK007 - Is the lifted key defined precisely (tonic arithmetic and scale)? [Clarity, Spec §FR-005]
- [x] CHK008 - Is it clear at which point of generation the lift applies, so timing and velocities are comparable? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Do the acceptance scenarios and FR-003/FR-004 agree on what happens after the final chorus (lifted to the end)? [Consistency, Spec §Edge Cases, Assumptions]
- [x] CHK010 - Is the plan's contract consistent with the spec's error codes and value range? [Consistency, contracts/compose-request.md]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria measurable as exact counts and proportions? [Measurability, Spec §SC-001..SC-003]
- [x] CHK012 - Does each acceptance scenario use Given/When/Then with a concrete template and interval? [Acceptance Criteria, Spec §User Story 1]

## Edge Case Coverage

- [x] CHK013 - Are notes ringing across the final-chorus boundary addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are chords that start before the final chorus and last into it addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the out-of-range (0..127) pitch case addressed? [Edge Case, Spec §FR-003]
- [x] CHK016 - Are a single-chorus form and a negative lift addressed? [Edge Case, Spec §Edge Cases]

## Default Route Preservation

- [x] CHK017 - Is it required that a lift of 0 produces output identical to the existing route? [Non-Functional, Spec §FR-001, SC-003]
- [x] CHK018 - Is it stated that no catalog template changes its recorded output? [Assumption, Spec §Assumptions]

## Notes

- CHK014 was a gap on first review; fixed by adding the edge case "a chord that starts before the final chorus keeps
  its tones" to spec.md.
