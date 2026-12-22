# Benchmark Record Honesty Checklist: MG-1360

**Purpose**: Unit tests for the requirements on limit reasons, usage split, empty arrangement, pairing, replay and the
no-provider rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are all four limit reasons defined with their conditions? [Completeness, Spec §FR-004, §US2]
- [ ] CHK002 - Is the meaning of "visible answer" defined? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are all three usage split states defined, including the damaged case? [Completeness, Spec §FR-003, §Edge Cases]
- [ ] CHK004 - Is "empty arrangement" defined in terms a test can count? [Completeness, Spec §FR-002]
- [ ] CHK005 - Are refusal codes of the pair report named for every non-pair input? [Completeness, Plan §Design 4, Contract]

## Requirement Clarity

- [ ] CHK006 - Is it stated which response decides the limit reason when a cell had repairs? [Clarity, Gap]
- [ ] CHK007 - Is the difference between an absent setting and "off" stated? [Clarity, Spec §Clarifications, §FR-001]
- [ ] CHK008 - Is "the same briefs" defined as a brief-and-seed set match? [Clarity, Spec §FR-005, §FR-006]

## Requirement Consistency

- [ ] CHK009 - Do FR-003/FR-004 (fields only with a setting) agree with FR-001 and FR-007 (no new field without one)? [Consistency]
- [ ] CHK010 - Does the empty-arrangement rule (status kept) agree with the pair report's "complete" definition? [Consistency, Spec §FR-002, Data model]
- [ ] CHK011 - Does the limit-reason rule agree with the existing rule that reasoning is never named as a cause without a breakdown? [Consistency, Spec §US2 scenario 4]

## Acceptance Criteria Quality

- [ ] CHK012 - Are SC-001 and SC-002 tied to named planted fixtures? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK013 - Is byte-identical replay of old reports measurable? [Measurability, Spec §SC-005]

## Scenario and Edge Coverage

- [ ] CHK014 - Is a Claude arm asked for a reasoning setting covered, and refused before any send? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is a cell that failed before any answer covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Is a zero-reasoning breakdown distinguished from "not reported"? [Edge Case, Spec §Edge Cases]

## Non-Functional and Boundaries

- [ ] CHK017 - Are "no provider call, zero outbound connections, mocks never count" stated for the tests? [Spec §FR-008]
- [ ] CHK018 - Is it stated that the results are not quality claims and add no metric row or CHART input? [Spec §FR-009]
- [ ] CHK019 - Is ownership of a real comparison run (research or owner protocol decision) stated? [Assumption, Spec §Assumptions]
