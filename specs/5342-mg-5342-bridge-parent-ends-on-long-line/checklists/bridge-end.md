# Bridge End Requirements Checklist: The bridge's parent ends the bridge after refusing an over-long line

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [ ] CHK001 Is the bound given as a number, with the case exactly at it? [Clarity, Spec §Clarifications, §US1 scenario 3]
- [ ] CHK002 Is the time until the end given as a number? [Clarity, Spec §FR-002]
- [ ] CHK003 Are both ways of arriving (whole, in pieces) covered? [Coverage, Spec §FR-001]
- [ ] CHK004 Is it stated what happens to lines before and after the long one? [Completeness, Spec §Clarifications]
- [ ] CHK005 Does the rule agree with FR-007 of MG-1210? [Consistency, Spec §Background]
