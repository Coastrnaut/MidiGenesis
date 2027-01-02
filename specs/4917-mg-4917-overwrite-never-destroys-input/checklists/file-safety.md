# File Safety Requirements Checklist: MG-4917 --overwrite never destroys what is being read

**Purpose**: Unit tests for the requirements: which files count as read, when a command refuses, what stays possible
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Review Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it does not mean that code is
done. Every box is left open for an outside judge.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Is "input" defined for the song, options, lists, requests and scripts? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 (g34d) Are all four open rows of MG-4755 covered by a requirement or a named rest? [Completeness, Spec §SC-002]
- [x] CHK003 (g34d) Are the moments of the check specified for several outputs, long steps and sends? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 (g34d) Is it clear when exit 2 and when exit 7 is given? [Clarity, contracts/refusal.md]
- [x] CHK005 (g34d) Is "content that the command did not write" decidable for each file of an audibility root? [Clarity, Spec §FR-007, data-model.md]

## Requirement Consistency

- [ ] CHK006 (opened again 2026-12-31: MG-5012 changed this row, its code and its test) Do the requirements for a repeated run agree between the three commands with fixed names? [Consistency, Spec §FR-006..FR-008]
- [ ] CHK007 (opened again 2026-12-31: MG-5012 changed this row, its code and its test) Is it justified that `audibility plan` has no `--overwrite` while the other two do? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK008 (g34d) Can each success criterion be decided from bytes, exit codes and messages? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 (g34d) Are the uses that must stay possible named (unrelated older file, `--append`, same result again)? [Coverage, Spec §FR-005, §FR-010]
- [x] CHK010 (g34d) Are the limits named, with what can still be lost (folders as inputs, an edited plan, a stopped program)? [Edge Case, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
