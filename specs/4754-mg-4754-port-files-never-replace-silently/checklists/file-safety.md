# File Safety Requirements Checklist: MG-4754 port files

**Purpose**: Unit tests for the requirements: which names are compared, when a person is asked, what a failed write leaves behind
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Is every file name that an export writes (each port file, the routing file) covered by the comparison requirement? [Completeness, Spec §FR-001]
- [x] CHK002 (g34d) Is every file named in the command listed as something to compare against, including a routing file that does not exist yet? [Completeness, Spec §Clarifications, §FR-001]
- [x] CHK003 (g34d) Is the studio's behaviour defined for "yes", "no", a closed question and the case that nothing exists? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK004 (g34d) Is "the same file" defined by listed spellings and links? [Clarity, Spec §FR-002]
- [x] CHK005 (g34d) Is it stated which existing files are refused, which are replaced and which are asked about, for each of the two programs? [Clarity, Spec §FR-001, §FR-003, §FR-004]
- [x] CHK006 (g34d) Is the content of the message after a failed write specified for both outcomes (everything put back, or not)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK007 (g34d) Does replacing an older port file on the command line agree with the documented rule for a single-file export? [Consistency, Spec §Background, §FR-003]
- [x] CHK008 (g34d) Do the requirement to put files back and the note about a killed program agree? [Consistency, Spec §FR-005, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK009 (g34d) Can each success criterion be decided by comparing bytes, exit codes or a count of questions? [Measurability, Spec §SC-001..SC-005]
- [x] CHK010 (g34d) Is there a planted fault for each user story? [Acceptance Criteria, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK011 (g34d) Are the one-port export and an older port file with a higher number both addressed? [Coverage, Spec §Edge Cases]
- [x] CHK012 (g34d) Is the effect on scripts that repeat an export specified? [Coverage, Spec §SC-004]

## Dependencies & Assumptions

- [x] CHK013 (g34d) Are the exports that are left out (MCP, part clips, bundles) named with a reason? [Assumption, Spec §Assumptions]
- [x] CHK014 (g34d) Is new visible wording listed for the owner? [Completeness, Plan §New wording for the owner]
