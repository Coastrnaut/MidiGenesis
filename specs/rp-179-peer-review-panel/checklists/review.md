# Review-quality checklist: Peer-review panel pass (RP-179)

**Purpose**: Unit tests for the requirements of the peer-review pass (objection completeness, evidence standard,
budget safety, scope). **Created**: 2026-12-04. **Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer of this checklist judged the requirement-quality item met; it does not mean the
work is done.

## Requirement Completeness

- [x] CHK001 Are all six reviewer fields named, with the claims each covers? [Completeness, Spec Clarifications]
- [x] CHK002 Is the content of a reviewer report defined (summary, strengths, objections, questions, recommendation)? [Spec FR-001]
- [x] CHK003 Are the fields of an objection defined, including severity and prior-answer status? [Spec FR-002]
- [x] CHK004 Are the allowed answer types for an objection defined? [Spec US4, FR-007]
- [x] CHK005 Is the place where answers are recorded defined (claim file, objections table, strength register, manuscript 7.1)? [Spec FR-007, FR-009, Clarifications]
- [x] CHK006 Are output locations defined for reports, logs, verifier files and downloads? [Spec Clarifications]

## Requirement Clarity

- [x] CHK007 Is "claim strength" defined by a rubric with criteria per grade? [Clarity, Spec Clarifications A-D]
- [x] CHK008 Is "use the allowance wisely" quantified (pass cap, per-reviewer cap, floor, cheap-call order)? [Clarity, Spec FR-003, FR-004]
- [x] CHK009 Is "key sources" for the citation chase defined? [Clarity, Spec Clarifications]
- [x] CHK010 Is "independent" verification defined (a different agent from the reviewer)? [Clarity, Spec US3, FR-006]

## Requirement Consistency

- [x] CHK011 Do the coverage rule (two reviewers per claim) and the assignment list agree for all 20 claims? [Consistency, Spec FR-001 vs Clarifications]
- [x] CHK012 Are the budget numbers the same in spec, plan and contract (0.60 / 0.10 / 0.03)? [Consistency]
- [x] CHK013 Is the counting rule consistent with the paper's existing rule (only independently reviewed links count)? [Consistency, Spec FR-006]

## Acceptance Criteria Quality

- [x] CHK014 Can every success criterion be checked from files alone (counts, totals, grades, check exit codes)? [Measurability, Spec SC-001..006]
- [x] CHK015 Is there a check that no call happened below the floor and that every call is logged? [Measurability, Spec SC-002]

## Scenario and Edge Case Coverage

- [x] CHK016 Are preprints and position papers handled so they are not stated as established? [Edge Case, Spec Edge Cases]
- [x] CHK017 Is the paywall case covered with no bypass? [Edge Case, Spec Edge Cases, FR-005]
- [x] CHK018 Is the duplicate-objection case defined? [Edge Case, Spec Edge Cases]
- [x] CHK019 Is the budget reset during the pass covered? [Edge Case, Spec Edge Cases]
- [x] CHK020 Is an objection to pinned measured results handled without reruns? [Edge Case, Spec Edge Cases, FR-010]
- [x] CHK021 Is an objection already answered by earlier red teams handled? [Coverage, Spec US1 scenario 2]

## Non-Functional: privacy, honesty, rights

- [x] CHK022 Is it stated that the key is never logged, printed or put in a URL? [Security, Spec FR-003]
- [x] CHK023 Is the quote limit stated? [Rights, Spec FR-005]
- [x] CHK024 Does the spec require disclosing that the review panel was simulated? [Honesty, Spec Clarifications, FR-009]
- [x] CHK025 Are product changes, paid model calls and experiment reruns excluded? [Scope, Spec FR-010]

## Dependencies and Assumptions

- [x] CHK026 Are the measured prices and the reset time stated as assumptions? [Assumption, Spec Assumptions]
- [x] CHK027 Is the review round number (15) stated so it does not collide with earlier rounds? [Assumption, Spec Assumptions]
