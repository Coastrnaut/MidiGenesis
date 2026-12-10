# Build Isolation Requirements Checklist: Paid program split into mg_real_run

**Purpose**: Unit tests for the requirements of MG-1081
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is it stated which behaviour the new program must keep (commands, options, exit codes, outputs, process set-up)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all forms by which a test could start the paid program covered (name, target file, argument)? [Completeness, Spec §FR-005]
- [ ] CHK003 - Are all references that must follow the move listed (freeze tool list, lab binary check, current runbooks)? [Completeness, Spec §FR-007]
- [ ] CHK004 - Is the option's name, default and effect stated? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "current runbook" versus "historical record" defined? [Clarity, Spec §Assumptions, §Clarifications]
- [ ] CHK006 - Is it clear that the bin-root manifest lists the program while installed packages do not? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK007 - Do US3-2, FR-006 and the Assumptions agree about the manifest? [Consistency]
- [ ] CHK008 - Is the option's dependency on tests being built consistent between FR-004 and US3-1? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 - Is output parity measurable (what is compared, against which build)? [Measurability, Spec §SC-004]
- [ ] CHK010 - Are the planted refusal cases counted? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Is the frozen build's unchanged command addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 - Is the "tests on, paid program off" configuration addressed? [Coverage, Spec §US3-1, §Edge Cases]

## Non-Functional

- [ ] CHK013 - Is it stated that no test starts the paid program against a provider? [Security, Spec §FR-008]
- [ ] CHK014 - Is the Windows byte-identity of other programs addressed? [Gap]

## Dependencies and Assumptions

- [ ] CHK015 - Are MG-1013 (tier check) and MG-1078 named as predecessors with what they provide? [Dependency, Spec §Input]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
