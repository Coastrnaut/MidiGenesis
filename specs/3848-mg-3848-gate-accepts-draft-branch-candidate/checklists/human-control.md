# Human Control Requirements Quality Checklist: Gate accepts a draft-branch target

**Purpose**: Validate the MG-3848 requirements (promotion stays with the person, read-only gate, target interface) before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion met, not that the code is done.

## Requirement Completeness

- [x] CHK001 - Is it stated that the gate writes nothing for any target (no version, approval or branch)? [Completeness, Spec §FR-004]
- [x] CHK002 - Is the answer required to say that nothing was promoted and who can approve? [Completeness, Spec §FR-005]
- [x] CHK003 - Is the reference for locked material on a branch target defined? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK004 - Are the refusals for a missing song, an unknown branch, both targets and no target specified? [Completeness, Spec §Edge Cases, FR-008]

## Requirement Clarity

- [x] CHK005 - Is "gated like one on main" defined as the same verdict, counts and diagnostics as a session candidate? [Clarity, Spec §SC-001]
- [x] CHK006 - Is "a planted silent promotion" defined (the assistant writing the candidate onto main) with the expected refusal? [Clarity, Spec §FR-006, US2]

## Requirement Consistency

- [x] CHK007 - Do the session-target requirements (unchanged answers) agree with the new optional answer fields? [Consistency, Spec §FR-007, Clarifications]
- [x] CHK008 - Is the read-only requirement consistent with a read-only song workspace still being gated? [Consistency, Spec §Edge Cases, FR-004]

## Acceptance Criteria Quality

- [x] CHK009 - Does each success criterion name a count that can be checked (writes, refusals, equality)? [Measurability, Spec §SC-001..SC-004]

## Scenario Coverage

- [x] CHK010 - Is the locked-note failure on a draft branch covered as an acceptance scenario? [Coverage, Spec §US1 scenario 2]
- [x] CHK011 - Is gating `main` itself addressed? [Edge Case, Spec §Edge Cases]

## Dependencies and Assumptions

- [x] CHK012 - Is the reliance on the workspace service's existing refusal of agent writes to main recorded? [Assumption, Spec §Assumptions]
- [x] CHK013 - Are other evaluation tools explicitly out of scope? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
