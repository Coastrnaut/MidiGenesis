# Custody Checklist: MG-3448

**Purpose**: Requirements-quality review of the exclusion rule, the refusals and the empty-result wording
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the requirement-quality criterion is met in spec, plan and contracts; it does not mean the
work is done. Evaluated on 2026-12-12 at the lead's request.

## Requirement quality

- [x] CHK001 - Are all names that count as a holdout folder or file listed exactly, with the letter-case rule? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK002 - Is it clear that any name containing the word is left out, and are the public exceptions listed by exact path? [Clarity, Spec §Clarifications, §FR-002]
- [x] CHK003 - Do the four locations of ledger criterion AC-1 each fall under one written rule? [Traceability, Spec §US1 scenario 2]
- [x] CHK004 - Is it stated that the exclusion has no off switch? [Completeness, Spec §FR-004]
- [x] CHK005 - Are refusals defined for a start folder and for a root folder inside an excluded location? [Coverage, Spec §FR-005]
- [x] CHK006 - Is "nothing searched" told apart from "no match" by text and by exit code (2 and 1)? [Clarity, Spec §US2, §FR-009]
- [x] CHK007 - Is the proof that nothing was touched defined in an observable way? [Measurability, Spec §FR-010]
- [x] CHK008 - Are links, binary files and unreadable files addressed? [Coverage, Spec §Edge Cases]
- [x] CHK009 - Is it stated that the tests use planted trees only and never a real holdout path? [Constraint, Spec §FR-010]
- [x] CHK010 - Is the searched set (tracked files only, from git) stated for every mode? [Clarity, Spec §FR-001]
- [x] CHK011 - Are key files left out even when tracked, with a test against `.gitignore`? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK012 - Must the answer say what was not searched? [Completeness, Spec §FR-008]

## Notes

- Evaluated again on 2026-12-12 after the code review (CHK002, CHK006, CHK010-CHK012).
- Fixed while evaluating: a root folder given by hand inside a holdout location was not covered (FR-005, contract); the
  speed criterion had no file count or machine (SC-003).
- `/speckit-implement` reads checklist state but does not modify markers.
