# Coverage Report Requirements Checklist: MG-3043

**Purpose**: Check the coverage report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [ ] CHK001 - Are the three states defined so every part falls in exactly one? [Clarity, Spec §FR-002]
- [ ] CHK002 - Is "sounds in a bar" defined, including notes crossing a bar line and notes of length zero? [Clarity, Spec §FR-002, Clarifications]
- [ ] CHK003 - Is the song's bar count defined, with and without sections? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is "full" defined, and the role line's state rule and order? [Clarity, Spec §FR-003]

## Consistency

- [ ] CHK005 - Are the planted cases of User Story 1 consistent with the rule (bars counted as claimed)? [Consistency, Spec §US1]
- [ ] CHK006 - Do the spec's state names and the contract's keys match? [Consistency, Spec §FR-002, contracts]

## Edge Cases

- [ ] CHK007 - Are a one-bar song, a two-bar part, drum parts, muted parts and a song without parts each given a result? [Coverage, Spec §Edge Cases, FR-001]
- [ ] CHK008 - Is a part whose notes lie after the song's last bar (beyond the last section) given a result? [Edge Case, Gap]

## Boundaries and Acceptance

- [ ] CHK009 - Is it stated that the song-wide instrumentation coverage keeps its meaning and that changing it needs a ruling? [Assumption, Spec §Background, Assumptions]
- [ ] CHK010 - Is it stated that the report is not shown with the full listing and feeds no CHART, range, score or gate? [Completeness, Spec §FR-001]
- [ ] CHK011 - Is the planted wrong report defined as one precise edit of the real report? [Measurability, Spec §FR-004]
- [ ] CHK012 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases]
