# Lead-State Requirements Checklist: MG-3044

**Purpose**: Check the lead-lookup state requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [x] CHK001 - Are the four states defined so every listed song with a readable file gets exactly one? [Clarity, Spec §FR-001, Clarifications] (met: FR-001 four states; Edge Cases put unreadable songs in not_looked_up)
- [x] CHK002 - Is the boundary between no_match and invalid stated for names and for `#N` values? [Clarity, Spec §FR-001] (met: FR-001 and Clarifications Q1: names vs #N)
- [x] CHK003 - Is the failed-row status text fully specified (prefix, state word, reason)? [Clarity, Spec §FR-002] (met: FR-002 and Clarifications Q4: prefix, state word, unchanged reason)
- [x] CHK004 - Is it stated how "missing" is told apart from a run without a lead map? [Clarity, Spec §FR-003, Clarifications] (met: Clarifications Q3 and FR-003: only with a map; ok row with empty lead column)

## Consistency

- [x] CHK005 - Do the spec's "reason text unchanged" and the plan's data model agree on the no_match reason? [Consistency, Spec §FR-002, data-model.md] (met: data-model.md and contract fixed to keep today's reason for no_match)
- [x] CHK006 - Do the five-song counts of User Story 1 match the state rules (D and E both invalid)? [Consistency, Spec §US1] (met: US1: C no_match, D drums and E #9 of 3 invalid; counts 1,1,1,2)
- [x] CHK007 - Do the summary counts add up to the row count, and is that stated? [Consistency, Spec §FR-003, contracts] (met: FR-003 fixed: the five counts add up to the row count)

## Coverage and Non-Regression

- [x] CHK008 - Are io and parse failures, map refusals and the drum-part mode each given a result? [Coverage, Spec §Edge Cases] (met: Edge Cases: io/parse, map refusals, drum mode)
- [x] CHK009 - Is it stated that scored rows, values, columns and the summary without a map do not change? [Completeness, Spec §FR-002, FR-004, SC-003] (met: FR-002, FR-004, SC-003)
- [x] CHK010 - Are the readers of the table (range profiles) and of the summary (the catalogue schema) named with what they see? [Dependency, Spec §Background, FR-003] (met: Background names range profiles (ok rows only); FR-003 names the catalogue schema)
- [x] CHK011 - Is the reading of "metric.status" stated as an assumption, with the per-metric cells left unchanged? [Assumption, Spec §Assumptions] (met: Assumptions)

## Acceptance Criteria Quality

- [x] CHK012 - Is each planted wrong report of FR-005 defined as one precise edit? [Measurability, Spec §FR-005] (met: FR-005: two one-edit merges named)
- [x] CHK013 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases] (met: Edge Cases: project, song text, MusicXML, MIDI)
