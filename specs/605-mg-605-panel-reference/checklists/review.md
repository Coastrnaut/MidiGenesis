# Review Checklist: MG-605 Panel reference

**Purpose**: Requirements-quality review (unit tests for the English of spec.md, plan.md and the contract)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not
mean the implementation is done. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [x] CHK001 - Is the set of documented kinds stated exhaustively, with the reason menus and commands are excluded? [Completeness, Spec §FR-002, Assumptions]
- [x] CHK002 - Are all fields of an entry listed, each mapped to a catalogue field? [Completeness, Spec §FR-003, data-model]
- [x] CHK003 - Are all six defect classes defined with a rule that decides them? [Completeness, Spec §FR-006, contract §Checks]
- [x] CHK004 - Is the section order of the document fixed, including empty-section wording? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the anchor rule specified precisely enough that MG-599 can derive an anchor from an id without reading the generator? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "stale" defined as a byte comparison against a fresh render, with what is reported? [Clarity, Spec §US2, contract]
- [x] CHK007 - Is "when you need it" defined from catalogue fields only, with the frequency wording mapping? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 - Is the Panels tab key wording consistent with the catalogue and with the parallel MG-597 decision, or is the dependency stated? [Consistency, Assumptions, Gap]
- [x] CHK009 - Do the section rules in the data model cover every home type the catalogue allows, with no item in two sections? [Consistency, data-model]

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-004 objectively measurable by the checker or the self-test? [Measurability, Spec §SC]
- [x] CHK011 - Is the CTest pass signal (summary line with 0 defects) specified? [Measurability, contract §Command]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are invalid catalogue inputs (missing file, bad JSON, missing field, unknown group or page) covered with an outcome? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are Markdown-breaking characters (pipes, line breaks) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the retired-item case defined, including the reason text? [Edge Case, Clarifications]

## Non-Functional Requirements

- [x] CHK015 - Are determinism (LF, order) and no-network requirements stated? [NFR, Spec §FR-008, §FR-009]
- [x] CHK016 - Is truthful wording required so the reference never describes a layout the catalogue does not hold? [NFR-002]

## Dependencies and Assumptions

- [x] CHK017 - Is the divergence from the plan's sequencing (MG-605 before MG-604) recorded with why it is safe? [Dependency, Spec header]
- [x] CHK018 - Is the reliance on `governance.ia_catalogue` for code-to-catalogue coverage stated so the gap is not assumed covered here? [Assumption, Clarifications]
- [x] CHK019 - Is the evidence expected (red-phase log, green logs) named? [Traceability, plan §Constitution Check]

## Notes

- Items are left unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; Lead review 2026-12-02: requirement present in spec.md and traced in tasks.md/tests
