# Privacy and Provider Requirements Checklist: MG-2788 Resume never resends a single provider request

**Purpose**: Requirements-quality review of the no-automatic-resend rule on resume (reviewer: PR review, standard depth)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.
`/speckit-implement` reads this state but does not change it.

## Requirement Completeness

- [x] CHK001 Are all unresolved outcomes covered by the no-resend rule (unknown, response incomplete, in flight at a stop)? [Completeness, Spec §FR-001]
- [x] CHK002 Are both person paths (pause control and session controls including save and close and reopen) named? [Completeness, Spec §FR-004]
- [x] CHK003 Is what remains visible to the person after resume (pending decision, outcome, choices) specified? [Completeness, Spec §FR-002]
- [x] CHK004 Is the never-sent request case (abandoned at pause) stated so it is not confused with the unresolved cases? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 Is "single provider request" defined and distinguished from a tool-loop turn? [Clarity, Spec §Key Entities]
- [x] CHK006 Is "sends nothing" defined by countable quantities (sender calls, recorded requests, dispatch marks)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the planted fault described precisely enough to build and to recognise its report line? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK008 Is the rule consistent with MG-370 FR-006 and the MG-341 person-only decision, with no contradicting statement? [Consistency, Spec §Dependency]
- [x] CHK009 Is the explicit retry scenario (US2/AC2) consistent with "never resent" (it is the person's decision, not the resume's)? [Consistency, Spec §US2]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 measurable with fixed counts? [Measurability, Spec §SC]
- [x] CHK011 Does each user story carry Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK012 Are several unresolved requests in one session addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 Are agent or system resume attempts addressed? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is a second resume addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, provider, consent)

- [x] CHK015 Are zero network connections and zero key reads stated for the check? [Security, Spec §SC-004]
- [x] CHK016 Is it stated that mock results are not evidence of a real run? [Assumption, Spec §Assumptions]
- [x] CHK017 Is it stated that pause and resume never delete or change musical work? [Completeness, Spec §Edge Cases, Spec §FR-006]
- [x] CHK018 Is consent before the first call left unchanged (no new send path that could bypass it)? [Spec §FR-007, Plan §Constitution Check]

## Dependencies and Assumptions

- [x] CHK019 Is the out-of-scope AC-2 (studio window) recorded with its reason and as a proposed split? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the store choice (in-memory only) justified? [Assumption, Spec §Clarifications]

## Notes

- Reviewed by the feature agent after generation; see the commit that ticks the items.
