# Statistical Validity and Reproducibility Checklist: Statistics library validation

**Purpose**: Unit tests for the requirements of MG-721 (statistical validity of the reference checks and simulation,
reproducibility of generated files, runner enforcement)
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the complete id list stated once and is the id-to-function mapping documented for every id? [Completeness, Spec §FR-001, Assumptions]
- [ ] CHK002 - Are the five missing methods each specified with their alternatives (sidedness) and outputs? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the source of every reference value constrained (published example with citation, or the enumeration script)? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK004 - Are the simulation's data-generating models (proportion, shift, ICC parameterisation, cluster size, truth) specified? [Completeness, Spec Assumptions]
- [ ] CHK005 - Is the content of the generated methods file (fields per row, the min_clusters field, notes) specified? [Completeness, Spec §FR-011, Key Entities]
- [ ] CHK006 - Are evidence logs named (self-test and coverage evidence under .autonomy/evidence/MG-721/)? [Completeness, Gap]

## Requirement Clarity

- [ ] CHK007 - Are the tolerance classes defined as absolute values and assigned per method kind? [Clarity, Spec §FR-003, §FR-005]
- [ ] CHK008 - Is "smallest validated cluster count" defined unambiguously, including non-monotone coverage? [Clarity, Spec §FR-008, Clarifications]
- [ ] CHK009 - Is the check for resampled methods defined precisely (exact mass beyond each limit vs nominal tail)? [Clarity, Spec §FR-005]
- [ ] CHK010 - Is "miscalibrated" defined with a numeric threshold for the Wilson flag? [Clarity, Spec §FR-009]
- [ ] CHK011 - Is the seed derivation per replication specified so the record is reproducible? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK012 - Is the refusal reason text identical across FR-012, the user story scenarios and the contract? [Consistency, Spec §FR-012, US3]
- [ ] CHK013 - Do the not-validated functions listed in FR-013 agree with the clarification on the `tost` id? [Consistency, Spec §FR-013, Clarifications]
- [ ] CHK014 - Is the "ids equal VALIDATED_METHODS" rule stated consistently in FR-011, SC-002 and US3 scenario 4? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK015 - Does each named test map to stated acceptance scenarios and a ctest line? [Measurability, Spec §SC-006]
- [ ] CHK016 - Is the "generated, never hand-edited" rule made testable (byte-for-byte regeneration)? [Measurability, Spec §FR-011]
- [ ] CHK017 - Is the Monte Carlo SE formula stated so the summary is objectively checkable? [Measurability, US2]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are boundary inputs (k = 0, k = n, zero margins, pe = 1, n = 0, < 2 clusters) covered for the new methods? [Edge Case, Spec Edge Cases]
- [ ] CHK019 - Is the behaviour defined when a method fails its reference test (status, runner refusal, fallback)? [Exception Flow, Spec Edge Cases, Clarifications]
- [ ] CHK020 - Is the behaviour defined when the methods file is absent? [Exception Flow, Spec Edge Cases]
- [ ] CHK021 - Is the above-minimum control case for the cluster gate specified (not only the refusal)? [Coverage, US3]
- [ ] CHK022 - Is an undefined bootstrap within a simulation replication assigned an outcome? [Edge Case, Spec Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK023 - Are offline, zero-spend and no-provider constraints stated? [Non-Functional, Spec §FR-014]
- [ ] CHK024 - Is the worker-process limit (<= 4) stated and consistent with CLAUDE.md's helper-process rule? [Non-Functional, Spec §FR-007]
- [ ] CHK025 - Are test run-time bounds stated so the ctest never runs the full simulation? [Non-Functional, Gap]
- [ ] CHK026 - Is the independence of the enumeration script from the package stated as a checked requirement? [Dependency, Spec §FR-004]
- [ ] CHK027 - Are the predecessor features whose checks are re-run (MG-705 power, MG-714 labels) named? [Dependency, US1]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
