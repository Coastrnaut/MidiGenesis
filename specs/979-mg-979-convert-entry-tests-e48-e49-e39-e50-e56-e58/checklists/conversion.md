# Conversion Requirements Checklist: MG-979 entry tests e48, e49, e39, e50, e56, e58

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
- [x] CHK005 Are all residual baseline sites plus the extra sites listed per entry with a disposition (E48 3, E49 2, E39 1, E50 1, E58 1, E56 0)? [Completeness, Spec §FR-012, Entry annex]
- [x] CHK006 Are the planted-case counts per entry stated so "unchanged" can be checked (52 old plus 10 ruling plants)? [Completeness, Spec §FR-005, SC-003]
- [x] CHK007 Are the T3 pinned behaviours of each entry, including the E39 512-sampling and 8-of-17 new checks, named? [Completeness, Spec §US3, FR-011]
- [x] CHK008 Is a "when implementable" line naming M1, M4, M5, HA, HB, HC, C29 item 3 and C35 and the relevant chores present? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK009 Is "fixture-fed" defined in terms of a manifest with path, sha256, class and refusal of unlisted or mismatching files? [Clarity, Spec §FR-002]
- [x] CHK010 Is the OK-line rule stated with the exact OK text, the FAIL line form and the CTest pass and fail patterns? [Clarity, Spec §FR-008]
- [x] CHK011 Is the allowed input set (D, S, P, I) defined, including what an I intermediate may and may not be? [Clarity, Spec §FR-003, FR-004, Clarifications]
- [x] CHK012 Is the `@HOLDOUT@` token rule specific about where the path is built and what replaces it? [Clarity, Spec §FR-004, contracts/fixtures.md]
- [x] CHK013 Is the declared difference of the raise record (type name only) stated precisely? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK014 Are "unneeded" dispositions restricted to named mechanisms (override file, planted input, moved logic's C++ test, speed only)? [Clarity, Spec §FR-012]
- [x] CHK015 Is residual_e48.py specified with the checks it keeps (load_stored pin, file-assembly helpers) and why they stay Python? [Clarity, Spec §FR-012, research R8]

## Requirement Consistency

- [x] CHK016 Do the dry-run split (FR-015), the declared property changes (FR-016) and the T2 name rule (FR-010) agree, including the six new `_dry_run` names? [Consistency]
- [x] CHK017 Are the timeouts and processor counts in the contract the same as on main (E39 1800, E50 1800, E56 900, E48/E49/E58 600, no PROCESSORS)? [Consistency, contracts/converted-tests.md, plan Technical Context]
- [x] CHK018 Do the annex dispositions agree with the clarification on speed-only sets? [Consistency, Spec §Entry annex]
- [x] CHK019 Is the T1 allow-list in the contract consistent with FR-009 (no entry analysis, no statistics module)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK020 Are the success criteria countable (sites per entry, planted cases, refusals, zero-violation counts)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK021 Is the mutation-run acceptance defined as old and new both failing on every case and both passing on the baseline? [Measurability, Spec §US5, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK022 Are the five O10 refusals and the extra/reordered call specified per entry? [Coverage, Spec §FR-002, US2]
- [x] CHK023 Are the loop entries' per-step feeding rules specified (E50 stages, E48 stage1)? [Coverage, Spec §FR-017]
- [x] CHK024 Are dry-run bounds specified through overridable constants only, with the E58 one-seed bound and the E39 runner block named? [Edge Case, Spec §Edge Cases]
- [x] CHK025 Is the E50 statistic-raise case specified despite Python's mcnemar_exact not overflowing, with the finding routed? [Edge Case, Spec §Edge Cases, research R11]
- [x] CHK026 Are non-overridable constants set by the old tests handled explicitly? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK027 Are missing-required-key and missing-optional-key planted cases both required? [Coverage, Spec §FR-006, contracts check block 5]

## Non-Functional, Dependencies and Constraints

- [x] CHK028 Is the owner's registration freeze (frozen.json, pinned files, deviation-log rows, validated_methods.json, E39 controls, stored-fact-map.json, r6 manifest, taxonomy) stated with a check? [Constraint, Spec §FR-014]
- [x] CHK029 Is the Qt guard for Qt-dependent parts stated, and is the fixture-fed test free of Qt targets? [Constraint, Spec §FR-015]
- [x] CHK030 Is the old-test-as-oracle rule (delete only with proof in the same change) stated? [Constraint, Spec §FR-013]
- [x] CHK031 Are estimates given per entry and the rule-7 split trigger named? [Constraint, Spec §FR-019]
- [x] CHK032 Are offline, no-provider, Qt-free core and no-product-source constraints stated? [Constraint, Spec §FR-018]
- [x] CHK033 Are emitter citations not yet verified marked and given a re-verification route that avoids editing the gated spec? [Assumption, Spec §FR-006]

## Lead rulings

- [x] CHK034 Is the E48 rule (load_stored unchanged by hash plus a residual-Python list with reasons) stated with a check? [Completeness, Spec §US3-3, research R8]
- [x] CHK035 Is the E49 rule (n=300 reduced, fuzz seeds off every registered list) stated with a check and a definition of "registered seed list"? [Clarity, Spec §US3-4, Clarifications]
- [x] CHK036 Are the M5 rules (planted raise, registered mode refusing every override including input seeds, test-mode overrides written into result and manifest) stated for the entries they apply to? [Completeness, Spec §US3-5]
- [x] CHK037 Are the E39 C29 item 3 (3 zero pairs) and C35 (E32 with reason mixed, without reason not_run) plants stated, with the wait rule if the chores are late? [Completeness, Spec §US3-2, Clarifications]

## Notes

- Items are evaluated against spec.md, plan.md and contracts/ right after generation (lesson 2026-12-03).

## Review 2026-12-07 (feature agent, before analyze)

All 37 items evaluated against spec.md, plan.md, research.md and contracts/. Fixed before ticking: CHK036 (the M5
override refusal was stated for E50 only; E39, E56 and E58 now each carry a planted registered-mode refusal and the
test-mode recording is stated for E50 and E39; SC-003, plan, data model and contract counts updated to 10 ruling plants),
CHK002 (E56 refinement inner keys had no class: now required when refinement is present, from the old TypeError path;
E58 metrics `values` wording made unambiguous: required on exit 0, the `{}` default only on the nonzero-exit path).
Timeouts checked against tests/r6/experiments.cmake on main (CHK017). 37/37 met.
