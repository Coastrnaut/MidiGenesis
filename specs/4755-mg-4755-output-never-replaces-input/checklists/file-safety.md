# File Safety Requirements Checklist: MG-4755 output never replaces an input

**Purpose**: Unit tests for the requirements: which names are compared, when a person is asked, what a failed write leaves behind
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Is every output option of compile, decompile and import paired with every file that command reads? [Completeness, Spec §FR-001..FR-003]
- [ ] CHK002 Is the case of two outputs that are one file specified for each command with more than one output? [Completeness, Spec §FR-001, §FR-003, §US1]
- [ ] CHK003 Does the command table list every command of the three programs that takes an output path? [Completeness, Spec §FR-006, contracts/command-table.md]

## Requirement Clarity

- [ ] CHK004 Are the exit code and the content of the message specified for a refusal? [Clarity, Spec §FR-004]
- [ ] CHK005 Are the spellings of "the same file" listed, and is it said what happens where the system cannot tell? [Clarity, Spec §FR-005, §US2]
- [ ] CHK006 Is it clear which gaps are closed and which are only reported, with a reason for each? [Clarity, Spec §FR-006, contracts/command-table.md]

## Requirement Consistency

- [ ] CHK007 Do the commands that edit in place on purpose agree between the spec, the table and MG-4759? [Consistency, Spec §Edge Cases]
- [ ] CHK008 Do the clarification, FR-001 and FR-009 agree that `--base X --project X` is allowed and told? [Consistency, Spec §Clarifications, §FR-001]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be decided from bytes, exit codes or a list of files? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK010 Is there a planted fault for each user story? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK011 Is replacing an unrelated older file specified as unchanged? [Coverage, Spec §FR-007]
- [ ] CHK012 Is a backup copy that is also an input covered by a requirement? [Edge Case, Spec §FR-008, §Clarifications]

## Dependencies & Assumptions

- [ ] CHK013 Is the comparison with research's own runs required before the work is called done? [Dependency, Spec §SC-003]
- [ ] CHK014 Is new visible wording listed for the owner? [Completeness, Plan §New wording for the owner]
