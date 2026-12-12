# Offline-Safety, Privacy and Equivalence Checklist: Native offline `mg_evidence sources check` (MG-1017)

**Purpose**: Validate that the requirements for the native sources check are complete, clear and consistent on
offline safety, privacy, rule fidelity and equivalence before implementation.
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean
implementation is complete. `/speckit-implement` reads these markers and does not change them.

Defaults taken (autonomous run): depth Standard; audience reviewer; focus offline/privacy and equivalence.

## Offline Safety

- [x] CHK001 Is "no network" stated as both a link-time property and a run-time property, each with a named test? [Completeness, Spec §FR-009, US1 AS4, contract]
- [x] CHK002 Is the cache check's behaviour without a cache folder specified as report-only, with no fetch? [Clarity, Spec §FR-005, Edge Cases]
- [x] CHK003 Are the files the command may read and the only place it may write listed? [Completeness, contract]
- [x] CHK004 Is the refusal of an output folder inside the paper folder specified with its exit code? [Edge Case, Spec §Edge Cases]

## Privacy

- [x] CHK005 Are the redaction patterns listed concretely enough that two reviewers would agree on a match? [Clarity, Spec §Clarifications, FR-007]
- [x] CHK006 Is the exemption for sha256 values defined so hashes are not redacted and secrets are not exempted by name alone? [Clarity, research R4]
- [x] CHK007 Does the spec require redaction to apply to every output (envelope, json file, md view)? [Coverage, Spec §US4 AS1, FR-007]
- [x] CHK008 Is the non-public default's path rule (relative to the paper folder) specified? [Completeness, Spec §US4 AS2]

## Rule-as-Data Fidelity

- [x] CHK009 Are all three rule functions (countable, norm_key, review_order) and the verdict map defined as data fields? [Completeness, data-model.md, research R2]
- [x] CHK010 Is the extra full-text access condition of citations.py captured in the rule, not left implicit? [Consistency, research R2]
- [x] CHK011 Is the rule version recorded in every result so a mismatch can be detected? [Traceability, Spec §Clarifications, US5 AS2]

## Equivalence and Historical Non-Alteration

- [x] CHK012 Is the equivalence comparison defined per check (what counts as the same finding)? [Clarity, Spec §US5, research R5]
- [x] CHK013 Is it explicit that historical goldens and citations.py stay unchanged and a difference is reported, not fixed? [Completeness, Spec §FR-010, FR-012]
- [x] CHK014 Is the behaviour when Python is unavailable for the equivalence test specified? [Edge Case, research R5]
- [x] CHK015 Are std::regex porting risks named with a guarding test? [Assumption, research R3]

## Table and Claims

- [x] CHK016 Is "denominator includes failures" defined with the exact verdict classes counted? [Clarity, Spec §US2, FR-004]
- [x] CHK017 Is the hand dataset's composition specified so its golden can be written by hand? [Measurability, Spec §US2 AS1]
- [x] CHK018 Are claim-map statuses and the limitation handling defined, including the absent-limitation case? [Completeness, Spec §FR-006, US3]
- [x] CHK019 Is `outcome` defined in terms of the check statuses? [Clarity, data-model.md]

## Boundaries and Dependencies

- [x] CHK020 Is the research boundary explicit (no docs/lab/paper edit; dispositions are data research may change)? [Constraint, Spec §FR-012, Clarifications]
- [x] CHK021 Is the MG-1013 gating of implementation stated in spec and plan? [Dependency, Spec §Assumptions, plan]
- [x] CHK022 Are the AC04 disposition values and the "no quota conversion" rule stated? [Completeness, Spec §US6]
- [x] CHK023 Is every acceptance reference AC01..AC06 mapped to one named test? [Traceability, contract]
- [x] CHK024 Are error exit codes and envelope error-code prefixes specified for io and parse failures? [Completeness, contract, Spec §Edge Cases]
- [x] CHK025 Are the success criteria all countable? [Measurability, Spec §SC]

## Notes

- Reviewed 2026-12-09 (feature agent, autonomous run) against spec.md, plan.md, research.md, data-model.md and
  contracts/sources-check.md.
- Fixed in the spec during review: CHK001 (FR-009 names the no-network test, the run-time consequence and the
  existing configure guard), CHK006 (FR-007 limits the sha256 exemption to 64 lowercase hex values in a sha256 field).
- All 25 items pass after those fixes.
