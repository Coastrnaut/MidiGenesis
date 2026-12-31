# Promotion Safety Checklist: A rejected proposal stays rejected at every door

**Purpose**: Check the quality of the requirements for rejection records, the doors of promotion and the withdrawal
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to its reviewer. `[x]` means that the reviewer finds the requirement well written; it does not
mean that the work is done.

**"g34d" beside a tick**: independent reader, yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 2 (kept as reads-g34d-block2.md, sha256 577f85c8a9), read at cd0451833d. Ticked by hand from that report on 2026-12-30.

## Requirement Completeness

- [x] CHK001 (g34d) Are all doors through which a version can get into the song named? [Completeness, Spec §US1]
- [x] CHK002 (g34d) Are all ways of rejecting a version named, with older programs? [Completeness, Spec §FR-002]
- [x] CHK003 (g34d) Is it specified what a refusal may store in the song? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 (g34d) Is it clear which decision counts when a version has several? [Clarity, Spec §FR-002]
- [x] CHK005 (g34d) Is "promotion" set apart from an ordinary merge? [Clarity, Spec §Assumptions]
- [x] CHK006 (g34d) Are the refusal's code and message given word for word? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK007 (g34d) Do the rules for the list, the window's list and the promotion check agree on the newest decision? [Consistency, Spec §FR-004, §FR-005]
- [x] CHK008 (g34d) Is "accepted stays accepted" consistent with withdrawing a rejection? [Consistency, Spec §FR-004, §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK009 (g34d) Is a damaged rejection record covered for both the check and the lists? [Edge Case, Spec §Edge Cases]
- [x] CHK010 (g34d) Is a crash between the two records covered? [Recovery, Spec §Edge Cases]
- [x] CHK011 (g34d) Is a dry run covered? [Coverage, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 (g34d) Can the count of refused combinations be measured? [Measurability, Spec §SC-001]

## Dependencies & Assumptions

- [x] CHK013 (g34d) Is the missing command for withdrawing a rejection written down? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads this list and does not change its marks.
