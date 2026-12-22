# Data Integrity and Record Compatibility Checklist: MG-2301

**Purpose**: Unit tests for the requirements of keeping intentional exception bars
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are the exception's fields and limits all stated (first bar, count, reason length, maximum number)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the refusal code and the "nothing written" guarantee stated for every invalid case? [Completeness, Spec §FR-002]
- [x] CHK003 - Is what the rolled-back round records (kept state, reason contents) specified? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "a note in an exception bar" defined (by note start)? [Clarity, Spec §Edge Cases]
- [x] CHK005 - Is the version a change is judged against named? [Clarity, Spec §FR-003, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Is "no finding is hidden" consistent with rolling back rounds that target exception bars? [Consistency, Spec §FR-007]
- [x] CHK007 - Are the resume rules consistent with the loop's existing "same base" refusal? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK008 - Is byte identity of records without exceptions stated as measurable (0 changed bytes)? [Measurability, Spec §SC-003]
- [x] CHK009 - Is the planted fault defined as the passed behaviour, matching the ledger's planted wording? [Acceptance Criteria, Spec §US3]

## Scenario and Edge Case Coverage

- [x] CHK010 - Are overlapping exceptions and exceptions on bars without findings covered? [Coverage, Spec §Edge Cases]
- [x] CHK011 - Is the interaction with stopping for stagnation covered? [Coverage, Spec §FR-006a]

## Dependencies and Scope

- [x] CHK012 - Is it stated that the critic, the revision roles and the iteration themselves are unchanged? [Scope, Plan §Research D1]
- [x] CHK013 - Is it stated that no tool, command or screen element is added? [Scope, Spec §FR-008]
