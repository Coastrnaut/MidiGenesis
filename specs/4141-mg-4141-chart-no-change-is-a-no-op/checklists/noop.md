# No-op Edit Requirements Checklist: MG-4141

**Purpose**: Unit tests for the requirements of the no-op rule (receipt, checks on the written text, MCP parity, overlap
note, byte rule)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means a reader who did not write the spec judged the item met; it does not mean the
code is done. Lead ruling 2026-12-22: the author leaves every box open.

## Requirement Completeness

- [x] CHK001 Is "changes no note" defined precisely enough to decide every case (sorted comparison, which notes count, locked notes)? [Clarity, Spec §Clarifications] (2026-12-30, closeout/reads-g22-c.md: Clarifications: sorted start, duration, pitch and velocity; locked notes as before)
- [x] CHK002 Are all four entry routes (chart-write, chart-morph, MCP chart.write, MCP chart.morph) named as covered by the rule? [Completeness, Spec §FR-001] (2026-12-30, closeout/reads-g22-c.md: FR-001 names all four)
- [x] CHK003 Does the spec say which fields of the reply name the written bytes (source, source_sha256, receipt, trace)? [Completeness, Spec §FR-001, §FR-002, §FR-003] (2026-12-30, closeout/reads-g22-c.md: source and source_sha256 in FR-001, receipt in FR-002, after_sha256 of the trace in FR-003)
- [x] CHK004 Is it stated which checks still run on a no-op and which run on the parent's text instead? [Completeness, Spec §FR-003] (2026-12-30, closeout/reads-g22-c.md: third clarification and FR-003)
- [x] CHK005 Is the content and presence rule of `register_overlaps` defined (fields, when present, drum lanes)? [Completeness, Spec §FR-004] (2026-12-30, closeout/reads-g22-c.md: FR-004: fields, only with a new overlap, never on a no-op, drum lanes never compared)

## Requirement Clarity

- [x] CHK006 Is "a chart just under the size limit" given a measurable size range? [Clarity, Spec §US2] (2026-12-30, closeout/reads-g22-c.md: US2 scenario 1: 262000 to 262144 bytes)
- [x] CHK007 Is the wording of the command-line overlap note fixed (unchanged from MG-3752)? [Clarity, Spec §FR-004] (2026-12-30, closeout/reads-g22-c.md: FR-004 "unchanged in wording"; the contract holds the text)
- [x] CHK008 Is the "planted fault" of each P1 story named so a reader can tell the test would fail on today's code? [Measurability, Spec §US1-US3] (2026-12-30, closeout/reads-g22-c.md: US1.1, US2.1 and US3.1 to US3.3 each say what the old code did)

## Requirement Consistency

- [x] CHK009 Do the clarification on refusals of real edits and FR-003 agree (a real edit keeps chart.write.overlap, size and identity)? [Consistency, Spec §FR-003] (2026-12-30, closeout/reads-g22-c.md: the clarification, FR-003 and US2.2 agree)
- [x] CHK010 Is the exclusion of chart-replace and the no-LLM generator consistent between Clarifications, Edge Cases and FR-005? [Consistency] (2026-12-30, closeout/reads-g22-c.md: clarification 1, the last edge case and FR-005 say the same)
- [x] CHK011 Does the MCP schema rule (FR-006) agree with the new reply fields (`unchanged`, `register_overlaps`) and the stated assumption about open output schemas? [Consistency, Assumption] (2026-12-30, closeout/reads-g22-c.md: FR-006 and the first assumption)

## Scenario and Edge Case Coverage

- [x] CHK012 Are the no-op cases with and without a protection record both covered? [Coverage, Spec §US1] (2026-12-30, closeout/reads-g22-c.md: US1.1 with a protection record, US1.2 without)
- [x] CHK013 Is a parent that already has overlapping same-pitch notes covered for both a no-op and a real edit? [Coverage, Spec §US2.2] (2026-12-30, closeout/reads-g22-c.md: US2.2 has the no-op and the real edit)
- [x] CHK014 Are a drum-lane no-op and a drum-lane edit covered? [Coverage, Spec §US4.3] (2026-12-30, closeout/reads-g22-c.md: US4.4; the number moved)
- [x] CHK015 Are a section with no notes, a new chart, and stale, locked or changed-protection requests addressed? [Edge Case, Spec §Edge Cases] (2026-12-30, closeout/reads-g22-c.md: Edge Cases, points 1 to 3)
- [x] CHK016 Is the chart-morph approval flow (preview hash, approval, written file) specified for a no-op? [Coverage, Spec §US4.1] (2026-12-30, closeout/reads-g22-c.md: US4.1: preview, approval, the parent's hash and bytes)

## Acceptance Criteria Quality

- [x] CHK017 Can SC-001 be checked by file hashes alone, without listening or judgement? [Measurability, Spec §SC-001] (2026-12-30, closeout/reads-g22-c.md: met with the replacement of SC-001 from that report)
- [x] CHK018 Is the MCP parity of SC-002 stated as equal named fields for the same request? [Measurability, Spec §SC-002] (2026-12-30, closeout/reads-g22-c.md: SC-002: three named fields equal for the same request)
- [x] CHK019 Is the byte rule tied to a recorded reference and the revision it was made on? [Traceability, Spec §SC-003, §FR-005] (2026-12-30, closeout/reads-g22-c.md: FR-005 and SC-003 name the recording and fb5dd0b012)

## Dependencies and Assumptions

- [x] CHK020 Is the predecessor (MG-3752) and the behaviour it keeps stated? [Dependency, Spec §Input] (2026-12-30, closeout/reads-g22-c.md: Input names MG-3752; US1.2, FR-004 and the overlap clarification name what is kept)
- [x] CHK021 Is the way the near-limit chart is built (no new fixture) stated as an assumption? [Assumption] (2026-12-30, closeout/reads-g22-c.md: second assumption)

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
