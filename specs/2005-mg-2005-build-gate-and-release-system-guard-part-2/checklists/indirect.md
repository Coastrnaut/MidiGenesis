# Indirect dependency checklist: requirements quality

**Purpose**: Check that the indirect rule, its exceptions and its output are fully and clearly required
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Is it defined through which files a chain may run? [Completeness, Spec §FR-001]
- [ ] CHK002 Are the parts of a finding listed? [Completeness, Spec §FR-002]
- [ ] CHK003 Is it defined what happens to includes that name no file of the repository? [Completeness, Spec §Edge Cases]

## Clarity

- [ ] CHK004 Is the number of findings for one forbidden include defined? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the effect of an approved exception on the result stated without doubt? [Clarity, Spec §FR-005]
- [ ] CHK006 Is it stated which link forms are seen and which are not? [Clarity, Spec §FR-003, §Assumptions]

## Consistency

- [ ] CHK007 Do the exception rule and "none is added to an allow-list" agree? [Consistency, Spec §US1-4, §FR-004, §FR-005]
- [ ] CHK008 Do spec and contract use the same content for findings and notes? [Consistency, Spec §FR-002, §FR-005, contracts/]

## Measurability and coverage

- [ ] CHK009 Can each success criterion be decided by a test or a written record? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK010 Are cycles, comments and conditional includes covered? [Coverage, Spec §Edge Cases, §FR-006]
- [ ] CHK011 Does each user story have Given/When/Then scenarios, a passing case included? [Coverage, Spec §US1..US3]
- [ ] CHK012 Is it stated that the check sends nothing and starts nothing? [Privacy, Spec §Assumptions]
