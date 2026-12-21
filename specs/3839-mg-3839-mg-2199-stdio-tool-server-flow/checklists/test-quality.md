# Test-Quality Checklist: Song workspace tool server over stdio end to end (W7-106)

**Purpose**: Review whether the requirements for the W7-106 flow test are complete, clear and verifiable
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all steps of the flow (start, initialize, tools/list, read, propose, exit, reopen) named as requirements? [Completeness, Spec §FR-001..FR-005]
- [ ] CHK002 Is the fixture song (track count, note count, lock state) specified so the read reply can be checked exactly? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the expected fields of each reply listed for every request? [Completeness, Spec §US1, contracts/flow-checker.md]
- [ ] CHK004 Is the after-exit state of the workspace (main unchanged, candidate on a draft branch) required? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Are the per-reply and exit bounds given as numbers? [Clarity, Spec §FR-002, §FR-004]
- [ ] CHK006 Is "wrong reply" defined for the read step? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is "clean exit" defined (exit code and stdout content)? [Clarity, Spec §FR-004]
- [ ] CHK008 Is the change made by the proposal stated exactly (which note, by how much)? [Clarity, Spec §US1 AS4]

## Requirement Consistency

- [ ] CHK009 Is the exit bound consistent with the stand-in's planted hang duration so the hang is caught rather than waited out? [Consistency, Spec §FR-004, research.md R3]
- [ ] CHK010 Do the planted modes in User Story 2, FR-006, SC-002 and the data model list the same modes? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 Does each planted mode name the step at which it must be caught? [Measurability, Spec §US2]
- [ ] CHK012 Is a control (faithful relay) required so a planted failure cannot come from the stand-in itself? [Measurability, Spec §US2 AS6]
- [ ] CHK013 Is the user-flows table change (state and test name) stated and checkable? [Measurability, Spec §FR-008, §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a start failure, a non-JSON reply and an extra notification line covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the interactive mode (input kept open) required so a buffering server is caught? [Coverage, Spec §FR-002, §US2 AS3]

## Non-Functional Requirements

- [ ] CHK016 Are offline and no-provider constraints stated? [Security/Privacy, Spec §FR-007, §SC-004]
- [ ] CHK017 Is it required that the test stops only processes it started? [Safety, Spec §FR-009]
- [ ] CHK018 Is the registration scope (Qt builds only, not the Qt-free core) stated? [Dependency, Spec §Clarifications]

## Dependencies and Assumptions

- [ ] CHK019 Is the dependency on the MG-968 stand-in and its modes documented? [Assumption, Spec §Assumptions]
- [ ] CHK020 Is the need (or not) for RUN_SERIAL justified? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
