# Conversion Requirements Checklist: MG-977 entry tests e63, e57, e52, e31, e03, e64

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
- [x] CHK005 Are all residual baseline sites plus the extra sites listed per entry with a disposition (E52 17, E03 11, E57 2, E64 2, E63 1, E31 1)? [Completeness, Spec §FR-012, Entry annex]
- [x] CHK006 Are the planted-case counts per entry stated so "unchanged" can be checked (42 in total)? [Completeness, Spec §FR-005, SC-003]
- [x] CHK007 Are the T3 pinned behaviours of each entry, including the E31 B=C not_estimable check, named? [Completeness, Spec §US3, FR-011]
- [x] CHK008 Is a "when implementable" line naming M2, M3, HA, HB, HC and the relevant chores present? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK009 Is "fixture-fed" defined in terms of a manifest with path, sha256, class and refusal of unlisted or mismatching files? [Clarity, Spec §FR-002]
- [x] CHK010 Is the OK-line rule stated with the exact OK text, the FAIL line form and the CTest pass and fail patterns? [Clarity, Spec §FR-008]
- [x] CHK011 Is the allowed input set (D, S, P, I) defined, including what an I intermediate may and may not be? [Clarity, Spec §FR-003, FR-004, Clarifications]
- [x] CHK012 Is the `@HOLDOUT@` token rule specific about where the path is built and what replaces it? [Clarity, Spec §FR-004, contracts/fixtures.md]
- [x] CHK013 Is the declared difference of the raise record (type name only) stated precisely? [Clarity, Spec §FR-007, Clarifications]
- [x] CHK014 Are "unneeded" dispositions restricted to named mechanisms (override file, planted input, moved logic's C++ test, speed only)? [Clarity, Spec §FR-012]
- [x] CHK015 Is the E52 BAR_P0 residual describe check specified with the constant it reads and its source? [Clarity, Spec §Clarifications, Entry annex E52]

## Requirement Consistency

- [x] CHK016 Do the dry-run split (FR-015), the declared property changes (FR-016) and the T2 name rule (FR-010) agree, including the six new `_dry_run` names? [Consistency]
- [x] CHK017 Are the timeouts and processor counts in the contract the same as on main (E03 1200 with PROCESSORS 2)? [Consistency, contracts/converted-tests.md, plan Technical Context]
- [x] CHK018 Do the annex dispositions agree with the clarification on speed-only sets? [Consistency, Spec §Entry annex]
- [x] CHK019 Is the T1 allow-list in the contract consistent with FR-009 (no entry analysis, no statistics module)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK020 Are the success criteria countable (sites per entry, planted cases, refusals, zero-violation counts)? [Measurability, Spec §SC-001..SC-007]
- [x] CHK021 Is the mutation-run acceptance defined as old and new both failing on every case and both passing on the baseline? [Measurability, Spec §US5, SC-003]

## Scenario and Edge Case Coverage

- [x] CHK022 Are the five O10 refusals and the extra/reordered call specified per entry? [Coverage, Spec §FR-002, US2]
- [x] CHK023 Are the loop entries' per-step feeding rules specified (E64 per-song steps, E57 random-plan attempts)? [Coverage, Spec §FR-017]
- [x] CHK024 Is the E63 stand-in input handled with a named allowed source? [Edge Case, Spec §Edge Cases]
- [x] CHK025 Is the E31 album-links case (no studio command, planted-only fixtures) stated explicitly? [Edge Case, Spec §Edge Cases, research]
- [x] CHK026 Are non-overridable constants set by the old tests handled explicitly? [Edge Case, Spec §Edge Cases, Clarifications]
- [x] CHK027 Are missing-required-key and missing-optional-key planted cases both required? [Coverage, Spec §FR-006, contracts check block 5]

## Non-Functional, Dependencies and Constraints

- [x] CHK028 Is the owner's registration freeze (frozen.json, pinned files, deviation-log rows, prompt_attributes.json, holdout_attributes.json, protocol prompt files, tests/fixtures/r6/manifest.json) stated with a check? [Constraint, Spec §FR-014]
- [x] CHK029 Is the Qt guard for Qt-dependent parts stated, and is the fixture-fed test free of Qt targets? [Constraint, Spec §FR-015]
- [x] CHK030 Is the old-test-as-oracle rule (delete only with proof in the same change) stated? [Constraint, Spec §FR-013]
- [x] CHK031 Are estimates given per entry and the rule-7 split trigger named? [Constraint, Spec §FR-019]
- [x] CHK032 Are offline, no-provider, Qt-free core and no-product-source constraints stated? [Constraint, Spec §FR-018]
- [x] CHK033 Are emitter citations not yet verified marked and given a re-verification route that avoids editing the gated spec? [Assumption, Spec §FR-006]

## Notes

- Items are evaluated against spec.md, plan.md and contracts/ right after generation (lesson 2026-12-03).

## Review 2026-12-07 (feature agent, before analyze)

All 33 items evaluated against spec.md, plan.md and contracts/. Fixed before ticking: CHK026 (no general rule for
constants the old tests set but cannot be overridden; an Edge Cases bullet now names E52 BAR_P0 and E31 TRACKS and their
mechanisms), CHK027 (contract check block 5 did not require the missing-optional-key case; it now names both cases), and
CHK028 (FR-014 named "the protocol prompt files" without paths and quickstart step 7 did not diff them; both now name
docs/lab/engineering/protocol/prompts/tuning.json and holdout.json). Timeouts and PROCESSORS checked against
tests/r6/experiments.cmake on main (CHK017). 33/33 met.

## Review 2026-12-08 (implement on merged helpers)

- [x] CHK034 Is the source of every planted run folder (built at test time, not captured) defined, including call order and run files? [Completeness, Spec Clarifications 2026-12-08, Plan Update 2026-12-08]
- [x] CHK035 Is the expected-value rule for a constant the test cannot override stated, with the map row kind that records it? [Clarity, Spec Clarifications 2026-12-08]
- [x] CHK036 Is the disposition of old checks on step-list behaviour (call order, keep_song, argv) defined with a named replacing mechanism? [Coverage, Spec Clarifications 2026-12-08]
- [x] CHK037 Is the handling of old test files imported by research.r7_equiv_eNN harnesses stated without contradicting FR-013's deletion rule? [Consistency, Spec Divergence note]
- [x] CHK038 Is the dependency on the pending MG-970 recorded with a park rule for any task that needs it? [Dependency, Spec Divergence note]
