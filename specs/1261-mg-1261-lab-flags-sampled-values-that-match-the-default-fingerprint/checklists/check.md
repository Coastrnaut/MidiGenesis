# Check Requirements Checklist: Lab flags sampled values that match the default fingerprint

**Purpose**: Unit tests for the requirements of MG-1261 (flag rule, report fields, reproduction, planted defect)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Is the comparison partner of a sampled candidate fully defined (same strategy, role and seed, sample 0, valid)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the JSON field names and the count name specified? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the Markdown section title and its empty form ("None.") specified? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the check's exit codes and failure output specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "default" defined unambiguously (sample 0 = declared defaults, same seed)? [Clarity, Assumptions]
- [x] CHK006 - Is "same fingerprint" tied to a named fingerprint (MG-252 catalog fingerprint)? [Clarity, Assumptions]
- [x] CHK007 - Is it stated that the flag is information only and does not alter status or ranking? [Clarity, Spec §FR-004, Clarifications]

## Requirement Consistency

- [x] CHK008 - Do US1's scenarios (-002 vs -000, -003 vs -001) match the committed c03 fingerprints? [Consistency, Clarifications, Research]
- [x] CHK009 - Is FR-005 (regenerate committed reports) consistent with FR-004 (no ranking change) and SC-004? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Does the acceptance test name its CTest (`catalog.lab_no_effect`) and fixture (c03 brief)? [Measurability, Spec §US1]
- [x] CHK011 - Is the planted defect concrete (the replayed report with the flags removed)? [Measurability, Spec §US1 scenario 3]
- [x] CHK012 - Are negative expectations stated (no sample-0 flags, no flags on differing fingerprints)? [Measurability, Spec §US1 scenario 2, SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the case of a missing or failed default candidate (budget, refused) covered? [Edge Case]
- [x] CHK014 - Is the case of a sampled candidate that itself failed a check covered? [Edge Case]
- [x] CHK015 - Are strategies without sampled parameters covered? [Edge Case]

## Dependencies and Assumptions

- [x] CHK016 - Is the reason for same-seed-only matching (seed-limited strategies) recorded? [Assumption, Research]
- [x] CHK017 - Is the effect on committed reports and promoted presets stated (regenerated, still reproduce)? [Dependency, Spec §FR-005]
