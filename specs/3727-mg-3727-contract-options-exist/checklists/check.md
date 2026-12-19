# Check Requirements Quality Checklist: Contract options exist (MG-3727)

**Purpose**: Unit tests for the requirements of the contract-options check (reviewer, before implement)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; it does not mean the code is done.

## Parsing rules

- [x] CHK001 Is which files are read (folder pattern and extension) specified? [Completeness, Spec §FR-002]
- [x] CHK002 Is what counts as a command line, including continuation lines, specified? [Clarity, Spec §FR-002]
- [x] CHK003 Is how the command name is matched (one or two words, longest first) defined? [Clarity, Spec §FR-003]
- [x] CHK004 Are option spellings with `=`, brackets and punctuation addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK005 Are `--help` and `--version` lines excluded explicitly? [Edge Case]

## Findings and exit

- [x] CHK006 Does a finding name the contract, tool, command and option? [Completeness, Spec §FR-005]
- [x] CHK007 Are the exit codes for pass, finding, usage and io stated consistently with the contract? [Consistency, Spec §FR-007, contracts/cli.md]
- [x] CHK008 Is the treatment of raw commands stated? [Coverage, Spec §Edge Cases]

## Known list

- [x] CHK009 Is the known list's line format defined, including comments and the reason field? [Clarity, Spec §FR-006]
- [x] CHK010 Are stale entries' handling and the "only shrinks" rule stated? [Completeness, Spec §FR-006, §SC-004]
- [x] CHK011 Is who may be listed (gated history, or a pending feature's planned command) stated and how it is kept? [Consistency, Spec §FR-010, Clarifications]

## Scope and acceptance

- [x] CHK012 Is midigenesis exclusion stated with its reason and follow-up? [Scope, Spec §Assumptions]
- [x] CHK013 Are both acceptance tests (tree pass, planted failure) measurable? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK014 Is the MG-3713 members.json drift traced to its resolution? [Traceability, Spec §SC-003]
- [x] CHK015 Is a missing or unreadable specs folder defined as an error, not a pass? [Edge Case]

## Notes

- Review fixes: CHK007 and CHK015 (exit 2 usage, exit 3 io named in FR-007 and Edge Cases).

- Reviewed by the feature agent under the autonomous rule; `/speckit-implement` reads these markers only.
