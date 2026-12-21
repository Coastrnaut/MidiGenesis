# Requirements Quality Checklist: matched-budget arms (MG-1275)

**Purpose**: Unit tests for the requirements: partition, tools, limits, agents, offline
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement quality criterion met; it does not mean the code is done.

- [ ] CHK001 Are partition, per-part tools and the five limits all named as equal between arms? [Completeness, Spec §FR-002]
- [ ] CHK002 Is the agent count of each arm defined? [Clarity, Spec §FR-003]
- [ ] CHK003 Is "offline" defined in checkable terms? [Clarity, Spec §FR-004]
- [ ] CHK004 Does every planted mismatch have its own code? [Measurability, Spec §FR-005, §SC-002]
- [ ] CHK005 Are limit ranges defined? [Clarity, Clarifications]
- [ ] CHK006 Are a one-role partition, a role without tools and a repeated role covered? [Coverage, Spec §Edge Cases]
- [ ] CHK007 Is the no-paid-run rule stated? [Privacy, Spec §Assumptions]
- [ ] CHK008 Is RP-331 A (identical tool lists and limits, one agent) traceable to requirements? [Traceability, Spec §Input]

## Notes

- `/speckit-implement` reads this file; it does not change the markers.
