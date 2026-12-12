# Statistics, Defaults-Identity and Test-Strength Checklist: MG-1129

**Purpose**: Unit tests for the requirements of the Newcombe paired method-8 relabel and method-10 function
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the method-10 phi numerator rule stated for all three cases (ad > bc, ad = bc, ad < bc)? [Completeness, Spec §FR-002, Background]
- [x] CHK002 Is the margin-zero rule (phi = 0 only when the margin product is 0) stated for both methods? [Completeness, Spec §FR-002]
- [x] CHK003 Are the n = 0 row and the [-1, 1] clamp specified for the new function? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK004 Is every caller that inherits the label named, with its chosen routing? [Completeness, Spec §FR-006]
- [x] CHK005 Is the README wording change specified? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 Is the cell mapping between Newcombe's e, f, g, h and the package's a, b, c, d stated? [Clarity, Background]
- [x] CHK007 Are the golden tables, levels and expected values named exactly, with the source page and table? [Clarity, Spec §FR-003, US1]
- [x] CHK008 Is the golden tolerance (relative 1e-12, printed four digits) defined? [Clarity, Clarifications]
- [x] CHK009 Is the accepted type and value set of `newcombe_method` defined, including refusals? [Clarity, Clarifications, US3]
- [x] CHK010 Is the derivation method of the exact goldens (exact rationals, 60-digit roots, z value) documented? [Clarity, research.md R4]

## Requirement Consistency

- [x] CHK011 Is the kept method id `newcombe_paired_score` consistent with the relabel requirement and with byte-identical defaults? [Consistency, Spec §FR-001, Assumptions]
- [x] CHK012 Do the oracle's method names (method 10 under `newcombe_paired_score`, `newcombe_paired_score_m8`) avoid contradicting the product naming, with the difference explained? [Consistency, Spec §FR-005, research.md R5]
- [x] CHK013 Are the TOST method ids for 8 and 10 consistent with the effect-row ids? [Consistency, contracts]

## Acceptance Criteria Quality

- [x] CHK014 Is "byte-identical default output" measurable (existing captures unchanged and passing)? [Measurability, Spec §SC-002]
- [x] CHK015 Is the mix-up detection criterion measurable (a planted swap fails named tests)? [Measurability, Spec §SC-003]
- [x] CHK016 Is the label correctness criterion measurable (0 occurrences of "method 10" on the plain-phi function)? [Measurability, Spec §SC-004]

## Scenario and Edge Coverage

- [x] CHK017 Are a floored numerator, a zero cell with positive margins, a zero-width method-8 interval, margin-zero and negative-phi tables all covered? [Coverage, Spec §FR-003]
- [x] CHK018 Is the (1, 97, 1, 1) print slip excluded from exact goldens with a reason? [Edge Case, Edge Cases]
- [x] CHK019 Is a non-95% level covered (T1 at 90%)? [Coverage, Edge Cases]
- [x] CHK020 Is the use of `newcombe_method` with a non-paired form addressed? [Exception Flow, US3]

## Dependencies, Assumptions and Constraints

- [x] CHK021 Is the independence of the oracle and of the hand checks from the product formula required? [Assumption, Spec §FR-004, §FR-005]
- [x] CHK022 Are the frozen/RC1/registered-script prohibitions stated? [Constraint, Spec §FR-009]
- [x] CHK023 Is the missing ledger allocation and its handling recorded? [Dependency, spec header]
- [x] CHK024 Are research-owned text corrections explicitly out of scope? [Scope, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Reviewed 2026-12-10: CHK012 fixed (FR-005 states the oracle/product naming map), CHK019 fixed (FR-003 adds the 90% T1 check); all 24 met.
