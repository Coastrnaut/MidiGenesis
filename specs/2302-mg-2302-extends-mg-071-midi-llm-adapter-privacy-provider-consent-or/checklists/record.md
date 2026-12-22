# Phrase Outcome Record Requirements Quality Checklist: MG-2302

**Purpose**: Validate that the record requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the closed set of source values stated, with the rule that picks each one? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 - Is the mark text for every non-model source stated in the spec, not only in the data model? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is "real model" defined without needing a network call to decide it? [Clarity, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "counts as model validation" tied to exactly one source? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is "run record" tied to a concrete product record? [Clarity, Assumptions, Research R1]

## Requirement Consistency

- [ ] CHK006 - Do spec, data model and contract agree that notes, engine text and log stay unchanged? [Consistency, Spec §FR-004, Contract]
- [ ] CHK007 - Is the fallback of a non-mock provider consistent between edge cases and clarifications? [Consistency, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK008 - Are the success criteria countable (3 of 3 sources, 0 wrong validations, identical notes, 1 of 1 planted fault)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK009 - Is the planted MG-071-state record described precisely enough to build? [Measurability, Spec §FR-005]

## Scenario and Edge Case Coverage

- [ ] CHK010 - Are mock-with-unusable-replies and locked-track refusals covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [ ] CHK011 - Are "no network, no spend, scripted providers only" and the Qt-free core stated? [Security, Spec §FR-005, Plan]

## Dependencies and Assumptions

- [ ] CHK012 - Is the MG-138 removal of the adapter backend and the reuse of the MG-066 route stated? [Assumption, Spec Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
