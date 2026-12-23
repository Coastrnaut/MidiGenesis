# Coverage Report Requirements Checklist: MG-3043

**Purpose**: Check the coverage report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [x] CHK001 - Are the three states defined so every part falls in exactly one? [Clarity, Spec §FR-002] (met: FR-002: playing >= 2 bars or the only bar; stray otherwise with notes; silent no notes)
- [x] CHK002 - Is "sounds in a bar" defined, including notes crossing a bar line and notes of length zero? [Clarity, Spec §FR-002, Clarifications] (met: FR-002 and Clarifications Q2: overlap rule, length-zero notes sound nowhere)
- [x] CHK003 - Is the song's bar count defined, with and without sections? [Clarity, Spec §FR-002] (met: FR-002 and Clarifications Q1: last section end, else last note end)
- [x] CHK004 - Is "full" defined, and the role line's state rule and order? [Clarity, Spec §FR-003] (met: FR-003: full = every part playing; role best state, role order)

## Consistency

- [x] CHK005 - Are the planted cases of User Story 1 consistent with the rule (bars counted as claimed)? [Consistency, Spec §US1] (met: US1 cases: 16/16, 1/16, 8/16, held pad 8 bars, all match the 2-bar rule)
- [x] CHK006 - Do the spec's state names and the contract's keys match? [Consistency, Spec §FR-002, contracts] (met: contract keys playing/stray/silent, bars_sounded, full, roles)

## Edge Cases

- [x] CHK007 - Are a one-bar song, a two-bar part, drum parts, muted parts and a song without parts each given a result? [Coverage, Spec §Edge Cases, FR-001] (met: Edge Cases and FR-001: one-bar song, two bars, drums, muted, no parts)
- [x] CHK008 - Is a part whose notes lie after the song's last bar (beyond the last section) given a result? [Edge Case, Gap] (met: Edge Cases fixed: notes past the last bar not counted)

## Boundaries and Acceptance

- [x] CHK009 - Is it stated that the song-wide instrumentation coverage keeps its meaning and that changing it needs a ruling? [Assumption, Spec §Background, Assumptions] (met: Background and Assumptions)
- [x] CHK010 - Is it stated that the report is not shown with the full listing and feeds no CHART, range, score or gate? [Completeness, Spec §FR-001] (met: FR-001)
- [x] CHK011 - Is the planted wrong report defined as one precise edit of the real report? [Measurability, Spec §FR-004] (met: FR-004 fixed: one edited report with three named fields)
- [x] CHK012 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases] (met: Edge Cases: project, MGL or MIDI)
