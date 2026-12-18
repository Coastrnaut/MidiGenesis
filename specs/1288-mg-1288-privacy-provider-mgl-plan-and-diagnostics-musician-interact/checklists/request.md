# Plan request requirements checklist: MG-1288

**Purpose**: Unit tests for the requirements of the plan request content (unchosen values, stated values, registered
bytes, diagnostics, privacy)
**Created**: 2026-12-18

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is "stated" defined (structured field or a tempo/metre in the prose)? [Completeness, Spec §Assumptions]
- [x] CHK002 - Are both tempo and metre covered, each independently? [Completeness, Spec §FR-001, §FR-002, US1 scenario 3]
- [x] CHK003 - Is the exact text of a stated value given ("Tempo: N BPM", "Metre: N/D")? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is it unambiguous whether an unstated value is omitted or marked? [Clarity, Clarifications]
- [x] CHK005 - Is the registered-run client identified precisely (the plan does not decide unchosen values)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK006 - Are the stored session brief and the sent brief required to be the same text? [Consistency, Spec §FR-006]
- [x] CHK007 - Is the unchanged plan card / diagnostics behaviour consistent with the request change? [Consistency, Spec §FR-005, Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 - Are the success criteria countable from request text alone? [Measurability, Spec §SC-001..SC-004]
- [x] CHK009 - Is the planted always-120-and-4/4 case stated with its expected failure? [Acceptance, US1 scenario 5]

## Scenario and Edge Case Coverage

- [x] CHK010 - Is an explicit 120 BPM / 4/4 chosen by the musician covered (sent)? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is a draft not made from a brief covered? [Edge Case, Spec §Edge Cases]

## Non-Functional: Privacy

- [x] CHK012 - Is it stated that the payload only shrinks (nothing new is sent)? [Privacy, plan.md Constitution Check]

## Dependencies and Assumptions

- [x] CHK013 - Are MG-1982 (marks) and the MG-1280 amendment (plan decides) named as dependencies? [Dependency, Spec §Assumptions, plan.md]
- [x] CHK014 - Are the carried rows (MG-1328, MG-1345) excluded explicitly? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
