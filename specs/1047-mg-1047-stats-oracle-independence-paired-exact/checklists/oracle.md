# Requirements Quality Checklist: Independent statistics oracle, part a (MG-1047)

**Purpose**: Unit tests for the requirements of the independent statistics oracle (independence R1-R7, exactness and
tolerances, goldens and planted cases, refusals, authorship) before tasks and analyze
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer, focus as named in the request.

## Requirement Completeness

- [x] CHK001 Are all three R8F33 acceptance ids of this feature (AC01, AC02, AC03) mapped to named tests in the spec? [Completeness, Spec §User Stories]
- [x] CHK002 Is every method id of the oracle listed with its arguments and result fields? [Completeness, Spec §FR-003, Data model]
- [x] CHK003 Are the exit codes and the refusal message form specified for every failure class? [Completeness, Spec §FR-002, §FR-008]
- [x] CHK004 Are the contents of the authorship record (author, date, sources read, files not read, R2 case) defined? [Completeness, Spec §FR-013c, §FR-016]
- [x] CHK005 Is the product file set for the shared-constant rule named explicitly? [Completeness, Spec §FR-013b]
- [x] CHK006 Are minimum golden counts and required golden kinds (ties, zeros, empty, 0/n, n/n, b = c = 0, Fisher) stated? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 Is "independent" defined in checkable terms (no link, no include, no header name, no shared constant, authorship)? [Clarity, Spec §FR-001, §FR-013]
- [x] CHK008 Is the zero rule of each method (wilcox, pratt, drop) and its default unambiguous? [Clarity, Spec §FR-004, §FR-005]
- [x] CHK009 Is the two-sided p construction stated for every test (doubling vs small p-values)? [Clarity, Spec §FR-004, §FR-005, §FR-007, Clarifications]
- [x] CHK010 Are the three tolerance classes defined with numbers and with who declares them and when? [Clarity, Spec §FR-010]
- [x] CHK011 Is "long numeric literal" quantified (significant digits, normalisation) for the shared-constant rule? [Clarity, Spec §FR-013b]
- [x] CHK012 Is the scope of the strict rules (which oracle folders) defined so older oracles are not re-judged unexpectedly? [Clarity, Gap]

## Requirement Consistency

- [x] CHK013 Are the spec's 6/6 planted-case count and the plan's planted target list consistent? [Consistency, Spec §SC-001, Plan]
- [x] CHK014 Do result field names agree with the MG-721 reference names so MG-1048 can compare without renaming? [Consistency, Spec §FR-002, Data model]
- [x] CHK015 Do FR-013a (header names anywhere) and the strict-folder scope of (b)/(c) agree between spec and contracts? [Consistency, Spec §FR-013, contracts/independence-rules.md]
- [x] CHK016 Is the Wilson z constant's status (cited constant, allow-listed if shared) consistent with the shared-constant rule? [Consistency, Spec §FR-007, §FR-013b, Assumptions]

## Acceptance Criteria Quality

- [x] CHK017 Are success criteria countable (planted detected out of planted, goldens matched out of total, refusals out of total)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK018 Is "planted tie-handling defect caught" defined so it cannot pass vacuously (goldens whose values change under the defect)? [Measurability, Spec §FR-011, §SC-003]
- [x] CHK019 Is a vacuous comparison guarded (planted wrong expectations must be rejected, missing tol is an error)? [Measurability, Spec §FR-012, Data model]

## Scenario and Edge Case Coverage

- [x] CHK020 Are empty and all-zero paired samples specified with defined outputs? [Edge Case, Spec §Edge Cases]
- [x] CHK021 Is behaviour above the enumeration limit specified (refusal, no silent approximation)? [Edge Case, Spec §FR-004, Clarifications]
- [x] CHK022 Are n = 0 and k > n distinguished (undefined vs refused) for every proportion method? [Edge Case, Spec §FR-008]
- [x] CHK023 Are malformed or missing golden/manifest files covered as failures? [Exception Flow, Spec §Edge Cases]

