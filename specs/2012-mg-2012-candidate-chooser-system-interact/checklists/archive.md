# Requirements Quality Checklist: diverse archive

**Purpose**: review before tasks
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement well written.

- [x] CHK001 Are the similarity measure and threshold named with a default? [Spec §Clarifications, §FR-001]
- [x] CHK002 Is the order of choosing defined? [Spec §FR-002]
- [x] CHK003 Is every reason for leaving a candidate out named? [Spec §FR-003]
- [x] CHK004 Is "opens as draft" defined so it can be checked? [Spec §Clarifications, §FR-004]
- [x] CHK005 Is "writes nothing" stated? [Spec §FR-005]
- [x] CHK006 Are empty lists, missing fingerprints, bad thresholds and unknown records covered? [Spec §Edge Cases]
- [x] CHK007 Is the planted fault named? [Spec §SC-003]
- [x] CHK008 Is the size limit of the input list quantified with a time target? [Clarity, Spec §SC-004]
- [x] CHK009 Is it stated that the same input and threshold give the same archive? [Consistency, Spec §US1/AC3]
- [x] CHK010 Is the case "a candidate without notes" defined so the test can check it? [Edge Case, Spec §Edge Cases]
