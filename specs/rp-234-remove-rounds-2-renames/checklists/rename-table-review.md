# Rename Table Review Checklist: RP-234

**Purpose**: Requirements-quality review of the RP-234 spec and rename table
**Created**: 2026-12-10

Ownership: `[x]` means the reviewer found the requirement well written, not that the work is done. Reviewed by the
feature agent before implement (CLAUDE.md lesson 2026-12-03); each tick names where it is met.

## Requirement Completeness

- [x] CHK001 Does the table cover all 48 RP-233 live paths, with folder groups only where every file shares one decision? [Completeness, Spec FR-001, Plan table] Met: 26 + 19 + 1 + 1 + 1.
- [x] CHK002 Does every row name its decision, purpose name (or the name it would have) and readers by kind? [Completeness, Spec FR-002] Met.
- [x] CHK003 Is the B26 change for the same gated change stated? [Completeness, Spec FR-006, Plan "What B26 must change"] Met.

## Requirement Clarity

- [x] CHK004 Are the reader kinds defined by folder so a reader can classify without judgement? [Clarity, Spec Terms, Plan Technical Context] Met.
- [x] CHK005 Is the reader search one documented plain command that excludes the holdout? [Clarity, Spec FR-004] Met.
- [x] CHK006 Is "dangling reader" defined, and is the open choice about dated readers stated with a default? [Clarity, Spec Clarifications] Met: routes (a)/(b), default (b).

## Requirement Consistency

- [x] CHK007 Is SC-002 (no rename row with a gated-spec reader) consistent with the table? [Consistency, Spec SC-002] Met: the one rename row has 0 gated-spec readers.
- [x] CHK008 Is the handling of round7/ and round8/ consistent with the RP-233 allow-list (dated-record folders)? [Consistency, Spec Clarifications] Met: routed to RP-237.

## Scenario and Edge Case Coverage

- [x] CHK009 Are manifest-bound folders, generator tools and done-feature ledgers covered? [Edge Case, Spec Edge Cases, research.md D1-D3] Met.

## Dependencies and Assumptions

- [x] CHK010 Are B26, MG-1053/1006 and RP-237 named as dependencies or routes? [Dependency, Spec Input, Plan] Met.

## Notes

- 10 of 10 items met; no spec change needed.
