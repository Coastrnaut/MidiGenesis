# Requirements Review Checklist: Stale script instructions (RP-181)

**Purpose**: Requirements quality for the classification rule, history preservation, successor accuracy, protected
files and report completeness
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate; it does not mean the work is done.

## Classification rule

- [x] CHK001 Is "run-instruction" defined with observable markers (imperative, block type, usage text) rather than intent alone? [Clarity, Spec §Clarifications]
- [x] CHK002 Is "history" defined to cover records, inventories, plans, specs, logs and audit data? [Completeness, Spec §Clarifications]
- [x] CHK003 Is the mixed case (one line with both history and an instruction) given a rule? [Edge Case, Spec §Edge Cases]
- [x] CHK004 Are all five classes defined and mutually exclusive? [Clarity, Spec §FR-001]
- [x] CHK005 Is the "gone" class defined for lines that changed after the scan? [Edge Case, Spec §Edge Cases]

## History preservation

- [x] CHK006 Is the byte-identity requirement for history and protected lines stated measurably? [Measurability, Spec §FR-004, §SC-003]
- [x] CHK007 Is the reference revision for "unchanged" named, including how line shifts from inserted notes are handled? [Clarity, Gap]

## Successor accuracy

- [x] CHK008 Is "drop-in successor" defined so that two reviewers would decide the same way? [Clarity, Spec §FR-002]
- [x] CHK009 Are the allowed successor sources listed, with their precedence? [Completeness, Spec §FR-006]
- [x] CHK010 Is the note format for non-drop-in cases (date, successor or retirement, feature id) specified? [Clarity, Spec §FR-003]
- [x] CHK011 Is it consistent how often the old name and date appear (per line vs per file section)? [Consistency, Spec §FR-002, §Clarifications]
- [x] CHK012 Is the case of a successor that is only a CTest name covered? [Edge Case, Spec §Edge Cases]

## Protected files

- [x] CHK013 Is the protected set enumerated by path or file type, including research-tool code? [Completeness, Spec §FR-005]
- [x] CHK014 Are protected lines still required to be classified and counted? [Consistency, Spec §FR-001, §Clarifications]

## Report completeness

- [x] CHK015 Are the report's required sections and per-file columns specified? [Completeness, Spec §FR-007]
- [x] CHK016 Is the sum check (class counts equal the scan total) stated as a success criterion? [Measurability, Spec §SC-001]
- [x] CHK017 Is the non-run case of the governance/docs checks addressed? [Coverage, Spec §FR-008]

## Dependencies and assumptions

- [x] CHK018 Is the scan list's provenance and the out-of-scope engineering-owned part stated? [Assumption, Spec §Assumptions]
- [x] CHK019 Is the revision of main used for successor lookup stated? [Dependency, Gap]

## Notes

- Evaluated 2026-12-05: CHK007, CHK008, CHK010, CHK011 and CHK019 failed first and were fixed in spec FR-002, FR-003,
  FR-004, FR-006 and the second clarification; all 19 now met.
- Items are evaluated against spec.md, plan.md, research.md and contracts/decisions.md before /speckit-analyze.
