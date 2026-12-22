# Safety and Requirements Quality Checklist: Usage reader never sends a prompt (MG-3908)

**Purpose**: Requirements-quality review of the no-hidden-send, no-retry, classification and test requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion, not that code is done.

## Requirement Completeness

- [ ] CHK001 - Is the exact argument list of the usage read stated, including what is forbidden (`--bare`, any other argument)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the protections that must not change (API-key refusal, argument check, no-live-calls switch, no credential reads) listed? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the content of the "possible send" record defined, and where it is written? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK004 - Is "looks like model prose" defined by an objective rule a reviewer can apply to any output? [Clarity, Spec §FR-004]
- [ ] CHK005 - Is the person-facing pause message given in words, not only as a code? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK006 - Are the classification rule in the Clarifications, FR-004 and the plan's research decision the same rule? [Consistency, Spec §FR-004]
- [ ] CHK007 - Do the no-retry rule (FR-006) and MG-3773's retry rule leave no output class covered by both or neither? [Consistency, Spec §FR-006]

## Scenario and Edge Case Coverage

- [ ] CHK008 - Are empty output, non-zero exit, time-out and partial-label output each assigned a code? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Is the studio route's behaviour on a suspected reply (no retry, guard refusal) specified as well as the factory's? [Coverage, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK010 - Are start counts stated as exact numbers for the model-reply (1) and API-key (0) cases? [Measurability, Spec §SC-002, §SC-003]
- [ ] CHK011 - Do the planted test cases named in FR-008 cover every success criterion? [Traceability, Spec §FR-008]

## Dependencies and Assumptions

- [ ] CHK012 - Is the boundary with MG-3907 (guard and 79% labels untouched) stated? [Assumption, Spec §Assumptions]
- [ ] CHK013 - Is the assumption that `-p /usage` prints the report recorded with its source and the fact it is not re-verified live? [Assumption, Spec §Assumptions]
