# Migration Requirements Quality Checklist: MG-3618

**Purpose**: Requirements quality for the F11 migration (reviewer evaluation requested in the lead brief)
**Created**: 2026-12-16
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

- [x] CHK001 Are all 17 modules named? [Completeness, Spec FR-2]
- [x] CHK002 Is equivalence defined by exit status, JSON, paths and failures against F03? [Clarity, Spec SC-1]
- [x] CHK003 Is the Python location rule stated so that the check passes without loosening? [Consistency, Spec FR-3, SC-2]
- [x] CHK004 Is the operator-facing compatibility (packaged entry-point names) stated? [Completeness, Spec FR-4]
- [x] CHK005 Is rollback defined per extraction with a measurable outcome? [Measurability, Spec FR-6, SC-3]
- [x] CHK006 Are historical failures kept apart from current behaviour? [Clarity, Spec FR-5]
- [x] CHK007 Is the installed-by-default question for the four operator utilities addressed? [Edge case, Spec FR-7]
- [x] CHK008 Is the no-DAW portable path preserved? [Coverage, Spec SC-4]
- [x] CHK009 Are the dependencies on MG-3617, MG-3610 and MG-1084 and the decision 109 basis documented? [Dependencies, Spec Assumptions]
