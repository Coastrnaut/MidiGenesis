# Requirements Quality Checklist: Kit definitions (MG-1042)

**Purpose**: Unit tests for the MG-1042 requirements (schema strictness, versions and migration, no-docs proof,
successor mapping, bounds and ids, dependency seams) before tasks and analyze.
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code exists.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 Is every field of `mg.kit.definition/1` listed with required/optional status and type? [Completeness, Spec §FR-001, data-model]
- [ ] CHK002 Is the full closed set of refusal codes listed, including those added by clarification? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the contents of the operation catalog and brief-set catalog defined, including who produces the real catalog? [Completeness, Spec §FR-005, §FR-006]
- [ ] CHK004 Is the legacy entry form that `kit migrate` reads named exactly, with every legacy field and its disposition? [Completeness, Spec §FR-009]
- [ ] CHK005 Are the fields of the successor record specified, including registry and entry hashes? [Completeness, Spec §FR-012]
- [ ] CHK006 Is the relation between the human-readable schema document and the validator's field table specified so the two cannot drift? [Gap]

## Requirement Clarity

- [ ] CHK007 Is "simple id" defined by an exact character set, length and forbidden sequences? [Clarity, Spec §FR-003]
- [ ] CHK008 Is the money format (decimal string, maximum decimals, zero rule per mode) unambiguous? [Clarity, Spec §FR-015]
- [ ] CHK009 Is "canonical form" defined (key order, separators, line ending) so the sha256 is reproducible? [Clarity, Spec §FR-007]
- [ ] CHK010 Is "the first fault in document order" defined for the reported field path? [Clarity, Spec §FR-002]
- [ ] CHK011 Are the text bounds for `question` and other strings stated in the spec, not only in the data model? [Clarity, Spec §FR-016]

## Requirement Consistency

- [ ] CHK012 Do the clarification answers (cross-file duplicate ids, `--trace-opens`, required differences file) appear in the FRs without contradiction? [Consistency, Spec §Clarifications]
- [ ] CHK013 Are the mode/budget rules consistent between FR-015, the edge cases and the data model? [Consistency]
- [ ] CHK014 Is the statement that a definition never grants authorization consistent across spec, plan and contract? [Consistency, Spec §FR-015]

## Acceptance Criteria Quality

- [ ] CHK015 Does each of R8F29-AC01, AC04, AC05 and AC06 map to at least one numbered success criterion with a count? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK016 Is the number of planted invalid definitions stated and tied to named codes? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK017 Are requirements defined for a malformed or unreadable legacy registry file? [Edge Case, Gap]
- [ ] CHK018 Is scaffold behaviour defined when the operation catalog lists fewer than two operations or the brief-set catalog is empty? [Edge Case, Gap]
- [ ] CHK019 Are refusals defined for an existing output file for every writing command? [Coverage, Spec §FR-013, §FR-014]
- [ ] CHK020 Are encoding, size, depth and duplicate-key edge cases specified with codes? [Coverage, Spec §Edge Cases, §FR-016]

## Non-Functional Requirements

- [ ] CHK021 Are Qt-free, network-free and no-process constraints stated for every kit command? [Non-Functional, Spec §FR-014, §FR-017]
- [ ] CHK022 Is cross-platform byte identity of the canonical output stated as a requirement? [Non-Functional, Spec §FR-007]
- [ ] CHK023 Is it stated that tests use only planted fixtures and never `out/` or the holdout? [Non-Functional, Spec §FR-018]

## Dependencies and Assumptions

- [ ] CHK024 Are the predecessor seams (MG-1022 scan list, MG-1023 errors, MG-1024 JSON, MG-1032 ids, MG-1043 catalog) each named with what this feature takes from them? [Dependency, Spec §FR-011, §FR-017, Assumptions]
- [ ] CHK025 Is the S9 shared-file write order and the read-only status of RC1 runner files documented? [Dependency, Plan §Structure Decision, Spec §Out of Scope]
