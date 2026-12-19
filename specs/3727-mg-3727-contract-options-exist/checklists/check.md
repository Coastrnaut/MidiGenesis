# Check Requirements Quality Checklist: Contract options exist (MG-3727)

**Purpose**: Unit tests for the requirements of the contract-options check (reviewer, before implement)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.

## Parsing rules

- [ ] CHK001 Is which files are read (folder pattern and extension) specified? [Completeness, Spec §FR-002]
- [ ] CHK002 Is what counts as a command line, including continuation lines, specified? [Clarity, Spec §FR-002]
- [ ] CHK003 Is how the command name is matched (one or two words, longest first) defined? [Clarity, Spec §FR-003]
- [ ] CHK004 Are option spellings with `=`, brackets and punctuation addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK005 Are `--help` and `--version` lines excluded explicitly? [Edge Case]

## Findings and exit

- [ ] CHK006 Does a finding name the contract, tool, command and option? [Completeness, Spec §FR-005]
- [ ] CHK007 Are the exit codes for pass, finding, usage and io stated consistently with the contract? [Consistency, Spec §FR-007, contracts/cli.md]
- [ ] CHK008 Is the treatment of raw commands stated? [Coverage, Spec §Edge Cases]

## Known list

- [ ] CHK009 Is the known list's line format defined, including comments and the reason field? [Clarity, Spec §FR-006]
- [ ] CHK010 Are stale entries' handling and the "only shrinks" rule stated? [Completeness, Spec §FR-006, §SC-004]
- [ ] CHK011 Is who may be listed (gated folders only) stated and how it is kept? [Consistency, Spec §FR-010, Clarifications]

## Scope and acceptance

- [ ] CHK012 Is midigenesis exclusion stated with its reason and follow-up? [Scope, Spec §Assumptions]
- [ ] CHK013 Are both acceptance tests (tree pass, planted failure) measurable? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK014 Is the MG-3713 members.json drift traced to its resolution? [Traceability, Spec §SC-003]
- [ ] CHK015 Is a missing or unreadable specs folder defined as an error, not a pass? [Edge Case]

## Notes

- Reviewed by the feature agent under the autonomous rule; `/speckit-implement` reads these markers only.
