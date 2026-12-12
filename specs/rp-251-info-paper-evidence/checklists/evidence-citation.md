# Evidence Citation Checklist: RP-251 children RP-495..RP-500

**Purpose**: Unit tests for the requirements of the six child analyses (are the citation requirements complete, clear and checkable?)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the analysis is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Does the spec name all six children and give each its acceptance line? [Completeness, Spec §Scope update]
- [ ] CHK002 - Does the spec state where each measured result is to be read (experiment record, node, manuscript, review)? [Completeness, Spec §Scope update]
- [ ] CHK003 - Is a proposed ledger status required for each child, with who records it? [Completeness, Spec §FR-001]
- [ ] CHK004 - Is the fate of the 40 parent rows outside the six children stated? [Completeness, Spec §Scope update]

## Requirement Clarity

- [ ] CHK005 - Is "cited" defined so that a reader can decide pass or fail without judgement calls? [Clarity, Spec §Scope update]
- [ ] CHK006 - Is it clear which revision is read for paper text and which for code? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the outcomes row_key format defined for child findings? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 - Are SC-001, FR-001 and User Story 1 consistent on six outcomes rather than 46? [Consistency, Spec §FR-001, §SC-001]
- [ ] CHK009 - Is the outcome vocabulary (closed, proposed, reopened, owner) the same in spec, plan and contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Can each child acceptance line be checked against a named numeric value and denominator? [Measurability, Spec §Scope update]
- [ ] CHK011 - Is the rules-file size and rule-count limit measurable? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Does the spec say what happens when a child's own summary text misstates a recorded number (the child, not the paper, is wrong)? [Edge Case, Gap]
- [ ] CHK013 - Does the spec say what happens when a raw result file is not on disk? [Edge Case, Spec §Assumptions]
- [ ] CHK014 - Is a paper-wording gap distinguished from an engineering ask? [Coverage, Plan §Method 4]

## Dependencies and Assumptions

- [ ] CHK015 - Are the hard rules (holdout, no builds, no paid calls, no ledger edits, own branch push only) stated? [Assumption, Spec §FR-009]
