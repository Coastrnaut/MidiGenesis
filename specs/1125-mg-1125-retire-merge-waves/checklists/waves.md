# Retire and Merge Waves Requirements Checklist: MG-1125

**Purpose**: Requirements-quality review of the retire and merge waves (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are the retire rows broken down by rule and owner (R19 274, R21 1, R22 10, R23 4, R27 60)? [Completeness, Spec §Context]
- [ ] CHK002 Are the merge targets for all 39 rows named? [Completeness, Spec §Context]
- [ ] CHK003 Are `steer.md` and `inventory-review.md` covered with their preconditions? [Completeness, Spec §FR-008]
- [ ] CHK004 Is the timing of CLAUDE.md merges stated in line with the daily amendment window rule? [Gap]

## Requirement Clarity

- [ ] CHK005 Is the wave list format defined field by field? [Clarity, data-model]
- [ ] CHK006 Is the maximum wave size quantified? [Clarity, Clarifications]
- [ ] CHK007 Is "merge verified" defined (target heading check plus reviewer sign-off)? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 Is "delete, not archive" consistent between FR-005 and the plan? [Consistency]
- [ ] CHK009 Do the excluded categories (protected, registration, pinned) agree with MG-1123 and MG-1124? [Consistency, Spec §Edge Cases]
- [ ] CHK010 Is the location of wave records consistent with never editing a gated spec folder? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 Does every acceptance item map to a named test? [Measurability, Spec §Test map]
- [ ] CHK012 Are the planted self-test cases enumerated? [Measurability, plan]

## Scenario and Edge Coverage

- [ ] CHK013 Is the case of a row with a live reader covered? [Edge Case]
- [ ] CHK014 Is the research-confirmation path covered for research rows? [Coverage, Spec §FR-007]
- [ ] CHK015 Is recovery for a failed wave stated? [Recovery, Spec §FR-011]
- [ ] CHK016 Is the holdout rule stated? [Coverage, Spec §FR-012]

## Notes

- Items are reviewed against spec.md, plan.md and data-model.md before `/speckit-analyze`.
