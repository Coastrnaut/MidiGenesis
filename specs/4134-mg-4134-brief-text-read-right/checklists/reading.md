# Reading Requirements Quality Checklist: MG-4134 brief text read right

**Purpose**: Unit tests for the requirements of the reading-3 rules (spoken tempo, correction, refusal), stored-brief replay and the
person's-way evidence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality question satisfied; it says nothing about the implementation.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 Are the exact words of the spoken tempo form (which ones words, which second numbers, which separators) listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the full list of correction words given, with how commas and spaces around them are treated? [Completeness, Spec §FR-003]
- [ ] CHK003 Is the full list of refusal words given, with the words allowed between a refusal and the instrument? [Completeness, Spec §FR-002]
- [ ] CHK004 Are the exact texts of the refusal and correction lines specified, and where each appears? [Completeness, Spec §FR-002, §FR-003, Clarifications]
- [ ] CHK005 Is the stored-brief note's wording for each new difference (tempo, refusal) specified? [Completeness, Spec §FR-005, contracts/reading3.md]

## Requirement Clarity

- [ ] CHK006 Is "directly before a tempo unit" defined by reference to the existing unit list rather than a new one? [Clarity, Spec §FR-001]
- [ ] CHK007 Is it clear whether a corrected tempo still triggers the "several tempi" line? [Clarity, Spec §FR-003]
- [ ] CHK008 Is the behaviour defined when the same instrument is both refused and asked for elsewhere in the text? [Clarity, contracts/reading3.md §3]

## Requirement Consistency

- [ ] CHK009 Do the spoken-form and correction rules agree between the command line and the studio's brief reader (one rule)? [Consistency, Spec §FR-004]
- [ ] CHK010 Is the reading mark the same one as MG-3948/MG-3952 (no second value), consistent with the lead's ruling? [Consistency, Spec §FR-005, Assumptions]
- [ ] CHK011 Does "no" as a correction word stay disjoint from "no" as a refusal word? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK012 Does every acceptance scenario of a user story name a planted fault that its check must reject? [Measurability, Spec §US1-US5]
- [ ] CHK013 Are SC-001..SC-005 countable (rows, lines, requests, hashes) rather than judged? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are the edge cases "forty BPM", "one forty" without a unit, "two ten bpm", two corrections and "without a doubt" covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is a path on the person's way (command line or read-back) named for each acceptance criterion AC-1..AC-3? [Coverage, Gap, quickstart.md]
- [ ] CHK016 Is stored-brief replay required for an unmarked brief and for a brief marked 2? [Coverage, Spec §US5]

## Dependencies and Assumptions

- [ ] CHK017 Is the choice to report rather than remove a refused part recorded as an assumption with its reason? [Assumption, Spec §Assumptions]
- [ ] CHK018 Are the untouched readers (adherence brief reader, tempo option, tempo field) named as out of scope? [Dependency, plan.md]
- [ ] CHK019 Is AC-5 (the adherence contract's key rule) specified with the rule names and statuses to describe? [Completeness, Spec §US6]

## Notes

- Judged one by one on 2026-12-22. Met as written: CHK001-004, 007, 009-011, 013, 014, 016-019. Fixed in the spec first, then ticked:
  CHK005 (FR-005 points at the contract wording), CHK006 (FR-001 names the units), CHK008 (FR-002 states the asked-for-elsewhere rule),
  CHK012 (US4 names its plant, US6 is documentation only), CHK015 (SC-006, a check on the person's way per AC-1..AC-3).
