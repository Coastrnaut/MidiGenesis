# Login Identity Checklist: One login, one usage record

**Purpose**: Check the quality of the money-guard requirements (which spellings are one login, earlier names, different folders kept apart)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: for an outside judge. `[x]` means that the judge found the requirement well written, not that it is built.

## Requirement Completeness

- [ ] CHK001 Are all kinds of spelling named that count as one login, on each platform? [Completeness, Spec §US1, §Edge Cases]
- [ ] CHK002 Is every thing that belongs to a login (record, notes, used mark, log) named? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the earlier names that are looked for listed so that a reader can tell which are not? [Completeness, Spec §FR-003, §Edge Cases]

## Requirement Clarity and Consistency

- [ ] CHK004 Is "the real settings folder" defined for a folder that does not exist yet? [Clarity, Spec §Edge Cases]
- [ ] CHK005 Do the takeover rules agree with MG-4858, without a second rule beside it? [Consistency, Spec §FR-003]
- [ ] CHK006 Is it stated why two logins must never be joined, and where the spec keeps them apart when in doubt? [Clarity, Spec §FR-002, §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK007 Is a stop that a person cleared under one spelling covered for the others? [Coverage, Spec §US1, §US2]
- [ ] CHK008 Is it specified what a lost record under an earlier name means for the next send? [Coverage, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be measured by a count of started sends or of records? [Measurability, Spec §SC-001 to §SC-003]

## Notes

- `/speckit-implement` reads these boxes and does not change them.
