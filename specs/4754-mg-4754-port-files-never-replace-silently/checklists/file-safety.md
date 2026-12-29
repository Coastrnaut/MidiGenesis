# File Safety Requirements Checklist: MG-4754 port files

**Purpose**: Unit tests for the requirements: which names are compared, when a person is asked, what a failed write leaves behind
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

## Requirement Completeness

- [ ] CHK001 Is every file name that an export writes (each port file, the routing file) covered by the comparison requirement? [Completeness, Spec §FR-001]
- [ ] CHK002 Is every file named in the command listed as something to compare against, including a routing file that does not exist yet? [Completeness, Spec §Clarifications, §FR-001]
- [ ] CHK003 Is the studio's behaviour defined for "yes", "no", a closed question and the case that nothing exists? [Completeness, Spec §US2]

## Requirement Clarity

- [ ] CHK004 Is "the same file" defined by listed spellings and links? [Clarity, Spec §FR-002]
- [ ] CHK005 Is it stated which existing files are refused, which are replaced and which are asked about, for each of the two programs? [Clarity, Spec §FR-001, §FR-003, §FR-004]
- [ ] CHK006 Is the content of the message after a failed write specified for both outcomes (everything put back, or not)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Does replacing an older port file on the command line agree with the documented rule for a single-file export? [Consistency, Spec §Background, §FR-003]
- [ ] CHK008 Do the requirement to put files back and the note about a killed program agree? [Consistency, Spec §FR-005, §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be decided by comparing bytes, exit codes or a count of questions? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK010 Is there a planted fault for each user story? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are the one-port export and an older port file with a higher number both addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is the effect on scripts that repeat an export specified? [Coverage, Spec §SC-004]

## Dependencies & Assumptions

- [ ] CHK013 Are the exports that are left out (MCP, part clips, bundles) named with a reason? [Assumption, Spec §Assumptions]
- [ ] CHK014 Is new visible wording listed for the owner? [Completeness, Plan §New wording for the owner]
