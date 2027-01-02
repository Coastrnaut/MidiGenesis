# Money Checklist: A call that was never sent costs nothing in the audit export

**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

- [ ] CHK001 Is it defined what proves that a call was never sent? [Clarity, Clarifications]
- [ ] CHK002 Does every doubtful case stay unknown? [Coverage, FR-002]
- [ ] CHK003 Do exports without such a call keep their bytes? [Consistency, FR-003]
- [ ] CHK004 Is it said which figures of one export have to agree about such a call? [Consistency, FR-005, SC-003]
- [ ] CHK005 Is the amount that a person set aside for a refused call dealt with? [Coverage, Clarifications, US2 scenario 2]
- [ ] CHK006 Are practice, replayed and offline calls that failed told apart from calls that were never sent? [Edge Case, FR-001]
- [ ] CHK007 Is the wording that explains the 0 to the person required, and is the owner's yes for it named? [Completeness, FR-006, plan Design]
- [ ] CHK008 Can "the cost of a group is known" be measured with a figure? [Measurability, SC-002]
- [ ] CHK009 Is it stated that older audit files are read by the same rule? [Assumption]

## Notes

- `[x]` means that the reader finds the requirement well written. It doesn't mean that the code is done: FR-005 and FR-006 aren't.
- `/speckit-implement` reads these boxes and doesn't change them.
