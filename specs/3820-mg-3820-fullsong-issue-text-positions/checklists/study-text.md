# Study Text Checklist: Full-song validation feedback names the musical position of each issue

**Purpose**: Requirement quality for text parity, counting, no guessing, pooling and privacy
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

A tick means the reviewer finds the requirement text good enough. It does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is every place that sends issue text named, and the repair turn excluded? [Completeness, Spec FR-001, FR-012]
- [x] CHK002 Is the exact form of the position given? [Completeness, Spec FR-002]
- [x] CHK003 Are all issues without a position covered? [Coverage, Spec FR-004, US2]
- [x] CHK004 Is each fault the ledger wants planted named with its test? [Traceability, Spec SC-004]

## Requirement Clarity

- [x] CHK005 Is the base of each count stated, and stated to the model? [Clarity, Spec FR-003]
- [x] CHK006 Is "byte-equal" tied to the text as sent, after the privacy layer? [Clarity, Spec FR-006]
- [x] CHK007 Is the source of each part (draft or song) fixed? [Clarity, Spec FR-004]
- [x] CHK008 Is the order of sort, cut and position fixed? [Clarity, Spec FR-007]

## Requirement Consistency

- [x] CHK009 Is the exception to MG-1144 FR-011 stated with its limits? [Consistency, Spec FR-010]
- [x] CHK010 Is the extension of MG-1144 FR-013 stated, with model text still excluded? [Consistency, Spec FR-011]
- [x] CHK011 Does MG-1144 keep its own format and hash? [Consistency, Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK012 Are bad starts, bars outside a section, unknown tracks and findings covered? [Edge Case, Spec Edge Cases]
- [x] CHK013 Is a pinned run with the old text covered? [Coverage, Spec FR-009, US3]
- [x] CHK014 Is a run with the check tool but no study option covered? [Coverage, Spec FR-008]
- [x] CHK015 Is a resume with other text covered? [Coverage, Spec FR-008]

## Dependencies and Limits

- [x] CHK016 Are advice and hints at the right note excluded? [Scope, Spec FR-005]
- [x] CHK017 Is the source of the frozen hash stated? [Assumption, Assumptions]
- [x] CHK018 Are the three split-off ids named as out of scope? [Scope, Assumptions]

## Notes

- Reviewed 2026-12-21 against spec.md, plan.md and the contract: 18 of 18 met.
