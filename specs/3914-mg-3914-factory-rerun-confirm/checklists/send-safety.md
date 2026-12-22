# Send Safety Checklist: Factory rerun confirm (MG-3914)

**Purpose**: Requirements-quality review of the rerun question and liveness display
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion.

- [x] CHK001 - Is "uncertain cell" defined in words a person understands (a send started, no outcome)? [Clarity, Spec §US1]
  - Review: Met: US1 opening paragraph defines it as a send started with no outcome recorded.
- [x] CHK002 - Is the question's exact text, title and default answer given? [Completeness, Spec §Clarifications]
  - Review: Met: Clarifications Q1 gives title, text, Yes/No and No as default; FR-002 repeats the default.
- [x] CHK003 - Are the outcomes of yes and of cancel stated as counts of sends (exactly 1, 0)? [Measurability, Spec §FR-003]
  - Review: Met: FR-003 (exactly once / nothing, no attempt) and SC-001 (0 and 1 sends).
- [x] CHK004 - Is it stated which states skip the question (held, failed, refused)? [Consistency, Spec §FR-004]
  - Review: Met: FR-004 and US1 scenario 4.
- [x] CHK005 - Is the liveness rule tied to an existing definition rather than a new one? [Dependency, Spec §Assumptions]
  - Review: Not met at first: Assumptions said "the runner mark" without saying what it is. Fixed: Assumptions now name the runner lock and its live-process or fresh-heartbeat rule from MG-3772.
- [x] CHK006 - Is the live cell's display (state, advice, Rerun off) specified for both the page and the ask view? [Coverage, Spec §FR-005]
  - Review: Not met at first: FR-005 named the ask view but no scenario said what it shows, and FR-005 said "live" where Clarifications say "sending (class live)". Fixed: US2 scenario 3 for the ask view song list; FR-005 reworded to match Clarifications Q2.
- [x] CHK007 - Is a direct call to rerun a live cell covered? [Edge Case, Spec §Edge Cases]
  - Review: Met: Edge Cases, first bullet.
- [x] CHK008 - Is it stated that the command line is unchanged? [Scope, Spec §Assumptions]
  - Review: Met: Assumptions, last bullet.
