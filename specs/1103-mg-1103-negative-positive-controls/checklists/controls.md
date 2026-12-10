# Requirements Quality Checklist: Negative and positive controls (MG-1103)

**Purpose**: Unit tests for the requirements of MG-1103
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code exists.

## Control definitions

- [x] CHK001 Is each control (N1, N2, N3, N4, P1, P2) defined with its input and transformation? [Completeness, Spec FR-001]
- [x] CHK002 Is the N3 note selection order fully specified and consistent with the plan? [Consistency, Spec FR-004, research R2]
- [x] CHK003 Is the N2 derangement defined (seed, generator, no fixed point, distinct lock sets)? [Clarity, Spec FR-003, Edge Cases]
- [x] CHK004 Is the source of N2 and N3 outputs (offline baseline operation only) named? [Clarity, Spec FR-002, Clarifications]
- [x] CHK005 Is P3's parked status stated with its manifest row? [Completeness, Spec FR-009, Clarifications]

## Expectation independence

- [x] CHK006 Is the rule that expected values come only from research files stated? [Completeness, Spec FR-005]
- [x] CHK007 Is the proof that expectations predate the run defined (sha256 and commit recorded, change refused; research's files committed in ed662c690 before the first run)? [Measurability, Clarifications, SC-004]

## Product/oracle parity

- [x] CHK008 Are both scorers and the failure output (control, brief, field, expected, observed) specified? [Clarity, Spec FR-006, US1-3]
- [x] CHK009 Is the generator-oracle separation (no link, files only) stated? [Completeness, Spec FR-007]

## Acceptance values

- [x] CHK010 Are the acceptance brief's numbers (n 20, N_scope 12, 3 checks) and each control's values given? [Measurability, Spec US1-3, SC-001]
- [x] CHK011 Is the N1 E = 12 value consistent with the MG-1045 E formula? [Consistency, Assumptions]

## Staging and not_run

- [x] CHK012 Are N1 and N3 staged first and P1 gated on MG-1059 with a named reason? [Completeness, Spec FR-008, US3-3]
- [x] CHK013 Are `not_run` reasons enumerated (expectation_missing, needs_MG-1059, derangement_impossible, too_few_locks, undefined_in_rev10)? [Coverage, Edge Cases]

## Edge cases

- [x] CHK014 Are pitch-range, too-few-locks and missing-track cases defined? [Edge Case, Spec Edge Cases, Clarifications]
- [x] CHK015 Is P1's defect handling (report, never adjust) stated? [Clarity, Spec US3-1]

## Dependencies

- [x] CHK016 Are MG-1045, MG-1050, MG-1102 and MG-1059 (P1 only) named? [Dependency, Assumptions]

## Notes

- Fixes during review: N3 sort order aligned with research R2 (onset, track, pitch); N2 identical-lock-set refusal
  added so SC-002's P < 1 holds.
