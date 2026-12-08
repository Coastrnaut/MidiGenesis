# Review Checklist: Migrate E13, E60 and E14 to the CLI (MG-947)

**Purpose**: Requirements-quality review of the M7 migration spec (equivalence, no-peek inputs, refusals, constants,
studio keys, failure paths) before analyze and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the studio calls of each entry (argv, order, count per unit) specified, including the declared new
  calls? [Completeness, Spec §FR-002, §FR-004, §FR-006]
- [x] CHK002 Is every output record of each old analysis named in the analysis requirements (tables, run files, outcome
  branches with reason texts)? [Completeness, Spec §FR-003, §FR-005, §FR-007]
- [x] CHK003 Are the registered constants of each entry listed, with the overridable ones named? [Completeness, Spec
  §FR-010, §FR-011]
- [x] CHK004 Are the three failure-path cases (technical failure, not_estimable, not_run) required per entry, with the
  not_run case defined? [Completeness, Spec §SC-003, Clarifications]
- [x] CHK005 Are the deliverables for research's merge check (reports, path-map rows, E13's own loader row) listed?
  [Completeness, Spec §FR-014, §US4]

## Requirement Clarity

- [x] CHK006 Is "allowed inputs" stated per entry with the exact classes of the checklist rows (E13 I fields named)?
  [Clarity, Spec §FR-013]
- [x] CHK007 Is the handling of `--out` files that are not stdout recordings defined (copy, hash, refusal reason)?
  [Clarity, Spec §Edge Cases, Clarifications]
- [x] CHK008 Is the E13 absent-source determination defined without the in-process loader? [Clarity, Clarifications]
- [x] CHK009 Is "plain step list" bounded measurably (line count, no analysis functions, source check)? [Clarity, Spec
  §FR-001, §SC-001]

## Requirement Consistency

- [x] CHK010 Is the E60 case-set check consistent between the FR text, the clarification (no extra lock-cases call) and
  the call-log requirement? [Consistency, Spec §FR-004, §FR-008]
- [x] CHK011 Are the no-binaries branches stated consistently between the outcome requirements and the declared
  difference? [Consistency, Spec §FR-005, Clarifications]
- [x] CHK012 Do the E13 call-log requirement and the row O10 "same calls" rule agree (two declared extra calls only)?
  [Consistency, Spec §FR-002, §US1]

## Acceptance Criteria Quality

- [x] CHK013 Are the success criteria countable (fields different = 0, 3 of 3, 5 of 5, 2 of 2)? [Measurability, Spec
  §SC-002..SC-004]
- [x] CHK014 Is a failed equivalence verdict required to fail its test (failing-verdict guard)? [Measurability, Spec
  §FR-017]

## Scenario and Edge Case Coverage

- [x] CHK015 Are recorded-input refusals (five MG-909 reasons) and kept-file hash mismatches covered? [Coverage, Spec
  §FR-009, §Edge Cases]
- [x] CHK016 Are timeout and crash exclusions specified with the old unit names per entry? [Coverage, Spec §Edge Cases]
- [x] CHK017 Are E60's one-editable-note, failed import and locked-note cases covered? [Coverage, Spec §US2, §Edge Cases]
- [x] CHK018 Are E14's planted violations (silent switch, resend, state, missing key, nondeterminism) covered?
  [Coverage, Spec §US3]

## Non-Functional, Privacy and Safety

- [x] CHK019 Are offline, no-provider, no-paid-call and Qt-free rules stated? [Non-Functional, Spec §FR-019]
- [x] CHK020 Are holdout, backup, sealed-brief and regenerated-corpus exclusions stated, and S estimates kept out of
  reports? [Privacy, Spec §FR-013, §Edge Cases, §Assumptions]
- [x] CHK021 Is the frozen registration (entry text, rules, registry, decision rules, pre-run rows) required unchanged
  with `freeze --check`? [Non-Functional, Spec §FR-018]

## Keys and Dependencies

- [x] CHK022 Is every studio key classed required or optional from the emitter, with the missing-key diagnostic defined?
  [Completeness, Spec §FR-016, contracts]
- [x] CHK023 Is the real-capture key-presence requirement (condition 9) stated? [Completeness, Spec §FR-015]
- [x] CHK024 Are the predecessor features and the corpus regeneration dependency documented with the divergence-note
  rule? [Dependency, Spec §Assumptions]
- [x] CHK025 Is the B2 rule (old tests changed in load path only) stated for every old test file including the loader
  parity test? [Completeness, Spec §FR-012]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
