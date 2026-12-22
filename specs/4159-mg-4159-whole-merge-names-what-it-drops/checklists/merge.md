# Merge Completeness and Test Design Checklist: A merge names what it drops

**Purpose**: Unit tests for the requirements of MG-4159: every changed item is taken, a conflict or named; scope rules; the nothing-taken refusal; how each acceptance criterion is tested
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is every kind of changed item covered by a rule (chord, section, setting, constraint), besides the notes, tracks and song-wide parts of earlier features? [Completeness, Spec §FR-001..003]
- [ ] CHK002 Is the fate of each item defined for each scope (whole song, bar range, track)? [Completeness, contracts/merge-report.md]
- [ ] CHK003 Is "setting" defined, including which stored entries are not settings and why? [Completeness, Spec §FR-007]
- [ ] CHK004 Is the nothing-taken refusal defined with its code, exit, message content and what is written? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Are the item names and left-out reasons given exactly? [Clarity, Spec Assumptions, data-model.md]
- [ ] CHK006 Is "taking a setting keeps the target's locked music and how it sounds" tied to a named check? [Clarity, Spec §FR-002, plan Design 3]

## Requirement Consistency

- [ ] CHK007 Is the both-changed rule for settings consistent with AC-3 and the Clarifications? [Consistency, Spec US3 s3, Clarifications Q1]
- [ ] CHK008 Do the preview and the apply requirements agree (same report)? [Consistency, Spec §FR-004, US1 s4]
- [ ] CHK009 Is the promotion's treatment consistent between Edge Cases, FR-006 and Clarifications Q5? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Does each AC map to a success criterion with a count? [Measurability, Spec §SC-001..004]
- [ ] CHK011 Is a planted fault required for every acceptance test, and is it named (today's empty report, chords and sections only with bars)? [Measurability, Spec §SC-005]
- [ ] CHK012 Is the user's way named: the command line for AC-1..4 and the window for AC-2? [Coverage, Spec US2 s3, Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are removed and added chords and settings covered as changes? [Edge Case, Spec Edge Cases]
- [ ] CHK014 Is a merge with only conflicts distinguished from a merge that takes nothing? [Edge Case, Spec US4 s2, Clarifications Q3]
- [ ] CHK015 Is the locked case for chords, sections and settings covered? [Coverage, Spec §FR-001, §FR-002]

## Dependencies and Assumptions

- [ ] CHK016 Are MG-3563 and MG-3564 named with what this feature keeps from them? [Dependency, Spec Input, research.md]
- [ ] CHK017 Is the exit code choice backed by an existing mapping? [Assumption, Spec Assumptions, research.md]

## Notes

- Judge each item against spec.md, plan.md and contracts/ before analyze.
