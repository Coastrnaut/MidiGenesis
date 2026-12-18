# Requirements Quality Checklist: MG-3683 calibration and versioning

**Purpose**: Unit tests for the requirements of the industrial v2 profile (migration, determinism, privacy, refusals,
versioning)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean implementation
is done. Reviewed by the feature agent under the autonomous run (lead decision).

## Requirement Completeness

- [x] CHK001 - Is the v1 byte-identity requirement stated for every built-in profile, not only industrial? [Completeness, Spec §SC-001, US2]
- [x] CHK002 - Are all three calibration outputs and their contents specified? [Completeness, Spec §FR-001, §FR-004..FR-007]
- [x] CHK003 - Are the inputs whose hashes the profile records listed? [Completeness, Spec §FR-006]
- [x] CHK004 - Is the treatment of titles without a known lead specified? [Completeness, Spec §FR-003]
- [x] CHK005 - Are the CHART consumers that must name the profile version identified? [Completeness, Spec §FR-011]
- [x] CHK006 - Is the behaviour of every other consumer of per-term scores (suggest, headroom) specified for banded profiles? [Completeness, Spec §FR-012, §FR-012a]

## Requirement Clarity

- [x] CHK007 - Is the band formula given exactly, including the scale floor? [Clarity, Spec §FR-010, Clarifications]
- [x] CHK008 - Is the quantile definition fixed so hand checks are unique? [Clarity, Spec §FR-004]
- [x] CHK009 - Is the split rule fully determined by seed and names? [Clarity, Spec §FR-002]
- [x] CHK010 - Is "unknown on more than half" defined against the calibration split, not the whole set? [Clarity, Spec §FR-004]
- [x] CHK011 - Is the profile version string defined for both built-in and resource profiles? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK012 - Is the freeze state kept out of the hashed file consistently across spec, assumptions and data model? [Consistency, Spec §FR-006, Assumptions, data-model.md]
- [x] CHK013 - Do the refusal code in the contract and the message in FR-012 agree? [Consistency, contracts/weight-profile.md]
- [x] CHK014 - Is `industrial` consistently v1 and `industrial-v2` only by name across spec, plan and contracts? [Consistency, Spec §FR-009]

## Acceptance Criteria Quality

- [x] CHK015 - Is reproducibility measurable (byte-identical outputs, 1e-12 for hand values)? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK016 - Is the coverage of the 200 titles in the split measurable? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK017 - Are unreadable charts, duplicate titles, zero IQR and unknown terms covered? [Coverage, Spec §Edge Cases]
- [x] CHK018 - Is the existing-output case for the command specified? [Coverage, contracts/calibrate-cli.md]
- [x] CHK019 - Is a malformed profile document's failure mode specified (no silent fallback)? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, offline)

- [x] CHK020 - Is it stated that no private chart, MIDI or Music file is committed, only derived numbers and hashes? [Privacy, Spec §FR-013, §SC-006]
- [x] CHK021 - Is offline, provider-free, Qt-free operation required? [Constraint, Spec §FR-014]
- [x] CHK022 - Is the holdout path refusal specified for the new command? [Security, contracts/calibrate-cli.md]

## Dependencies and Assumptions

- [x] CHK023 - Are research's gameability gate and freeze signature marked out of scope with how they attach (by sha256)? [Assumption, Spec §Assumptions]
- [x] CHK024 - Is the dependency on the MG-3684 lead map and the full5 ruling recorded? [Dependency, Spec §Background, research.md]
- [x] CHK025 - Is the absence of R2 and pilot lists recorded with the rerun path? [Assumption, Spec §Clarifications]
