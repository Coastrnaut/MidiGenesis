# Register Correction Checklist: Six records of the engineering source register are corrected

**Purpose**: Unit tests for the requirements of the MG-3535 data correction
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Does the spec name exactly one field to correct for each of the six records? [Completeness, Spec §FR-001..FR-006]
- [x] CHK002 Is the source of each current fact named (packaging.md section 4, MG-856 port, specs/407, RP-692)? [Completeness, research.md]
- [x] CHK003 Is the Markdown view required to carry the same corrected text? [Completeness, Spec §FR-007]
- [x] CHK004 Is the form of the correction note (id, date, reason) defined? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [x] CHK005 Is "open" versus "decided" stated with the decision's date and wording for OD-1, OD-2 and OD-5? [Clarity, Spec §FR-001..FR-003]
- [x] CHK006 Is it clear that the S453 correction states that no automated test exists rather than inventing one? [Clarity, Spec §FR-005]
- [x] CHK007 Is the S431 limit worded as unstudied, without claiming a sensitivity result? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 Do the corrected texts agree with the packaging document's OD-1, OD-2 and OD-5 wording? [Consistency, research.md]
- [x] CHK009 Is the decision to keep each record's category consistent with RP-692's category list? [Consistency, research.md Decisions]
- [x] CHK010 Do the spec's edge cases and the clarification agree that S429 is out of scope? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Are the register checks named with the counts that must hold (652 sources, 165/165, 0 errors)? [Measurability, Spec §SC-003]
- [x] CHK012 Is the AC-2 proof (field-by-field comparison with the parent revision, where recorded) defined? [Measurability, Spec §Clarifications, quickstart.md]

## Scenario and Edge Case Coverage

- [x] CHK013 Is the rule that no new owner decision is made stated? [Coverage, Spec §Edge Cases, Assumptions]
- [x] CHK014 Are feature-map lines and the register header covered by the no-change rule? [Coverage, Spec §FR-008]

## Notes

- Reviewed 2026-12-18 against spec.md, plan.md and research.md before tasks: 14/14 met. CHK005 led to FR-002 stating
  that packaging.md gives no date for OD-1.
