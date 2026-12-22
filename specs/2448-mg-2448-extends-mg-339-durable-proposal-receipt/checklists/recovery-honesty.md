# Recovery Honesty Checklist: MG-2448 landing report and restore

**Purpose**: Requirements-quality review of what the landing report and restore may claim
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are all four landing states defined with the exact condition for each? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the candidate base assertion and its refusal specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are the restore's outputs for zero and one stored candidate both specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the behaviour for an unknown request and a damaged stored version defined? [Exception Flow, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 - Is "landed" defined by a measurable comparison (note content, which versions are searched)? [Clarity, Spec §FR-003, Clarifications]
- [ ] CHK006 - Is "the Original" defined as one specific stored version rather than the latest head? [Clarity, Spec §FR-005, Assumptions]
- [ ] CHK007 - Is the branch the landing is judged on defined, with a refusal for others? [Clarity, Spec §FR-003a]

## Requirement Consistency

- [ ] CHK008 - Is the precedence between landed and received-not-landed consistent between stories and FR-003? [Consistency, Spec §US1, FR-003]
- [ ] CHK009 - Is an undone approved version treated consistently with the landed rule? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each acceptance test name a planted fault that must make it fail? [Measurability, Spec §SC-003]
- [ ] CHK011 - Are counts (0/1 candidates, 4 states) stated as exact numbers? [Measurability, Spec §SC-001, SC-002]

## Non-Functional Requirements

- [ ] CHK012 - Is it stated that nothing is stored, dispatched, retried or resent and no provider is contacted? [Non-Functional, Spec §FR-006]
- [ ] CHK013 - Is the sentence for each state required to never claim a landing the records do not show? [Non-Functional, Spec §FR-004]
- [ ] CHK014 - Is the read-only workspace case covered? [Coverage, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
