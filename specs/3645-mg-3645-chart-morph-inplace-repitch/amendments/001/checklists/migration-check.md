# Migration-check requirements quality: MG-3645 amendment 001

**Purpose**: review the requirements for the migration rows, the fixed baseline, the check messages, the write refusal,
the selftest and the re-tally note.
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement quality criterion met. `/speckit-implement` reads these markers but does
not change them.

## Requirement completeness

- [ ] CHK001 Are all fields of a migration row named, with which fields are required for each kind? [Completeness, Spec §FR-001, Data model]
- [ ] CHK002 Is the exact number of rows, and their split by kind and source class, stated? [Completeness, Spec §FR-001, US1]
- [ ] CHK003 Is the baseline's origin (revision, byte-for-byte copy, entry count) stated? [Completeness, Spec §FR-002, Assumptions]
- [ ] CHK004 Is the rule for which commit a row names defined? [Clarity, Spec §Clarifications]

## Requirement clarity

- [ ] CHK005 Is each new check message specified with its exact text pattern? [Clarity, Spec §FR-003, §FR-004, Contract]
- [ ] CHK006 Is the metadata-write refusal specified: what it prints, that nothing is written, and the exit code? [Clarity, Spec §FR-005, Contract]
- [ ] CHK007 Are the selftest's planted cases listed, each with its expected outcome? [Clarity, Spec §FR-006]

## Consistency

- [ ] CHK008 Does the baseline comparison use the same FR-4 kinds and the same reason rule as the existing comparison? [Consistency, Spec §FR-003, MG-3617 FR-4]
- [ ] CHK009 Is it stated that the existing PASS summary line and the test regex stay unchanged? [Consistency, Contract]

## Edge cases

- [ ] CHK010 Are additions after the baseline, later removals, rows without a reason, and a missing baseline each covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK011 Is a class row whose from/to disagree with the baseline or the snapshot covered? [Edge Case, Spec §FR-004]

## Acceptance and boundaries

- [ ] CHK012 Can SC-002, removing any one row, be checked objectively, and is how it is recorded stated? [Measurability, Spec §SC-002, Quickstart]
- [ ] CHK013 Does the re-tally note account for every count difference and name the added id? [Completeness, Spec §Re-tally note, SC-004]
- [ ] CHK014 Is it stated that no product behaviour, class or snapshot entry changes, and that the gated specs are not edited? [Scope, Spec §FR-007, Background]
- [ ] CHK015 Is it stated that the baseline is never moved forward without its own amendment? [Assumption, Spec §Clarifications]
