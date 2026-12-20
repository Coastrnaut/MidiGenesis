# Start State Checklist: empty start state of a new song

**Purpose**: Requirements-quality review of structure, hash, refusals and determinism
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement quality criterion met; it does not mean the work is done.

## Completeness and Clarity

- [ ] CHK001 Is "only the structure from the brief" enumerated field by field, including defaults when the brief is silent? [Clarity, Spec §Clarifications]
- [ ] CHK002 Is the bar-count rule stated with its rounding and minimum, with a worked example? [Clarity, Spec §User Story 1, Plan research D2]
- [ ] CHK003 Is the state hash defined over a named, deterministic serialization? [Clarity, Spec §FR-002]
- [ ] CHK004 Is each refusal given its code and the condition that triggers it? [Completeness, Spec §FR-003]

## Coverage and Consistency

- [ ] CHK005 Do the acceptance scenarios cover a carried note, carried chord or motif, and a structure from another brief? [Coverage, Spec §User Story 1, §Edge Cases]
- [ ] CHK006 Is the empty-brief case (no tempo, meter or duration) specified? [Edge Case, Spec §User Story 1]
- [ ] CHK007 Are the declared-key and declared-tempo flags consistent with "only the brief's structure"? [Consistency, Spec §Clarifications]
- [ ] CHK008 Is the limit of this feature (core guard only; song flow and factory wiring a follow-up) stated with its reason? [Scope, Spec §Clarifications]

## Measurability and Constraints

- [ ] CHK009 Can the recorded-hash comparison be checked objectively from the fixture? [Measurability, Spec §FR-004, §SC-001]
- [ ] CHK010 Are Qt-free, no-I/O and determinism constraints stated? [Non-Functional, Spec §FR-005]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
