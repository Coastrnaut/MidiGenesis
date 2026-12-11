# Stakeholder Needs Checklist: Stakeholder needs (new requirements, level 1)

**Purpose**: Unit tests for the requirements of the stakeholder needs layer (need fields and sources, coverage rule,
workflows, recovery inventory, metamodel version 2, research inputs, separation from the product build)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are all mandatory need fields (id, title, statement, source, owner) and the allowed owner roles stated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the goal areas the needs must cover listed so a missing area can be found? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are the columns of the workflows table and the recovery inventory stated? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Are the metamodel version 2 changes (field, rules, options) listed in one requirement? [Completeness, Spec §FR-011]
- [ ] CHK005 - Is the content of the count report defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Are the allowed source kinds defined so a code-only source is clearly refused? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the coverage rule stated for all three cases (link only, note only, both, neither)? [Clarity, Spec §FR-003]
- [ ] CHK008 - Are the classes observed, inferred and proposed defined in plain words? [Clarity, Spec §FR-006]
- [ ] CHK009 - Is "workflow step names a need" made checkable (unknown ids, empty list, numbering)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK010 - Is the pilot subsystem named the same way in FR-006, the clarifications and the assumptions? [Consistency]
- [ ] CHK011 - Is the "none yet" wording the same in the scenarios, FR-003 and the data model? [Consistency]
- [ ] CHK012 - Is the use of research inputs as sources (not copies) consistent between FR-002 and FR-008? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Is each success criterion stated as a count or percentage that the rule check can report? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK014 - Is each planted fixture of FR-010 tied to the finding it must produce? [Measurability, Spec §FR-010]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are duplicate needs, protection needs ("must not") and needs that would need human listening covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is the empty inventory case covered? [Edge Case, Spec §Edge Cases]

## Non-Functional and Independence

- [ ] CHK017 - Is the separation from the product build and from `specs/` and the ledgers stated? [Coverage, Spec §FR-009]
- [ ] CHK018 - Is a time bound given for the rule check over the needs and tables? [Gap]

## Dependencies and Assumptions

- [ ] CHK019 - Are the parked start, Wave 0 acceptance, RP-230 and the hand-over to MG-1177 stated? [Dependency, Spec §Assumptions]
