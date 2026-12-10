# Baseline Requirements Quality Checklist: MG-1009

**Purpose**: Unit tests for the requirements of the repeatable baseline, timing summary and coverage denominator
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the requirement-quality criterion is met, not that code is done.

## Repeatability and build identity

- [x] CHK001 Are the development cases (presets, seed, options) named exactly, so two people would generate the same files? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK002 Is "build identity" defined with the exact fields that make two records the same build? [Clarity, Spec §FR-004]
- [x] CHK003 Is the outcome of comparing records from different builds specified, including that no case is called equal? [Completeness, Spec §FR-005, US1/AC2]
- [x] CHK004 Are the per-case statuses (`match`, `mismatch`, `failed`) and their exit consequences defined? [Completeness, Spec §FR-003, US1/AC4]
- [x] CHK005 Is it stated where the baseline record is kept and whether it is committed? [Gap, Clarifications]

## Independent reader

- [x] CHK006 Does the spec require event comparison through a reader independent of the product, and name it? [Completeness, Spec §FR-003]
- [x] CHK007 Is the behaviour defined when the independent reader cannot read a generated file? [Edge Case, Spec §Edge Cases]

## Timing grouping, exclusions and refusals

- [x] CHK008 Is the grouping key listed completely (host, preset, configuration, jobs, kind, step)? [Clarity, Spec §FR-007]
- [x] CHK009 Are all three exclusion reasons (not comparable, stale, failed including null exit) specified with their texts? [Completeness, Spec §FR-008, Edge Cases]
- [x] CHK010 Are the refusal fields for a comparison listed, including the test-set rule for list/test kinds? [Completeness, Spec §FR-009]
- [x] CHK011 Is the exit status of a refused comparison specified, so a refusal cannot be read as a pass? [Gap, Spec §FR-009]
- [x] CHK012 Is the treatment of a group present on only one side of a comparison specified? [Gap, Edge Case]
- [x] CHK013 Are input errors (invalid JSON, wrong schema, missing field, duplicate manifest) specified with one exit code? [Completeness, Spec §FR-006]

## Sample minimums and statistics

- [x] CHK014 Are the minimum sample counts per kind quantified and the consequence of falling short defined? [Measurability, Spec §FR-010]
- [x] CHK015 Is the median defined for an even count and for an empty group? [Clarity, Spec §Edge Cases]
- [x] CHK016 Is the number format of seconds and ratios, and the zero-baseline case, specified? [Clarity, Spec §FR-010]

## Coverage outcome mapping and invariant

- [x] CHK017 Is each JUnit state mapped to exactly one outcome, and is "not run" distinguished from "skipped"? [Clarity, Spec §FR-011]
- [x] CHK018 Is the invariant registered = passed + failed + skipped + not run stated as a measurable outcome? [Measurability, Spec §SC-004]
- [x] CHK019 Are critical-test counts and the listing of non-passing critical tests required? [Completeness, Spec §FR-012]
- [x] CHK020 Is the defect for a result not in the catalog, and for a duplicated result, specified? [Completeness, Spec §FR-013, Edge Cases]

## Mutation map and deferrals

- [x] CHK021 Are the mutation map format and the `covered` / `not covered` rule defined? [Clarity, Spec §FR-014]
- [x] CHK022 Are measured branch coverage and planted-fault runs explicitly deferred to F24 and kept out of any claim? [Completeness, Spec §FR-015]

## Run rules, privacy and determinism

- [x] CHK023 Is the paid-window rule (no product timing samples now; planted manifests only) stated as a requirement? [Completeness, Spec §FR-017]
- [x] CHK024 Are offline, no-provider and no-holdout rules stated for the baseline generation? [Completeness, Spec §FR-001, FR-002]
- [x] CHK025 Are determinism (byte-identical reruns) and the absence of checkout paths and host names required and measurable? [Measurability, Spec §FR-016, SC-006]
- [x] CHK026 Is the review sign-off rule (Q-R8-2: needs-review rows counted, not signed off) consistent between the denominator and MG-1007? [Consistency, Spec §Edge Cases]

## Notes

- Evaluated in the same autonomous run; spec fixes recorded below.
- CHK011, CHK012: fixed in spec FR-009 (refused comparison exits 1; one-sided groups reported with no ratio); every other item met as written.
