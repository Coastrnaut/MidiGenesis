# Exit-Code Contract Requirements Checklist: MG-3304

**Purpose**: Requirements quality for the whole exit-code table proof of the provider, consent and budget commands
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Is the source of the contract codes named exactly, with its read-only status? [Completeness, Spec §Assumptions]
- [ ] CHK002 - Are all eight reachable exits listed by number? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the exits the commands never produce (1, 5, 6) each given a disposition? [Completeness, Spec §Edge Cases]
- [ ] CHK004 - Is the documented code list identified as the existing studio table, not a new copy? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "reached by a real run" defined (in-process, mock or replay only)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is "documented by family" defined for prefix literals? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the planted mapping defined concretely (which code, which wrong exit)? [Clarity, Spec §US1]

## Requirement Consistency

- [ ] CHK008 - Do the exits named in US2, FR-003 and SC-002 agree? [Consistency]
- [ ] CHK009 - Is the treatment of `ws.service.exists` (a non-studio code with exit 7) consistent with FR-001? [Consistency, Gap]

## Acceptance Criteria Quality

- [ ] CHK010 - Are the success criteria counted (100%, 1 of 1, 8 of 8, 0 undocumented)? [Measurability, Spec §SC-001..003]
- [ ] CHK011 - Is the "declared exits" source for each command stated? [Measurability, Spec §FR-004]

## Scenario and Edge Coverage

- [ ] CHK012 - Are both budget refusals (no session, exhausted) covered? [Coverage, Spec §US2]
- [ ] CHK013 - Is the behaviour when a run disagrees with the contract defined? [Exception Flow, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK014 - Are offline, 0 USD and the consent-flag rule stated for every run? [Security, Spec §FR-006]
- [ ] CHK015 - Is the dependency on the MG-685 fixtures stated? [Dependency, Gap]
