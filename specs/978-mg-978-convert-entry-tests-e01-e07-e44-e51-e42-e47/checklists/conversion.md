# Conversion Requirements Checklist: MG-978 entry tests e01, e07, e44, e51, e42, e47

**Purpose**: Unit tests for the requirements of the fixture-fed conversion (T1, T2, T3, O10, 5.5, conditions 5, 9, 10)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 Is every one of the six entries given a subject, a CTest name and an old assertion count? [Completeness, Spec §FR-010, contracts/converted-tests.md]
- [x] CHK002 Are all studio keys each entry reads listed with a class taken from the emitter and a src file:line? [Completeness, Spec §FR-006, Entry annex]
- [x] CHK003 Is every old silent default of each analysis listed with its analysis.py line and its disposition (required or optional kept)? [Completeness, Spec §FR-006]
- [x] CHK004 Does each entry have a map from its old raise sites to the old and new records? [Completeness, Spec §FR-007]
- [x] CHK005 Are all residual baseline sites plus the extra sites listed per entry with a disposition (E51 9, E44 7, E42 3, E01 1, E07 1, E47 1)? [Completeness, Spec §FR-012, Entry annex]
- [x] CHK006 Are the planted-case counts per entry stated so "unchanged" can be checked (48 old plus 7 ruling plants)? [Completeness, Spec §FR-005, SC-003]
- [x] CHK007 Are the T3 pinned behaviours of each entry, including the E44 "default output byte-identical" new check, named? [Completeness, Spec §US3, FR-011]
- [x] CHK008 Is a "when implementable" line naming M1, M3, M4, HA, HB, HC and C29 and the relevant chores present? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK009 Is "fixture-fed" defined in terms of a manifest with path, sha256, class and refusal of unlisted or mismatching files? [Clarity, Spec §FR-002]
- [x] CHK010 Is the OK-line rule stated with the exact OK text, the FAIL line form and the CTest pass and fail patterns? [Clarity, Spec §FR-008]
- [x] CHK011 Is the allowed input set (D, S, P, I) defined, including what an I intermediate may and may not be? [Clarity, Spec §FR-003, FR-004, Clarifications]
- [x] CHK012 Is the `@HOLDOUT@` token rule specific about where the path is built and what replaces it? [Clarity, Spec §FR-004, contracts/fixtures.md]
- [x] CHK013 Is the declared difference of the raise record (type name only) stated precisely? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK014 Are "unneeded" dispositions restricted to named mechanisms (override file, planted input, moved logic's C++ test, speed only)? [Clarity, Spec §FR-012]
- [x] CHK015 Are the two T4 residual files (residual_e44.py, residual_e47.py) specified with the checks they keep and why they stay Python? [Clarity, Spec §FR-012, Clarifications]

## Requirement Consistency

- [x] CHK016 Do the dry-run split (FR-015), the declared property changes (FR-016) and the T2 name rule (FR-010) agree, including the six new `_dry_run` names? [Consistency]
- [x] CHK017 Are the timeouts and processor counts in the contract the same as on main (E42 900, others 600, no PROCESSORS)? [Consistency, contracts/converted-tests.md, plan Technical Context]
- [x] CHK018 Do the annex dispositions agree with the clarification on speed-only sets? [Consistency, Spec §Entry annex]
- [x] CHK019 Is the T1 allow-list in the contract consistent with FR-009 (no entry analysis, no statistics module)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK020 Are the success criteria countable (sites per entry, planted cases, refusals, zero-violation counts)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK021 Is the mutation-run acceptance defined as old and new both failing on every case and both passing on the baseline? [Measurability, Spec §US5, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK022 Are the five O10 refusals and the extra/reordered call specified per entry? [Coverage, Spec §FR-002, US2]
- [x] CHK023 Are the loop entries' per-step feeding rules specified (E01/E07 per-pair smf diff, E42 pair-fields)? [Coverage, Spec §FR-017]
- [x] CHK024 Are dry-run bounds specified through overridable constants only, with the E42 BRIEFS gap named? [Edge Case, Spec §Edge Cases]
- [x] CHK025 Is the research.r6_e51 temp_leak listing kept, with the work-folder cleanup stated? [Edge Case, Spec §FR-010, research R13]
- [x] CHK026 Are non-overridable constants set by the old tests handled explicitly? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK027 Are missing-required-key and missing-optional-key planted cases both required? [Coverage, Spec §FR-006, contracts check block 5]

## Non-Functional, Dependencies and Constraints

- [x] CHK028 Is the owner's registration freeze (frozen.json, pinned files, deviation-log rows, frozen-mapping.json, E44 fixtures, metamorphic briefs, theory fixtures manifest) stated with a check? [Constraint, Spec §FR-014]
- [x] CHK029 Is the Qt guard for Qt-dependent parts stated, and is the fixture-fed test free of Qt targets? [Constraint, Spec §FR-015]
- [x] CHK030 Is the old-test-as-oracle rule (delete only with proof in the same change) stated? [Constraint, Spec §FR-013]
- [x] CHK031 Are estimates given per entry and the rule-7 split trigger named? [Constraint, Spec §FR-019]
- [x] CHK032 Are offline, no-provider, Qt-free core and no-product-source constraints stated? [Constraint, Spec §FR-018]
- [x] CHK033 Are emitter citations not yet verified marked and given a re-verification route that avoids editing the gated spec? [Assumption, Spec §FR-006]

## Lead rulings

- [x] CHK034 Is the E42 class P rule (plan_text equal to the old fixture, sha256-pinned to the old commit; result fields only via the diff tool) stated with a check? [Completeness, Spec §US3-4, research R11]
- [x] CHK035 Is the E42 class I rule (identical/different only, out/ uncommitted, no rate/CI/outcome, registered-mode refusal, 24 briefs not sealed) stated with a check and a fallback if the merged step lacks the refusal? [Completeness, Spec §US3-4, Clarifications]
- [x] CHK036 Are the E51 kappa plants (pe=1 -> 1.0, no pairs -> NaN/null) stated with old == new and the files where null appears? [Clarity, Spec §US3-3, research R10]
- [x] CHK037 Are the E44 C29 strict keys and the two label rules stated, consistent with MG-939's optional engine_family? [Consistency, Spec §US3-2, Clarifications]

## Notes

- Items are evaluated against spec.md, plan.md and contracts/ right after generation (lesson 2026-12-03).

## Review 2026-12-07 (feature agent, before analyze)

All 37 items evaluated against spec.md, plan.md, research.md and contracts/. Fixed before ticking: CHK002 (the E47 arm
keys had no class, only "to cite"; `arms` is now optional with its old `{}` default and the arm keys required inside an
arm, from the old direct indexing; the emitter line stays "to cite" under FR-006's merge-base route). Timeouts checked
against tests/r6/experiments.cmake on main (CHK017: E42 900, the other five 600, no PROCESSORS or RUN_SERIAL). 37/37 met.
