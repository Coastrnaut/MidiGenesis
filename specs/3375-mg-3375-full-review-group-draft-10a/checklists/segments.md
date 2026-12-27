# Segments Requirements Checklist: MG-3375

**Purpose**: Review the requirements for per-segment chord fit before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/segments.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Segment rules

- [x] CHK001 Are the cut points of a note and the chord sounding over each part defined, and tied to MG-2039's rules? [Clarity, Spec §FR-001, Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:111) and spec.md:142-143
- [x] CHK002 Are all segment fields named with their null rules and the order of the list? [Completeness, Spec §FR-001, data-model, Clarifications Q5] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-001 (spec.md:111), data-model.md, spec.md:47
- [x] CHK003 Is the treatment of abutting same-pitch notes and zero-length notes stated? [Edge Case, Clarifications Q1, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:25-26 and :96
- [x] CHK004 Is the chord-tone rule's dependence on planned tensions stated so the fixtures' verdicts are fixed? [Clarity, Gap] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:142-143: the fixtures declare no tensions

## Count and duration

- [x] CHK005 Are the count share and the duration share defined with their denominators and null cases? [Clarity, Spec §FR-002, Clarifications Q2] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): the duration share had no denominator or null case; FR-002 now defines span_chord_tone_time (MG-2039) = ticks on chord tones / covered ticks, null when nothing is covered; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): FR-002 (:117-119): chord-tone segments / covered segments and ticks on chord tones / covered ticks, each null when nothing is covered.
- [x] CHK006 Is it stated that the segments add up to the existing totals? [Consistency, Spec §FR-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:118), SC-004 (spec.md:138)

## Unchanged outputs

- [x] CHK007 Is byte identity without the flag stated for both the CLI and MCP, and are the protected fixtures named? [Completeness, Spec §FR-004, SC-003] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:120), SC-003 (tests/fixtures/r6_adherence)
- [x] CHK008 Is it stated that the onset values, the 0.5 line and E29 do not change, and that no metric row is added? [Consistency, Spec §FR-004, §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:120), FR-006 (spec.md:124)

## Coverage

- [x] CHK009 Are the uncovered and no-chord-map cases defined for both segments and the count share? [Edge Case, US1 scenario 2, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC2, edges spec.md:98,101-102
- [x] CHK010 Is MCP parity defined (input name, default, where the keys go)? [Consistency, Spec §FR-005, contract] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:122) and the contract
- [x] CHK011 Is the text output defined? [Completeness, Clarifications Q4, contract] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:30-31,37-39 and the contract
- [x] CHK012 Is the size of the output addressed for long songs? [Edge Case, Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge spec.md:103-104

## Fixtures and traceability

- [x] CHK013 Are the held-E and count fixtures exact enough to give one expected answer? [Measurability, US1, US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1 (spec.md:67-70) and US2 (:84-85) give one answer each
- [x] CHK014 Are the three planted faults named with the observable that catches each? [Measurability, plan Tests] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): plan Tests: three faults, each with the value that gives it away
- [x] CHK015 Is each source ask traced, and is what already exists on main stated with file and test? [Traceability, AC table, What exists on main] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): table spec.md:51-56; spec.md:12-17 name file and test

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-001, Assumptions. CHK002: FR-001, data-model, Q5. CHK003: Q1, Edge Cases.
- CHK004: fixed: with a planned 13th tension E would be a chord tone of G; the fixtures now declare no tensions and
  the Assumptions state the rule.
- CHK005: FR-002, Q2. CHK006: FR-003. CHK007: FR-004, SC-003. CHK008: FR-004, FR-006.
- CHK009: US1 scenario 2, Edge Cases. CHK010: FR-005, contract. CHK011: Q4, FR-002, contract. CHK012: Edge Cases.
- CHK013: fixed with exact chords and pitches (US1, US2). CHK014: plan Tests. CHK015: AC table, What exists on main.
