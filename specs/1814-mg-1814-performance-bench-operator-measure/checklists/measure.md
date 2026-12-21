# Measure Requirements Quality Checklist: Bench three numbers (MG-1814 AC-1)

**Purpose**: Review the requirement quality of the three separate numbers, their budgets, the non-flaky test and the split
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 - Are all three numbers named with what each one times (start and end point)? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 - Is a budget stated for each of the three numbers, with its statistic? [Completeness, Spec §FR-002..FR-004]
- [x] CHK003 - Is the "large real-size project" defined by size (bars, tracks) and origin? [Completeness, Spec §Assumptions]
- [x] CHK004 - Are the percentiles of the edit number listed explicitly, with the rank method? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 - Is "one edit" defined precisely (which note, which change, what counts as playable output)? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is within_budget defined as a comparison of the named statistic with the budget? [Clarity, Spec §FR-005]
- [x] CHK007 - Are budgets stated as uncalibrated targets rather than pass/fail thresholds? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK008 - Is the "no combined number" rule consistent across the story, FR-005 and SC-002? [Consistency]
- [x] CHK009 - Is the failure handling consistent with the existing grid stage failures (failed_stages, outcome)? [Consistency, Spec §FR-006]
- [x] CHK010 - Is the schema change additive, so earlier reports stay valid? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK011 - Can every acceptance scenario be checked from the report's recorded fields alone, without timing assertions? [Measurability, Spec §SC-003]
- [x] CHK012 - Is the test's time bound (under 60 s) stated? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [x] CHK013 - Is a non-Release build covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Is a failing step covered? [Coverage, Spec §US1 scenario 5]
- [x] CHK015 - Is the merged (invocation-level) summary's treatment stated? [Coverage, Spec §Clarifications]

## Scope and Split

- [x] CHK016 - Are the out-of-scope ACs listed with a proposed split and reason (GUI, device, render)? [Traceability, Spec §Scope]
