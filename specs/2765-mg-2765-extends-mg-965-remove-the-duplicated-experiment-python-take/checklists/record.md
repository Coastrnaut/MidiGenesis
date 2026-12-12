# Record and Test Design Checklist: MG-2765

**Purpose**: requirements quality of the wording note and its check
**Created**: 2026-12-12
**Ownership**: `[x]` means the reviewer judged the requirement-quality item met (lead brief: agent evaluates before analyze).

## Requirement Completeness

- [x] CHK001 Are all four facts the note must state named exactly? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Are both places the note must live (feature folder, MG-965 ledger notes) specified? [Spec §FR-001, §FR-002]
- [x] CHK003 Is the statement that no FR/SC id of MG-965 changes required in the note? [Spec §FR-001]

## Requirement Clarity

- [x] CHK004 Is "fact present" defined without pattern syntax (fixed phrases, one note line)? [Clarity, Clarifications]
- [x] CHK005 Is the MG-965 ledger text that is read (the record's `notes`) identified unambiguously? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK006 Do the facts in the spec agree with the cited commit and dates (fa57165b3, amendment 003, MG-769 pass)? [Consistency, research.md]
- [x] CHK007 Is the rule "MG-965's gated folder is never edited" consistent across spec, plan and structure? [Consistency, Spec §Edge Cases, Plan]

## Acceptance Criteria Quality

- [x] CHK008 Are the planted inputs counted (1 reverted ledger + 4 omissions = 5) so the pass is measurable? [Measurability, Spec §SC-002]
- [x] CHK009 Is the failure output required to name the missing fact and its source? [Spec §FR-004, contracts]

## Scenario and Edge Coverage

- [x] CHK010 Is the scope boundary for later studio.py regenerations (after MG-769) stated? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Are offline/no-spend constraints of the source's privacy/provider tag stated? [Assumption, Spec §Assumptions]

## Notes

- All 11 items evaluated against spec.md, plan.md and contracts/ on 2026-12-12.
