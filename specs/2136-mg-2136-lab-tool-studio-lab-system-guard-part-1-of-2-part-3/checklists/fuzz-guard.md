# Fuzz Guard Checklist: fuzzed plans against the validator's rules and locks

**Purpose**: Requirements-quality review of check independence, lock-kind coverage, planted fault and determinism
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement quality criterion met; it does not mean the work is done.

## Independence and Clarity

- [ ] CHK001 Is "the validator" named as one specific shared validation, with the base it runs over? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is the independent check defined so that it never reads the validator's verdict or diagnostics? [Clarity, Spec §Clarifications, Plan research D2]
- [ ] CHK003 Are "breaks a rule" and "breaks a lock" each defined with concrete, checkable conditions? [Clarity, Spec §Clarifications]
- [ ] CHK004 Is a "finding" defined exactly (accepted and a break), and is a refused-but-clean plan kept out of it? [Consistency, Spec §FR-004, §Edge Cases]

## Coverage

- [ ] CHK005 Are all lock kinds of the base (section, track, note, chord) named in the base set-up requirement? [Completeness, Spec §FR-001]
- [ ] CHK006 Is a non-vacuity requirement stated (each lock kind refused at least once, at least one acceptance)? [Coverage, Spec §SC-001]
- [ ] CHK007 Are both plan sources (mutated and generated) specified with counts and mutation kinds? [Completeness, Spec §FR-002, Plan research D3-D4]

## Planted Fault, Determinism and Bounds

- [ ] CHK008 Is the planted fault the exact fail case of the acceptance (lock check skipped for generated plans), with a measurable expected outcome? [Measurability, Spec §SC-002]
- [ ] CHK009 Is determinism stated for one seed over both case list and verdicts? [Measurability, Spec §SC-003]
- [ ] CHK010 Is a run-time bound stated with a test timeout? [Non-Functional, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