## Dependencies, Assumptions and Non-Functional

- [x] CHK024 Is the split with MG-1026 (product-to-oracle) and MG-1048 (adjust, bootstrap, parity) stated so nothing is duplicated or dropped? [Dependency, Spec §Background, §Assumptions]
- [x] CHK025 Is the "research criteria still owed" assumption recorded with the R7 review point before implement? [Assumption, Spec §Assumptions]
- [x] CHK026 Is the run-time bound and the machine-load rule (token wrappers, -j 8, no full ctest) stated? [Non-Functional, Spec §SC-006, §Assumptions]
- [x] CHK027 Is "no product change" stated as a checkable requirement (named folders, diff check)? [Non-Functional, Spec §FR-015, §SC-005]

## Research objection scope (2026-12-09 via PM)

- [x] CHK028 Is the paired Newcombe interval fully defined (inputs, marginals, phi including the zero-product case, delta and epsilon, result fields, tolerance) from the cited paper alone? [Completeness, Spec §FR-017]
- [x] CHK029 Is the Hodges-Lehmann interval defined unambiguously (zeros kept, rounding of C, no tie correction, order-statistic indexing, too-small n)? [Clarity, Spec §FR-018]
- [x] CHK030 Are the NS-10-1 golden shapes (all-ties Wilcoxon, [0, 0] HL interval, Newcombe cases, planted value per new method) required with counts? [Coverage, Spec §FR-009, §Clarifications]
- [x] CHK031 Is the level restriction (0.95 only) for the new interval methods stated with its refusal behaviour? [Edge Case, Spec §Clarifications]
- [x] CHK032 Do the method count and success counts agree after the scope change (11 methods, at least 25 goldens)? [Consistency, Spec §FR-003, §SC-002]
- [x] CHK033 Is it stated that the new methods are derived from primary sources only, never from the product code that research pointed at? [Constraint, Spec §FR-016, §Clarifications]

## Research protocol review (2026-12-09 via PM)

- [x] CHK034 Is the large-n Wilcoxon method defined with its range (26 to 500), algorithm, cross-check against enumeration and refusal above the range? [Completeness, Spec §FR-004, §Clarifications S2]
- [x] CHK035 Is the tolerance for the large-n p values declared as its own class with a stated reason, so no existing class is widened? [Clarity, Spec §FR-010]
- [x] CHK036 Is the published-anchor requirement stated per method group, including what happens when no source was read? [Coverage, Spec §FR-009, §Clarifications S3]
- [x] CHK037 Are the divergence classes, who proposes, who rules and the no-silent-edit rule specified? [Completeness, Spec §FR-019]
- [x] CHK038 Are the two-sided convention source and the secondary-source label for 1 + 1e-7 stated without contradicting the earlier clarification? [Consistency, Spec §Clarifications, §FR-019]
- [x] CHK039 Are the forbidden build and data paths (compile definitions, forced includes, include directories, data files) and the shared json.cpp named as requirements? [Constraint, Spec §FR-020]

## Notes

- Evaluated right after generation, before /speckit-tasks and /speckit-analyze (CLAUDE.md lesson 2026-12-03): 27/27 after spec fixes (CHK001 acceptance-to-test map; CHK003 refusal line form; CHK004 R2 table in the record; CHK005/011/012 strict-folder scope, digit rule and product file list in FR-013; CHK009 McNemar two-sided; CHK018 tie goldens built to change; CHK019 missing tol is an error; CHK022 empty inputs per method; CHK023 manifest mismatch).
- Re-evaluated after the research objection (2026-12-09 via PM): 33/33 (CHK033 fixed: FR-016 names the product lines research pointed at as not opened).
- Re-evaluated after the research protocol review (2026-12-09 via PM): 39/39 (CHK034 fixed: SC-002 now measures the enumeration-versus-polynomial cross-check and counts the large-n goldens).
