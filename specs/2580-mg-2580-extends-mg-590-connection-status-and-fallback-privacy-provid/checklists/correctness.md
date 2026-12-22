# Correctness Checklist: MG-2580 timeout vs connection failure

**Purpose**: Requirements-quality review of the remote timeout status, Retry by send count and changed expectations
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement written well enough; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Are the exact status texts for a remote timeout and a remote connection failure both specified? [Completeness, Spec §FR-001, Contract]
- [ ] CHK002 Is the announcement wording for a timeout specified, including that the studio continues offline? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it stated that both failures keep the offline fallback and offer Retry? [Completeness, Spec §FR-003]
- [ ] CHK004 Are the expectations that change named, with their old and new values? [Completeness, Research §R2, Spec §SC-004]

## Requirement Clarity

- [ ] CHK005 Is "Retry never resends" defined by a measurable count (provider sends unchanged, one check)? [Clarity, Spec §FR-004, §SC-003]
- [ ] CHK006 Is "the same provider" made checkable (no other provider's check runs)? [Clarity, Spec §US2]

## Requirement Consistency

- [ ] CHK007 Are the local provider names (MG-2299) kept unchanged consistently in spec, data model and contract? [Consistency, Spec §FR-005, Edge Cases]
- [ ] CHK008 Do the contract texts match the acceptance scenarios word for word? [Consistency, Spec §US1]

## Scenario and Edge Coverage

- [ ] CHK009 Is a timeout while still connecting addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Is the planted MG-590 mapping named as a fault the test must refuse? [Coverage, Spec §SC-002]

## Non-Functional and Scope

- [ ] CHK011 Are the mock-only, no-network constraints stated? [Non-Functional, Spec §FR-006]
- [ ] CHK012 Are AC-2..AC-4 explicitly placed out of scope as a split, with the tests that already exercise Continue offline named? [Scope, Spec §Assumptions, Clarifications]
