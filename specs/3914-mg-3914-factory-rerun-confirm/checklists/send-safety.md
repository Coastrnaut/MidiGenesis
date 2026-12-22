# Send Safety Checklist: Factory rerun confirm (MG-3914)

**Purpose**: Requirements-quality review of the rerun question and liveness display
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion.

- [ ] CHK001 - Is "uncertain cell" defined in words a person understands (a send started, no outcome)? [Clarity, Spec §US1]
- [ ] CHK002 - Is the question's exact text, title and default answer given? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the outcomes of yes and of cancel stated as counts of sends (exactly 1, 0)? [Measurability, Spec §FR-003]
- [ ] CHK004 - Is it stated which states skip the question (held, failed, refused)? [Consistency, Spec §FR-004]
- [ ] CHK005 - Is the liveness rule tied to an existing definition rather than a new one? [Dependency, Spec §Assumptions]
- [ ] CHK006 - Is the live cell's display (state, advice, Rerun off) specified for both the page and the ask view? [Coverage, Spec §FR-005]
- [ ] CHK007 - Is a direct call to rerun a live cell covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is it stated that the command line is unchanged? [Scope, Spec §Assumptions]
