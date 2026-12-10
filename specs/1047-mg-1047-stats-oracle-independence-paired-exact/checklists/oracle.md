# Requirements Quality Checklist: Independent statistics oracle, part a (MG-1047)

**Purpose**: Unit tests for the requirements of the independent statistics oracle (independence R1-R7, exactness and
tolerances, goldens and planted cases, refusals, authorship) before tasks and analyze
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer, focus as named in the request.

## Requirement Completeness

- [ ] CHK001 Are all three R8F33 acceptance ids of this feature (AC01, AC02, AC03) mapped to named tests in the spec? [Completeness, Spec §User Stories]
- [ ] CHK002 Is every method id of the oracle listed with its arguments and result fields? [Completeness, Spec §FR-003, Data model]
- [ ] CHK003 Are the exit codes and the refusal message form specified for every failure class? [Completeness, Spec §FR-002, §FR-008]
- [ ] CHK004 Are the contents of the authorship record (author, date, sources read, files not read, R2 case) defined? [Completeness, Spec §FR-013c, §FR-016]
- [ ] CHK005 Is the product file set for the shared-constant rule named explicitly? [Completeness, Spec §FR-013b]
- [ ] CHK006 Are minimum golden counts and required golden kinds (ties, zeros, empty, 0/n, n/n, b = c = 0, Fisher) stated? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK007 Is "independent" defined in checkable terms (no link, no include, no header name, no shared constant, authorship)? [Clarity, Spec §FR-001, §FR-013]
- [ ] CHK008 Is the zero rule of each method (wilcox, pratt, drop) and its default unambiguous? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK009 Is the two-sided p construction stated for every test (doubling vs small p-values)? [Clarity, Spec §FR-004, §FR-005, §FR-007, Clarifications]
- [ ] CHK010 Are the three tolerance classes defined with numbers and with who declares them and when? [Clarity, Spec §FR-010]
- [ ] CHK011 Is "long numeric literal" quantified (significant digits, normalisation) for the shared-constant rule? [Clarity, Spec §FR-013b]
- [ ] CHK012 Is the scope of the strict rules (which oracle folders) defined so older oracles are not re-judged unexpectedly? [Clarity, Gap]

## Requirement Consistency

- [ ] CHK013 Are the spec's 6/6 planted-case count and the plan's planted target list consistent? [Consistency, Spec §SC-001, Plan]
- [ ] CHK014 Do result field names agree with the MG-721 reference names so MG-1048 can compare without renaming? [Consistency, Spec §FR-002, Data model]
- [ ] CHK015 Do FR-013a (header names anywhere) and the strict-folder scope of (b)/(c) agree between spec and contracts? [Consistency, Spec §FR-013, contracts/independence-rules.md]
- [ ] CHK016 Is the Wilson z constant's status (cited constant, allow-listed if shared) consistent with the shared-constant rule? [Consistency, Spec §FR-007, §FR-013b, Assumptions]

## Acceptance Criteria Quality

- [ ] CHK017 Are success criteria countable (planted detected out of planted, goldens matched out of total, refusals out of total)? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK018 Is "planted tie-handling defect caught" defined so it cannot pass vacuously (goldens whose values change under the defect)? [Measurability, Spec §FR-011, §SC-003]
- [ ] CHK019 Is a vacuous comparison guarded (planted wrong expectations must be rejected, missing tol is an error)? [Measurability, Spec §FR-012, Data model]

## Scenario and Edge Case Coverage

- [ ] CHK020 Are empty and all-zero paired samples specified with defined outputs? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 Is behaviour above the enumeration limit specified (refusal, no silent approximation)? [Edge Case, Spec §FR-004, Clarifications]
- [ ] CHK022 Are n = 0 and k > n distinguished (undefined vs refused) for every proportion method? [Edge Case, Spec §FR-008]
- [ ] CHK023 Are malformed or missing golden/manifest files covered as failures? [Exception Flow, Spec §Edge Cases]

## Dependencies, Assumptions and Non-Functional

- [ ] CHK024 Is the split with MG-1026 (product-to-oracle) and MG-1048 (adjust, bootstrap, parity) stated so nothing is duplicated or dropped? [Dependency, Spec §Background, §Assumptions]
- [ ] CHK025 Is the "research criteria still owed" assumption recorded with the R7 review point before implement? [Assumption, Spec §Assumptions]
- [ ] CHK026 Is the run-time bound and the machine-load rule (token wrappers, -j 8, no full ctest) stated? [Non-Functional, Spec §SC-006, §Assumptions]
- [ ] CHK027 Is "no product change" stated as a checkable requirement (named folders, diff check)? [Non-Functional, Spec §FR-015, §SC-005]

## Notes

- Evaluated right after generation, before /speckit-tasks and /speckit-analyze (CLAUDE.md lesson 2026-12-03).
