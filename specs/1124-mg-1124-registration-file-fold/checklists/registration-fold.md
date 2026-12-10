# Registration Fold Requirements Checklist: MG-1124

**Purpose**: Requirements-quality review of the registration file fold (reviewer: lead at merge)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Are the 5 files named by full path? [Completeness, Spec §Context]
- [x] CHK002 Are all readers of the 5 files named, including tools that run git and tests that do not? [Completeness, Spec §Context]
- [x] CHK003 Are the registration files that must stay byte-unchanged named (experiment frozen.json, registry, deviation logs)? [Completeness, Spec §FR-005]
- [x] CHK004 Is a constraint stated that a locator row's commit must be reachable from the head being checked (not a commit on an unmerged branch)? [Gap]

## Requirement Clarity

- [x] CHK005 Is "unchanged" for a folded path defined exactly (absent at head, row blob equals base blob)? [Clarity, Spec §FR-002]
- [x] CHK006 Is the output wording of a folded path defined so it cannot be confused with "removed"? [Clarity, data-model]
- [x] CHK007 Is the fixture copy naming rule tied to the counting rule (why `.frozen`)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Is keeping `kRegistrationFixed` paths consistent with the owner's "dont touch the experiment registration"? [Consistency, Clarifications]
- [x] CHK009 Do freeze.py and `mg_evidence freeze` have the same resolution rule, so the parity test stays meaningful? [Consistency, research R3]
- [x] CHK010 Is the locator grammar the same as MG-1123's (one parser)? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [x] CHK011 Does every acceptance item name a test? [Measurability, Spec §Test map]
- [x] CHK012 Are the planted cases counted (1 pass, 2 fail)? [Measurability, Spec §SC-002]

## Scenario and Edge Coverage

- [x] CHK013 Is the shallow-checkout case covered (fail naming the row)? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is recovery for a failed wave stated? [Recovery, Gap]
- [x] CHK015 Is the holdout rule stated? [Coverage, Spec §Edge Cases]
- [x] CHK016 Are the comment and message mentions handled without an output change? [Coverage, Clarifications]

## Notes

- Reviewed 2026-12-10: 16/16 ticked after spec fixes (FR-009 row commit must be an ancestor of the head; FR-010 revert-based recovery; two edge cases added).
