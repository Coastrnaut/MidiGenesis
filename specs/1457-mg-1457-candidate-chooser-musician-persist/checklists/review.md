# Requirements Review Checklist: MG-1457 Keep valid work when a later step fails

**Purpose**: Unit tests for the requirements of the stage-failure salvage and the proposed splits
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are both modes (salvage on, salvage off) specified with their outcomes? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK002 Is the plan-stage failure case specified? [Completeness, Spec §FR-004]
- [ ] CHK003 Are the contents of the failure report (stage, code, message, kept drafts) listed? [Completeness, Spec §FR-001] (opened on 2026-12-31: FR-001 now also names the unfinished draft of the failed stage)

## Requirement Clarity

- [x] CHK004 Is "the arrangement step" defined in terms of the compose's stages? [Clarity, Spec §Clarifications]
- [ ] CHK005 Is "stage failure" distinguished from window-level outcomes? [Clarity, Spec §Clarifications] (opened on 2026-12-31: the parts written before the failure in the same stage are newer than the tick)

## Requirement Consistency

- [ ] CHK006 Are the budget-refusal edge case and the stage-failure definition consistent? [Consistency, Spec §Edge Cases, §Clarifications] (opened on 2026-12-31: FR-006 and the clarifications of 2026-12-31 are newer than the tick)
- [x] CHK007 Is the JSON-unchanged rule consistent with FR-003? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK008 Are the outcomes countable (all kept drafts named, SMF exported, same error when off)? [Measurability, Spec §SC-001..003] (opened on 2026-12-31: SC-004 is newer than the tick)

## Scope and Splits

- [ ] CHK009 Are the three studio-window acceptance tests assigned to named splits with their core dependencies? [Scope, Spec §Scope of this feature] (opened on 2026-12-31: the scope now assigns the three tests to open parts of this feature, not to splits, and that text is newer than the tick)

## Non-Functional and Safety

- [x] CHK010 Is it stated that no provider is called and nothing is resent? [Safety, Spec §FR-005]
- [x] CHK011 Is it stated that kept drafts are not rewritten and main is unchanged? [Integrity, Spec §FR-002]

## Notes

- Review fix: the budget-refusal edge case contradicted the stage-failure clarification; it now states a budget-refused window is not a stage failure.
- `/speckit-implement` reads checklist state but does not modify markers.
