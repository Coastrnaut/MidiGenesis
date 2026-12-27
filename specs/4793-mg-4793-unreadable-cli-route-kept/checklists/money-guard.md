# Money guard Checklist: Claude Code stays off while its settings file cannot be read

**Purpose**: Check that the requirements protect the person's cap, count and consents, and that the wording is clear
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the reviewer. `[x]` means that the requirement is well written, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all cases in which the file counts as unreadable listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all actions that write the file or start a program covered by the refusal? [Completeness, Spec §FR-002]
- [ ] CHK003 Does the spec name every other writer of the file, or say that there is none? [Completeness, Spec §Background]
- [ ] CHK004 Is it specified what the person can do, for damage as well as for a newer version? [Completeness, Spec §Owner texts]

## Requirement Clarity

- [ ] CHK005 Is it clear when a repaired file counts again? [Clarity, Spec §FR-004]
- [ ] CHK006 Is it clear why the program does not rename the file itself? [Clarity, Spec §Clarifications]
- [ ] CHK007 Do the texts say plainly what renaming the file costs the person? [Clarity, Spec §Owner texts T3]
- [ ] CHK008 Is "takes Claude Code's place" defined for a file that says "off" and for one that does not? [Clarity, Spec §FR-008]

## Requirement Consistency

- [ ] CHK009 Do FR-004 and FR-005 agree about what happens right after a repair? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK010 Do the reasons in T2 match the cases in FR-001? [Consistency, Spec §FR-001, §Owner texts]
- [ ] CHK011 Does FR-008 agree with the rule that nothing switches silently between providers? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK012 Can "nothing is started" and "keeps its bytes" be measured in every case? [Measurability, Spec §SC-001]
- [ ] CHK013 Does each plant belong to one named rule? [Traceability, Spec §FR-001 to §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK014 Is a second program that writes the file during a send covered? [Coverage, Spec §US3]
- [ ] CHK015 Are a cap without a count and a consent without "withdrawn" covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is a missing file told apart from an unreadable one, with the follow-up named? [Coverage, Spec §Clarifications]

## Dependencies & Assumptions

- [ ] CHK017 Are the limits to MG-4321 and MG-4833 stated? [Dependency, Spec §Edge Cases, §Assumptions]

## Notes

- `/speckit-implement` reads the state of these boxes and does not change them.
