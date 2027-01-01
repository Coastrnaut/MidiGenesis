# Kept Bytes Checklist: A song with a damaged newest draft still opens at its accepted version

**Purpose**: Review whether the requirements on kept bytes, on reading only and on what the person is told are complete and clear
**Created**: 2026-12-31
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written; it says nothing about the implementation. The builder leaves every box open.

## Requirement Completeness

- [x] CHK001 Are "damaged" and "unreadable" defined, with the difference between them? [Completeness, Spec Input]
- [x] CHK002 Are opening and switching both covered by a requirement of their own? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK003 Is everything named that the sentence must tell? [Completeness, Spec §FR-003, §FR-004]
- [x] CHK004 Does the table say for each kind of damage how the song opens and why? [Completeness, Spec "Which damage stays read-only"]

## Requirement Clarity

- [x] CHK005 Is "kept" stated so that it can be measured (records and bytes, before and after)? [Measurability, Spec §FR-005]
- [x] CHK006 Is it clear which record and which time are told when several records hold the same draft? [Clarity, Spec Clarifications]
- [x] CHK007 Is it clear what counts as a second notice? [Clarity, Spec Clarifications, §FR-003]
- [x] CHK008 Is "older draft" defined, also for a branch that is not in front and for an archived one? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 Does FR-006 agree with the finished MG-4049, and is it said that its rule doesn't change? [Consistency, Spec §FR-006]
- [x] CHK010 Are the borders with MG-1638, MG-4387, MG-5220 and MG-4114 stated? [Consistency, Spec Assumptions]

## Scenario and Edge Case Coverage

- [x] CHK011 Are a newer record on top, several damaged drafts, an older damaged draft and a damaged newest version covered? [Coverage, Spec Edge Cases]
- [x] CHK012 Is a failure that is no damage (the song file can't be read) kept apart? [Coverage, Spec Edge Cases]
- [x] CHK013 Is the behaviour for songs without unreadable drafts stated as unchanged? [Coverage, Spec §FR-009]

- [x] CHK015 Is it said what the person sees, and what stays untouched, when the look at the saved text itself fails? [Exception Flow, Spec §FR-010]
- [x] CHK016 Is it said for each of the window's own records what it holds over a damaged text, and what happens with text typed after that? [Completeness, Spec §FR-011]

## Dependencies & Assumptions

- [x] CHK014 Is it said what this feature leaves out (repair, `checkpoint.latest`, the plan for resuming)? [Assumption, Spec Assumptions]
