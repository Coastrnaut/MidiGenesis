# Review Checklist: MG-604 AI-first user guide

**Purpose**: Requirements-quality review (unit tests for the English of spec.md, plan.md and the contract)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not
mean the implementation is done. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Are all eleven flow steps named in a fixed order with a keyword each? [Completeness, Spec §FR-001, data-model]
- [x] CHK002 - Is the offline path (Compose offline, announced fallback) required as its own section? [Completeness, Spec §FR-006]
- [x] CHK003 - Are the consent and billing statements required before the key step? [Completeness, Spec §FR-006, Edge Cases]
- [x] CHK004 - Is the AI composer guide's relationship to the quickstart (pointer, no repetition) specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 - Is "obsolete menu name" defined by a source (retired catalogue menus plus a reasoned list), not by judgement? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 - Is "traced to a tested command" defined as a registered CTest test cited per step section? [Clarity, Spec §FR-003]
- [x] CHK007 - Is the screenshot reuse rule (still shows what the step describes) stated with the list of reused captures? [Clarity, Spec §FR-005, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the rule for not naming MG-596/597 keys consistent with "describe the final layout"? [Consistency, Spec header, Clarifications]
- [x] CHK009 - Do the MG-573 and MG-604 checks on the same file have compatible rules? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 countable by the checker and the self-test? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are no-key/no-local-model, rejected key and fallback cases covered in the guide requirements? [Coverage, Spec §Edge Cases]
- [x] CHK012 - Is the guided tour positioned as optional? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK013 - Is the no-fabrication rule for pictures stated with the pending marker text? [Honesty, Spec §FR-005]
- [x] CHK014 - Is key handling (no key text in docs) stated? [Privacy, Gap]

## Dependencies and Assumptions

- [x] CHK015 - Is the reliance on the live-checked keyboard map as the command authority stated? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the later MG-609 re-capture dependency recorded? [Dependency, Spec header]

## Notes

- Items are left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
