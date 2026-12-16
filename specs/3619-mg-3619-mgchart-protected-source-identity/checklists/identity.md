# Identity Requirements Quality Checklist: MG-3619

**Purpose**: Requirements quality for protected source identity (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

- [x] CHK001 Are all identity fields bound to a request listed? [Completeness, Spec FR-1]
- [x] CHK002 Is the time of the re-check (at write) and the outcome on mismatch defined? [Clarity, Spec FR-2]
- [x] CHK003 Is each mid-write mutation tied to its own refusal cause? [Measurability, Spec SC-1]
- [x] CHK004 Is the 8C same-count substitution addressed per event, not by count? [Clarity, Spec FR-4]
- [x] CHK005 Are adjacent-lane and out-of-occurrence protections stated? [Coverage, Spec FR-5, SC-2]
- [x] CHK006 Are separate receipts for comment-only and blank-line changes required with a measurable outcome? [Completeness, Spec FR-6, SC-3]
- [x] CHK007 Is the rule-8 relationship to MG-3605, including old-style requests and archival tests, consistent? [Consistency, Spec FR-7, SC-4]
- [x] CHK008 Are dependencies and the MG-1102 overlap check documented? [Dependencies, Spec Assumptions]
