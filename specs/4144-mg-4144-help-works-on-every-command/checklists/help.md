# Requirements Quality Checklist: help without an effect

**Purpose**: Check the requirements for help, the list of commands and the refusals before they are built
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: for the outside judge. `[x]` means that the judge finds the requirement well written, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Are all programs that must follow the rule named, and those that need not, with a reason? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK002 Is "do nothing" broken down into files, runs, programs, input, keys and providers? [Completeness, Spec §FR-001]
- [ ] CHK003 Are channel, exit code and content of the help all specified? [Completeness, Spec §FR-002]
- [ ] CHK004 Are the refusals of `lifecycle` specified for unknown, repeated and incomplete options? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is it clear when `-h` is a value and when it asks for help? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the reading of `--help` after a value option decided, and its difference from research's sentence given with a reason? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is the length of a line stated with its unit and with the case of one long text? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 Do the rule for an unknown command and the rule for help anywhere in the line agree? [Consistency, Spec §Clarifications, §FR-002]
- [ ] CHK009 Do the unchanged exit codes of a bare call agree with the changed ones of help? [Consistency, Spec §FR-007, §FR-008]
- [ ] CHK010 Is the order between the refusal of a key on the command line and help stated? [Consistency, Spec §Edge Cases]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are lines with several faults, or with help given twice, covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is a private song named in a line with help covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is a command that is added later covered? [Coverage, Spec §US3]
- [ ] CHK014 Is the window program without a console covered? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK015 Can "every command" be measured without a list kept by hand? [Measurability, Spec §SC-001]
- [ ] CHK016 Does a named test fail when today's fault comes back? [Measurability, Spec §SC-002]

## Dependencies

- [ ] CHK017 Are the neighbouring changes of the dispatcher and the exclusion of `real_validation` named? [Dependency, Spec §Dependencies]
