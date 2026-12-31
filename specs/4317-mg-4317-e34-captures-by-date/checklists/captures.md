# Captures Checklist: The attack test compares with the newest captures and keeps the old ones

**Purpose**: Are the requirements for keeping, comparing and checking the captures complete, clear and measurable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader. `[x]` means that the requirement is well written, not that the code works.

- [x] CHK001 Is it stated for each check which capture it reads? [Completeness, Spec §FR-002, §FR-004, contract]
- [x] CHK002 Is "newest" defined so that two readers would choose the same folder, also for two captures of one day? [Clarity, research R3]
- [x] CHK003 Is it stated how much of an answer is compared, and what may differ in the command list? [Clarity, Spec §FR-005, §FR-006]
- [x] CHK004 Is the expected picture of the 240 rows given in numbers, per arm, with carrier and layer? [Measurability, Spec §FR-007, data-model]
- [x] CHK005 Is it explained why the outcome `null` is right here and `support` is right for the old captures? [Consistency, Spec §Clarifications]
- [x] CHK006 Is every change that must be refused listed, and the same in spec and contract? [Coverage, Spec §SC-003, contract]
- [x] CHK007 Are a missing folder, a wrong folder name and an unreadable file covered? [Coverage, Spec §Edge Cases]
- [x] CHK008 Is it stated what must not be changed? [Completeness, Spec §FR-001, §FR-010]
- [x] CHK009 Is it stated how a capture is renewed later, and what its commit must say? [Completeness, Spec §Edge Cases, contract]
- [ ] CHK010 Is it stated why no capture with track names shared is made, and what is tried instead, apart from E34? [Scope, Spec §Clarifications, §US4, research R5, R6]
- [x] CHK011 Is it stated where and when the test runs? [Dependency, Spec §FR-012, §Assumptions]
- [ ] CHK012 Are the short names given in numbers (length, goals, wordings, twins), with what makes the check red and both planted faults? [Measurability, Spec §FR-011, §FR-013, §SC-005, contract]
- [ ] CHK013 Is it stated what the note on the E34 page must say and what stays unchanged there? [Clarity, Spec §FR-010, §FR-014]

## Notes

- Ticked only from a reader's written report, named with its sha256 (TICK-RULE).
- Source of the ticks: closeout/reads-4317.md, sha256 f9f2e275a6d79b99ead6c9a99cb4768c0c9a71b285bb28b2f7912ffd9f3b3bb2: CHK010 third read at e5a35ae78f, CHK011 fifth read at 7945c8378b, the others
  second read at bec18147dc. CHK010 was rewritten, and CHK012 and CHK013 added, on 2026-12-31 (ruling 451): they wait for a new read.
