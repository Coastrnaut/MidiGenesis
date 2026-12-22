# Outage and Pacing Requirements Quality Checklist: MG-1351

**Purpose**: Requirements quality of the outage decision, the pacing decision and the pacing record check
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-writing criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are the failure kinds that count toward an outage listed, and the outcomes that reset or are skipped? [Completeness, Spec §FR-002, §Edge Cases]
- [x] CHK002 - Is the input of the outage decision (which records, in what order) named? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the status feed's content defined well enough to plant one? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are all inputs of the pacing decision and the meaning of "not enough" defined? [Completeness, Spec §FR-005, §Clarifications]
- [x] CHK005 - Are exit codes and report contents stated for all three commands? [Completeness, Spec §Clarifications, §FR-001]

## Requirement Clarity

- [x] CHK006 - Is the threshold "3 consecutive" unambiguous across runs (a streak spanning several runs)? [Clarity, Spec §FR-002, §Clarifications]
- [x] CHK007 - Is "covers the failure" defined with inclusive bounds and open incidents? [Clarity, Spec §FR-003, §Edge Cases]
- [x] CHK008 - Is `not_recorded` defined as no claim rather than a pass? [Clarity, Spec §FR-006, §US3]

## Requirement Consistency

- [x] CHK009 - Do FR-003 and the clarification agree on which failure an incident must cover? [Consistency]
- [x] CHK010 - Is the 429 rule consistent with the project's paid key-switching rule (a rate limit never switches keys)? [Consistency, Spec §FR-004]
- [x] CHK011 - Is the mock label described the same way in the spec and the plan (read or declared)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Are both planted faults (outage after one failure; pacing skipped) explicit acceptance scenarios with expected outcomes? [Acceptance Criteria, Spec §US1, §US3]
- [x] CHK013 - Are success criteria countable and exact (n of n, wait exact to the millisecond)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are an empty sequence, two providers, a feed of another provider and invalid times addressed? [Coverage, Spec §Edge Cases]
- [x] CHK015 - Are a first request with no snapshot and a refill time already past covered? [Coverage, Spec §US2]
- [x] CHK016 - Is a maximum advised wait stated? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, offline, honesty)

- [x] CHK017 - Is it stated that the tool never fetches the status page, pauses, switches keys or resends? [Offline, Spec §FR-007, §Edge Cases]
- [x] CHK018 - Are report contents limited to times, counts, positions, codes and incident ids? [Privacy, Spec §FR-008]
- [x] CHK019 - Are zero outbound connections in tests and the mock rule stated? [Honesty, Spec §FR-010]

## Dependencies and Assumptions

- [x] CHK020 - Is the rate-limit recording in the paid client stated as a proposed split with named field names? [Dependency, Spec §Assumptions]
- [x] CHK021 - Are the operator-only parts (paid lanes, saving the feed) stated plainly? [Assumption, Spec §Background]
- [x] CHK022 - Is the sibling MG-1323's use of the same rule recorded? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
