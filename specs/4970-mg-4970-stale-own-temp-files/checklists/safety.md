# Safety Checklist: MG-4970

**Purpose**: Review that clearing leftovers can never remove a person's file or a live save's file, before analyze.
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer (the build agent, at the lead's request) found the requirement written well enough.

- [x] CHK001 Is the removable name pattern exact (prefix, target name, digits, "-", digits, ".tmp"), with look-alikes named? [Clarity, Spec §FR-001, §Story 1 scenario 3]
- [x] CHK002 Is "not running" defined so that an unreadable process, a reused id and this program's own id are never removed? [Clarity, Spec §FR-002, Clarifications, §Assumptions, research R1, R3]
- [x] CHK003 Is it stated that only plain files are removed, never folders or links? [Completeness, Spec §FR-001, §FR-003]
- [x] CHK004 Is a failed removal stated as never failing or changing the save? [Completeness, Spec §FR-004, §Edge Cases]
- [x] CHK005 Is the scope limited to the target being saved (no start-up scan, no other targets)? [Clarity, Clarifications, research R2]
- [x] CHK006 Does each planted test name the plant that turns it red? [Measurability, Spec §FR-005]
- [x] CHK007 Is the cost bound stated and measurable (one listing per save, 10,000 entries measured)? [Measurability, Spec §SC-003, research R4]
- [x] CHK008 Is the system with no "gone" check covered (nothing removed)? [Edge Case, Spec §Assumptions]
