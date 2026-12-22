# CLI Requirements Quality Checklist: MG-3841

**Purpose**: Unit tests for the requirements of the alias command options, the generated page and the calibration examples
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the full content of the scope statement specified (languages, traditions, fallback, no translation, not a judgement)? [Completeness, Spec §US1-AS1]
- [ ] CHK002 - Is the exact line format of `aliases --profiles` specified, including order and the last line? [Completeness, Spec §US2-AS1]
- [ ] CHK003 - Are the parts and order of the generated block specified? [Completeness, Spec §FR-003, data-model.md]
- [ ] CHK004 - Are the exit status and message defined for every check outcome (current, stale, missing marker, unreadable file)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is "the first differing line" defined, including a missing or extra line? [Clarity, data-model.md]
- [ ] CHK006 - Is the weight precision and the basis of the sum check stated? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "hand-worked" defined so the expected values come from documented weights, not from the code? [Clarity, Spec §US4, research.md]

## Requirement Consistency

- [ ] CHK008 - Do FR-007 (unchanged outputs) and the clarification about `--resolve` and the fallback notice agree? [Consistency]
- [ ] CHK009 - Does the generated part of the page (Alias table only) agree between the clarification, FR-005 and the plan? [Consistency]
- [ ] CHK010 - Are the option names identical in the spec, contract and quickstart? [Consistency, contracts/aliases-cli.md]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are planted negatives specified for the stale page (removed row) and the missing marker? [Coverage, Spec §US3-AS3/AS4]
- [ ] CHK012 - Is a planted negative specified for the calibration examples? [Coverage, Spec §US4-AS3]
- [ ] CHK013 - Is CRLF versus LF handling specified for the page check? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the behaviour for two options together or a positional argument specified? [Edge Case, Spec §Edge Cases]

## Non-Functional and Evidence

- [ ] CHK015 - Are the test names that hold the evidence named? [Traceability, plan.md Technical Context]
- [ ] CHK016 - Is the Qt-free constraint on the statement's home stated? [Constraint, plan.md]
- [ ] CHK017 - Is the honesty wording (coverage, uncalibrated guards) required by the constitution present? [Constitution VI, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
