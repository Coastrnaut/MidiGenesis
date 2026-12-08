# Conversion Requirements Checklist: MG-982 entry-test conversion (e34, e35, e36, e41, e46, e65)

**Purpose**: Unit tests for the requirements of this conversion: T1-T4, row O10, section 5.5, conditions 5 and 10, the
registration freeze and the rulings that bind these entries (E34 identical/different-only captures, E35 C37 per-cell
coverage, E46 slope tolerance, E65 BRIEFS not overridable, the route stage, never registered mode).
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is the subject of each converted file named, including the route and full stages and E65's steps? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 Are the old assertion counts per file and the counting rule stated? [Completeness, Spec §FR-003]
- [x] CHK003 Are the five O10 refusals plus extra and reordered calls required for every entry? [Completeness, Spec §FR-006, §US2]
- [x] CHK004 Is condition 5 (required matches and old-raise unit class) stated? [Completeness, Spec §FR-014]
- [x] CHK005 Is condition 10 stated, with the contract's optional keys named for the entries that have them? [Completeness, Spec §FR-013, §Edge Cases]
- [x] CHK006 Is the registration freeze stated, naming the analysis files and the E34 injection corpus? [Completeness, Spec §FR-017]
- [x] CHK007 Is the old-file-as-oracle rule stated? [Completeness, Spec §FR-015]
- [x] CHK008 Is a "when implementable" line present, naming M8, HA, HB, HC, C37 and MG-980/981? [Completeness, Spec §When implementable]
- [x] CHK009 Is an estimate stated, with the split rule applied? [Completeness, Spec §Estimate]
- [x] CHK010 Are the old "no network or process module imported" source checks given a disposition so no assertion is dropped? [Gap, Spec §FR-003, §FR-008]

## Requirement Clarity

- [x] CHK011 Is the OK-line rule (pass expression kept, OK line after every check, FAIL expression, planted failing cases) stated? [Clarity, Spec §FR-010, §FR-011]
- [x] CHK012 Is the E34 capture rule (source corpus, never registered mode, identical/different only, no counts, hashes only in out/) stated? [Clarity, Spec §FR-019, §Clarifications]
- [x] CHK013 Are the E35 C37 cell states (not_applicable, incomplete, fuzzed) defined unambiguously? [Clarity, Spec §FR-020]
- [x] CHK014 Is the E46 tolerance quantified (byte-identical, else Track B <= 4 ULP named per field, verdict exact)? [Clarity, Spec §Clarifications, §FR-014]
- [x] CHK015 Is the E65 BRIEFS handling specified for both the analysis cases and the dry run, with a fallback? [Clarity, Spec §Clarifications, §Edge Cases]
- [x] CHK016 Are the route-stage answers specified per entry? [Clarity, Spec §US1-2]

## Requirement Consistency

- [x] CHK017 Are the timeouts in FR-010 consistent with tests/r6/experiments.cmake (e34 300, e35 900, e36 600, e41 600, e46 600, e65 300)? [Consistency, Spec §FR-010]
- [x] CHK018 Do the baseline and scan sites (e65 1 baseline; 24 scan names) match the residual baseline and plan section 8.5? [Consistency, Spec §FR-008, §US3]
- [x] CHK019 Is the override list in FR-009 consistent with the MG-949 describe output (E65 SEED only, BRIEFS not)? [Consistency, Spec §FR-009]
- [x] CHK020 Is the Qt-dependency rule consistent across all six entries? [Consistency, Spec §FR-016, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK021 Are the success criteria measurable (165 mapped sites, planted counts, refusals, zero registered fixtures, zero registered-mode runs, zero frozen bytes changed)? [Measurability, Spec §SC-002..SC-005]
- [x] CHK022 Does SC-001 match the plan of record's ctest regex? [Measurability, Spec §SC-001]

## Scenario Coverage

- [x] CHK023 Does each binding have an acceptance scenario (E34, E35, E36, E41, E46, E65)? [Coverage, Spec §US4, §FR-012]
- [x] CHK024 Is the case where C37 is missing at implement covered without blocking the other entries? [Coverage, Spec §Clarifications]

## Edge Case Coverage

- [x] CHK025 Are the planted-copy dry runs, the stale fixture case and the I-class rule addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK026 Is the residual-until-removal rule for internal calls and source checks addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK027 Are no-provider, no network, no product-source change and Qt-free core stated? [Non-Functional, Spec §FR-018]
- [x] CHK028 Is the run-time expectation reported only, never a pass condition? [Non-Functional, Spec §SC-007, §Clarifications]

## Dependencies & Assumptions

- [x] CHK029 Are contract assumptions (overrides, steps) documented with the residual fallback? [Assumption, Spec §Assumptions]
- [x] CHK030 Is T1 oracle independence stated, with the E46 slope expected values hand-written? [Dependency, Spec §FR-001]

## Notes

- Evaluated by the feature agent before analyze (CLAUDE.md lesson 2026-12-03).
- Evaluation 2026-12-07 (feature agent, before analyze): 30/30 met after four spec fixes: CHK010 (FR-008 now keeps the
  `analysis.py` source checks as residual source checks), CHK016 (US1-2 adds the release-configuration route answer of
  E36, E41, E46), CHK026 (the residual-until-removal edge case covers source checks), CHK030 (US4-5 states the E46
  expected slopes are hand-written constants).
