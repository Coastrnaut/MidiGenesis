# Guide Requirements Quality Checklist: MG-574 Professional guide

**Purpose**: Reviewer audit of the MG-574 requirements (traceability, current names, honesty about missing UI)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [ ] CHK001 Are all five feature groups (piano roll, arrangement, versions, alternatives, shortcuts) required? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the traceability unit (workflow = `###` section) defined? [Clarity, Clarifications]
- [ ] CHK003 Are the workspace prerequisites for version workflows stated? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is "tested command" defined for features without studio UI? [Clarity, Spec §FR-004]
- [ ] CHK005 Is the source of each stated guarantee (the cited test's spec) required? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK006 Are key statements consistent with the keyboard map rather than duplicated tables? [Consistency, Spec §FR-006]
- [ ] CHK007 Are the version workflows consistent with the workspace format guide (append-only history, restore adds a version)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK008 Are SC-001..SC-003 objectively measurable by the guide check? [Measurability]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are lock refusals, stale previews and merge conflicts covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK010 Are features without UI (named versions, version diff, unhosted panels) explicitly addressed? [Coverage, Spec §FR-004]

## Non-Functional Requirements

- [ ] CHK011 Are keyboard-only paths required for the piano roll and timeline workflows? [Coverage, Spec §US1, §US2]
- [ ] CHK012 Is the no-provider boundary (MG-575) stated for proposal and revision-request topics? [Spec §Non-goals]

## Dependencies and Assumptions

- [ ] CHK013 Is the divergence from MG-571 recorded? [Dependency, Spec §Sequencing divergence]
- [ ] CHK014 Is the Professional level prerequisite for lanes documented? [Assumption, Spec §Assumptions]

## Notes

- 14 items, all unchecked for the lead.
