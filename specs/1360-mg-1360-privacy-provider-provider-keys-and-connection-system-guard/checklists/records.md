# Benchmark Record Honesty Checklist: MG-1360

**Purpose**: Unit tests for the requirements on limit reasons, usage split, empty arrangement, pairing, replay and the
no-provider rule
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all four limit reasons defined with their conditions? [Completeness, Spec §FR-004, §US2] (met: User Story 2 scenarios 1-4 and FR-004 give none, reasoning, output, unknown with conditions)
- [x] CHK002 - Is the meaning of "visible answer" defined? [Completeness, Spec §Clarifications] (met: Clarifications Q1: non-blank text or a tool call)
- [x] CHK003 - Are all three usage split states defined, including the damaged case? [Completeness, Spec §FR-003, §Edge Cases] (met: FR-003 and Edge Cases: reported, not reported, inconsistent)
- [x] CHK004 - Is "empty arrangement" defined in terms a test can count? [Completeness, Spec §FR-002] (met: FR-002: parses, compiles, at least one note)
- [x] CHK005 - Are refusal codes of the pair report named for every non-pair input? [Completeness, Plan §Design 4, Contract] (met: contracts/reasoning-pair.md exit 4 list (pair_arm, pair_setting, pair_mismatch); FR-006)

## Requirement Clarity

- [x] CHK006 - Is it stated which response decides the limit reason when a cell had repairs? [Clarity, Gap] (met: FR-004 now: the response that ended the cell (fixed at this review))
- [x] CHK007 - Is the difference between an absent setting and "off" stated? [Clarity, Spec §Clarifications, §FR-001] (met: Clarifications Q3 and FR-001: off is sent, absent sends nothing)
- [x] CHK008 - Is "the same briefs" defined as a brief-and-seed set match? [Clarity, Spec §FR-005, §FR-006] (met: FR-005/FR-006: joined by brief and seed; differing sets refused)

## Requirement Consistency

- [x] CHK009 - Do FR-003/FR-004 (fields only with a setting) agree with FR-001 and FR-007 (no new field without one)? [Consistency] (met: FR-003/FR-004 scoped to runs with a setting (plan step), matching FR-001 and FR-007)
- [x] CHK010 - Does the empty-arrangement rule (status kept) agree with the pair report's "complete" definition? [Consistency, Spec §FR-002, Data model] (met: Clarifications Q4 and data-model Pair row: complete = status ok and not empty)
- [x] CHK011 - Does the limit-reason rule agree with the existing rule that reasoning is never named as a cause without a breakdown? [Consistency, Spec §US2 scenario 4] (met: User Story 2 scenario 4 and FR-004: reasoning only with a reported breakdown (MG-1293 rule))

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001 and SC-002 tied to named planted fixtures? [Measurability, Spec §SC-001, §SC-002] (met: SC-001 planted empty arrangement, SC-002 planted healthy short answer and 4 fixtures)
- [x] CHK013 - Is byte-identical replay of old reports measurable? [Measurability, Spec §SC-005] (met: SC-005 identical bytes on rewrite)

## Scenario and Edge Coverage

- [x] CHK014 - Is a Claude arm asked for a reasoning setting covered, and refused before any send? [Coverage, Spec §Edge Cases] (met: Edge Cases: Claude arm refused before any send; contract bench.reasoning_local_only)
- [x] CHK015 - Is a cell that failed before any answer covered? [Coverage, Spec §Edge Cases] (met: Edge Cases: failed-before-answer rule (made explicit at this review))
- [x] CHK016 - Is a zero-reasoning breakdown distinguished from "not reported"? [Edge Case, Spec §Edge Cases] (met: Edge Cases first bullet: zero reasoning is reported)

## Non-Functional and Boundaries

- [x] CHK017 - Are "no provider call, zero outbound connections, mocks never count" stated for the tests? [Spec §FR-008] (met: FR-008)
- [x] CHK018 - Is it stated that the results are not quality claims and add no metric row or CHART input? [Spec §FR-009] (met: FR-009)
- [x] CHK019 - Is ownership of a real comparison run (research or owner protocol decision) stated? [Assumption, Spec §Assumptions] (met: Assumptions: protocol decision belongs to research)
