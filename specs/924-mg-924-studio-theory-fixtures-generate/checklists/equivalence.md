# Equivalence and CLI Contract Checklist: studio theory fixtures generate (MG-924)

**Purpose**: Unit tests for the requirements of the C++ port (byte identity, independence, determinism, catalog and
exit codes, test inputs) before analyze and implement
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the reference for byte identity named for both splits (committed dev files, manifest dev and test hashes)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all parts of the generator that decide bytes enumerated, so none is left in Python? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is every result field of the command specified, including the verdict field? [Completeness, Spec §FR-007]
- [ ] CHK004 - Are the exit codes and error codes specified for every failure mode (usage, missing output folder, missing definitions, existing output, search exhausted)? [Completeness, Spec §FR-009, §FR-011]
- [ ] CHK005 - Is the evidence log that records the byte-identity comparison named? [Gap]

## Requirement Clarity

- [ ] CHK006 - Is "byte-identical" defined without tolerance (a different byte is a defect, not a new version)? [Clarity, Spec §Input, §FR-002]
- [ ] CHK007 - Is the seed rule stated precisely (family, offsets, per-item index)? [Clarity, Spec §FR-004]
- [ ] CHK008 - Is the set hash defined precisely enough to recompute it independently? [Clarity, Spec §Key Entities]
- [ ] CHK009 - Is the `--overwrite` behaviour unambiguous about files not produced by the run? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK010 - Do the usage error codes in the user story, FR-009 and the contract agree? [Consistency, Spec §US4, §FR-009]
- [ ] CHK011 - Do the file counts in the edge cases, success criteria and data model agree (1,605 dev, 36,264 test files, 40 groups)? [Consistency, Spec §SC-001, §SC-002]
- [ ] CHK012 - Is the definitions-sha source consistent between FR-011, the assumptions and the clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Is every success criterion measurable by a mechanical comparison or a named CTest? [Measurability, Spec §SC-001..005]
- [ ] CHK014 - Does the acceptance include a planted failure so the comparison is not vacuous? [Acceptance Criteria, Spec §US2]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are rejection and restart paths of the search covered with their observable result (counts in labels, internal error past the limit)? [Coverage, Spec §Edge Cases]
- [ ] CHK016 - Is dry-run behaviour specified (computed, nothing written)? [Coverage, Spec §US4]
- [ ] CHK017 - Is determinism across thread counts and repeated runs specified? [Coverage, Spec §FR-012, §SC-003]

## Non-Functional, Independence and Inputs

- [ ] CHK018 - Is generator independence from the product checker, key estimator and cadence/voice-leading code stated with the test that enforces it? [Completeness, Spec §FR-005, §US3]
- [ ] CHK019 - Is the Qt-free mg_core constraint stated? [Completeness, Spec §FR-006]
- [ ] CHK020 - Are the allowed test inputs restricted to dev, synthetic, planted and regenerated test-split data, excluding registered inputs and the holdout? [Coverage, Spec §FR-010]
- [ ] CHK021 - Is the absence of clock, host and absolute path in the result stated as a requirement? [Completeness, Spec §FR-007, §SC-003]
- [ ] CHK022 - Is a performance target given for the large split? [Non-Functional, Spec §SC-005]

## Dependencies and Assumptions

- [ ] CHK023 - Is the dependency on G5b's governance test documented with what happens if it is not on main? [Dependency, Spec §Assumptions]
- [ ] CHK024 - Is the choice of the frozen fixture writers over the product exporter justified? [Assumption, Spec §Assumptions]

## Notes

- Evaluated after generation by the group agent (CLAUDE.md: checklists are ticked before analyze); items not met lead
  to spec or plan fixes first.
