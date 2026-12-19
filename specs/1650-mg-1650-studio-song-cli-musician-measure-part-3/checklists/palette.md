# Palette Wording Checklist: synonyms and selection target

**Purpose**: review the requirement wording for the synonym list, ranking, the selection target line and accessibility
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement wording to meet the item; it does not mean the code is done.

## Requirement Clarity

- [x] CHK001 Is every new synonym listed with the command it points at? [Clarity, Spec §Clarifications, contracts/palette-target.md]
- [x] CHK002 Is "names the exact target" defined field by field (label, menu path, keys, target, reason)? [Clarity, Spec §FR-005]
- [x] CHK003 Is the wording for an entry without keys stated ("no keys")? [Clarity, Spec §Edge Cases]
- [x] CHK004 Are the moves that change the selection listed (arrows, Page keys, Home/End, a new query)? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK005 Does the ranking rule (label before alias) agree with SC-003 (no existing query changes)? [Consistency, Spec §Clarifications, §SC-003]
- [x] CHK006 Do FR-002 and the alias rule of the existing palette agree (lower case, known ids)? [Consistency, Spec §FR-002]
- [x] CHK007 Does the no-result edge case agree with FR-005 (no target named)? [Consistency, Spec §Edge Cases]

## Coverage

- [x] CHK008 Are both shells covered by the independent test? [Coverage, Spec §US1]
- [x] CHK009 Is the unavailable selection covered? [Exception Flow, Spec §US1 scenario 3]
- [x] CHK010 Is the screen-reader view of the status line stated? [Accessibility, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Is "first three results" a countable threshold for every synonym? [Measurability, Spec §FR-003, §SC-001]
- [x] CHK012 Does the test name match the ledger (`backlog.cap_0234.ac03_palette_music_term_synonyms`)? [Traceability, Spec §Input]

## Scope

- [x] CHK013 Are the carried rows MG-1654 and MG-1656 stated as out of scope? [Scope, Spec §Assumptions]
- [x] CHK014 Is "nothing stored, no network" kept? [Non-functional, Spec §FR-006]

## Notes

- Review 2026-12-18: all items met by the spec as written after clarification.
