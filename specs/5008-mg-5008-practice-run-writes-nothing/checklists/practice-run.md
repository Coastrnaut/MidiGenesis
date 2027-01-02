# Requirements Quality Checklist: practice runs and options without effect

**Purpose**: Check the requirements for practice runs, refusals and the named exceptions before they are built
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Ownership**: for the outside judge. `[x]` means that the judge finds the requirement well written, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all groups of commands that offer a practice run named? [Completeness, Spec §Words, §User Stories]
- [ ] CHK002 Is "writes nothing" broken down into files, folders, the song's folder and places that an option names? [Completeness, Spec §US2/AS1, §FR-003]
- [ ] CHK003 Are exit code, message and state of the older file specified for a refused option? [Completeness, Spec §US1, §FR-001]
- [ ] CHK004 Are the commands left out of this work named with the reason or the id that covers them? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is "option without effect" defined so that two readers sort the same options? [Clarity, Spec §Words]
- [ ] CHK006 Is it clear whether `mgl compile` and `mgl format` get a practice run or a refusal? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the plan that the factory's practice run writes stated as an exception, with its reason? [Clarity, Spec §Clarifications, §FR-006]

## Requirement Consistency

- [ ] CHK008 Do SC-001 and FR-006 agree about the one file that a practice run may write? [Consistency, Spec §SC-001, §FR-006]
- [ ] CHK009 Do FR-001 and FR-002 leave no option of the usage in doubt? [Consistency, Spec §FR-001, §FR-002]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are the checks of the real run required in the practice run too? [Coverage, Spec §FR-003]
- [ ] CHK011 Is the secret of a blind listening packet covered in a practice run? [Coverage, Spec §FR-004]
- [ ] CHK012 Are a missing output folder, an existing file and the scratch copy addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is contact with a provider excluded? [Coverage, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK014 Can "every command" be measured without trusting a list kept by hand? [Measurability, Spec §SC-001]
- [ ] CHK015 Does a named test fail when today's faults come back? [Measurability, Spec §SC-004]

## Dependencies

- [ ] CHK016 Are the neighbours that change the same commands named? [Dependency, Spec §Dependencies]
