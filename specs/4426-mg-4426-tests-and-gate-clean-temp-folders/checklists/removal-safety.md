# Removal Safety Checklist: Tests and the gate clean up their temporary folders

**Purpose**: Are the requirements on what is never removed complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement well written, not that it is built. Boxes stay open for a reader
who did not write the spec.

## Requirement Completeness

- [ ] CHK001 Are all kinds of folders that must never be removed listed: in use, child still running, another program, no note? [Completeness, Spec §FR-004, §FR-005]
- [ ] CHK002 Is it said what happens to a folder that looks like a run folder but has no owner note? [Completeness, Spec §FR-005, Edge Cases]
- [ ] CHK003 Are the folders outside the temporary folder that a test makes (Qt settings) covered, with the rule that says whose they are? [Completeness, Spec §FR-009]
- [ ] CHK004 Is there a way to switch each removal off, and is it named for tests and for the gate? [Completeness, Spec §FR-007, §FR-014]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-016]

## Requirement Clarity

- [ ] CHK006 Is "left-over" defined so that two readers would sort the same folder the same way? [Clarity, Spec §FR-005]
- [ ] CHK007 Is "still used" explained for a run that was killed while a program it started goes on? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK008 Is the limit for the folder of an earlier gate given as a number and from which moment it counts? [Clarity, Spec §FR-012]

## Requirement Consistency

- [ ] CHK009 Do "removed after a failure" for tests and "kept after a failure" for the gate stand side by side with a reason for each? [Consistency, Spec §FR-002, §FR-011]
- [ ] CHK010 Does the 24 hour rule of the gate agree with "only its own left-overs", or is the exception stated? [Consistency, Spec §FR-013, Clarifications]
- [ ] CHK011 Does the changed meaning of the older check for left folders agree with its own requirements? [Consistency, Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are two runs of the same program at the same moment covered? [Coverage, Edge Cases]
- [ ] CHK013 Is the reuse of a process number covered? [Coverage, Edge Cases]
- [ ] CHK014 Is it said that a removal that fails changes no test result? [Coverage, Spec §FR-008]
- [ ] CHK015 Is the gap between two steps of a gate workflow covered, when no process holds the folder? [Coverage, Spec §FR-012]

## Acceptance Criteria Quality

- [ ] CHK016 Does every rule that keeps a folder have a planted folder that would go without the rule? [Measurability, Spec §SC-003]
- [ ] CHK017 Can "no single test had to be changed" be read off the change itself? [Measurability, Spec §SC-005]

## Dependencies & Assumptions

- [ ] CHK018 Is the assumption that all registered C++ tests use the shared start checked against the build files? [Assumption]
- [ ] CHK019 Is it said what happens to the folders made before this feature? [Assumption]

