# Money Checklist: A reported cost stands in the batch record

**Created**: 2027-01-01 | **Feature**: [spec.md](../spec.md). The boxes belong to an independent reader.

- [ ] CHK001 Are a missing cost, a reported 0 and an unusable number told apart? [Clarity, FR-002]
- [ ] CHK002 Is it said that the billed amount stays without a value and that no limit reads the new figure? [Coverage, FR-003]
- [ ] CHK003 Is the effect on older records and on a cost below 0 named? [Coverage, FR-004, Assumptions]
- [ ] CHK004 Is the one case named in which the two places may differ, with its reason? [Consistency, Clarifications, Edge Cases]
- [ ] CHK005 Is an answer that was found again after a crash dealt with? [Coverage, Clarifications]
- [ ] CHK006 Is "billed" told apart from "reported", for Claude Code and for the practice service? [Clarity, FR-003, US1 scenario 4, Edge Cases]
- [ ] CHK007 Is it required that the handbook names the place of the older figure, and is the owner's yes for the sentence named? [Completeness, FR-006, plan Project Structure]
- [ ] CHK008 Can "the same content" be measured for each kind of cost? [Measurability, SC-001]
- [ ] CHK009 Is the changed effect on the limits (a cost below 0) judged as the careful side, with a reason? [Assumption]

## Notes

- A tick means that the reader finds the requirement well written. It doesn't mean that the code is done.
- `/speckit-implement` reads these boxes and doesn't change them.
