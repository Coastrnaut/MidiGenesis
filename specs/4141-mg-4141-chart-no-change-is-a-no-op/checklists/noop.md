# No-op Edit Requirements Checklist: MG-4141

**Purpose**: Unit tests for the requirements of the no-op rule (receipt, checks on the written text, MCP parity, overlap
note, byte rule)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means a reader who did not write the spec judged the item met; it does not mean the
code is done. Lead ruling 2026-12-22: the author leaves every box open.

## Requirement Completeness

- [ ] CHK001 Is "changes no note" defined precisely enough to decide every case (sorted comparison, which notes count, locked notes)? [Clarity, Spec §Clarifications]
- [ ] CHK002 Are all four entry routes (chart-write, chart-morph, MCP chart.write, MCP chart.morph) named as covered by the rule? [Completeness, Spec §FR-001]
- [ ] CHK003 Does the spec say which fields of the reply name the written bytes (source, source_sha256, receipt, trace)? [Completeness, Spec §FR-001, §FR-002, §FR-003]
- [ ] CHK004 Is it stated which checks still run on a no-op and which run on the parent's text instead? [Completeness, Spec §FR-003]
- [ ] CHK005 Is the content and presence rule of `register_overlaps` defined (fields, when present, drum lanes)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 Is "a chart just under the size limit" given a measurable size range? [Clarity, Spec §US2]
- [ ] CHK007 Is the wording of the command-line overlap note fixed (unchanged from MG-3752)? [Clarity, Spec §FR-004]
- [ ] CHK008 Is the "planted fault" of each P1 story named so a reader can tell the test would fail on today's code? [Measurability, Spec §US1-US3]

## Requirement Consistency

- [ ] CHK009 Do the clarification on refusals of real edits and FR-003 agree (a real edit keeps chart.write.overlap, size and identity)? [Consistency, Spec §FR-003]
- [ ] CHK010 Is the exclusion of chart-replace and the no-LLM generator consistent between Clarifications, Edge Cases and FR-005? [Consistency]
- [ ] CHK011 Does the MCP schema rule (FR-006) agree with the new reply fields (`unchanged`, `register_overlaps`) and the stated assumption about open output schemas? [Consistency, Assumption]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the no-op cases with and without a protection record both covered? [Coverage, Spec §US1]
- [ ] CHK013 Is a parent that already has overlapping same-pitch notes covered for both a no-op and a real edit? [Coverage, Spec §US2.2]
- [ ] CHK014 Are a drum-lane no-op and a drum-lane edit covered? [Coverage, Spec §US4.3]
- [ ] CHK015 Are a section with no notes, a new chart, and stale, locked or changed-protection requests addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is the chart-morph approval flow (preview hash, approval, written file) specified for a no-op? [Coverage, Spec §US4.1]

## Acceptance Criteria Quality

- [ ] CHK017 Can SC-001 be checked by file hashes alone, without listening or judgement? [Measurability, Spec §SC-001]
- [ ] CHK018 Is the MCP parity of SC-002 stated as equal named fields for the same request? [Measurability, Spec §SC-002]
- [ ] CHK019 Is the byte rule tied to a recorded reference and the revision it was made on? [Traceability, Spec §SC-003, §FR-005]

## Dependencies and Assumptions

- [ ] CHK020 Is the predecessor (MG-3752) and the behaviour it keeps stated? [Dependency, Spec §Input]
- [ ] CHK021 Is the way the near-limit chart is built (no new fixture) stated as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
