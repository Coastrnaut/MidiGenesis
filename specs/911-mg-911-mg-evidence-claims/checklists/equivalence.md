# Equivalence and requirements-quality checklist: mg_evidence claims and tables (MG-911)

**Purpose**: Unit tests for the requirements of the claims, tables and drift port (equivalence-checklist row O8)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
`/speckit-implement` reads these markers and does not change them.

## Requirement Completeness

- [x] CHK001 - Is every ported evidence.py function (family_table, claim_table, claim_table_md, table_specs, table_rows, render_value, table_fragment, table_numbers, drift_check) covered by a named command and requirement? [Completeness, Spec §FR-001..FR-007]
- [x] CHK002 - Are the written files and their default locations listed for each command? [Completeness, Spec §FR-001, §FR-003, §FR-006, Clarifications]
- [x] CHK003 - Is the full list of read-only inputs (multiplicity registry, frozen.json, rules, experiments file, inventory, results, manuscript) stated? [Completeness, Spec §FR-005]
- [x] CHK004 - Are result schemas named for all four commands? [Completeness, Spec §FR-008, Contract]

## Requirement Clarity

- [x] CHK005 - Is the JSON form of family-table.json and claim-table.json (Python `dumps`, ASCII escaped) stated? [Clarity, Spec §FR-010, Research D5]
- [x] CHK006 - Is the treatment of not_run, not_estimable and missing members (p = 1, named, run = false) unambiguous? [Clarity, Spec §FR-001]
- [x] CHK007 - Are the rounding rules (half-even on the shortest decimal, `< 0.001`, `-`, `%.6g`) stated precisely? [Clarity, Spec §US2, Clarifications]
- [x] CHK008 - Is the entry order (experiments-file order, not sorted) stated for members, entries and tables "all"? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is "the multiplicity registry is read only" consistent between the input, FR-005, SC-004 and the clarification that no command reads it? [Consistency]
- [x] CHK010 - Do the contract's refusal codes match the acceptance scenarios and FR-004/FR-006/FR-007? [Consistency, Contract]
- [x] CHK011 - Is the Holm reuse (FR-002) consistent with the plan's dependency list (no second implementation)? [Consistency, Plan]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-003 countable (families, specs, refusal kinds, manuscript edits)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK013 - Is the read-only proof (hash before and after) measurable? [Measurability, Spec §SC-004]

## Scenario Coverage

- [x] CHK014 - Is O8's planted case "a manuscript number that differs from its fragment" an acceptance scenario? [Coverage, Spec §US3-2]
- [x] CHK015 - Are all five after-statuses of rule R2 and the round-level count covered by scenarios? [Coverage, Spec §US1-2]
- [x] CHK016 - Are the release cases of O8 (missing or altered release file) assigned to another feature? [Coverage, Spec Input]

## Edge Case Coverage

- [x] CHK017 - Are a support predicate without a Holm bound, unknown reasons, CRLF manuscripts and exact half ties addressed? [Edge Case, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK018 - Are no-Qt, no-network and no-process constraints stated? [Non-Functional, Spec §FR-011]
- [x] CHK019 - Is the no-peek input rule (synthetic roots only) stated? [Non-Functional, Spec Assumptions, §FR-009]

## Dependencies & Assumptions

- [x] CHK020 - Is the dependency on MG-912's registry build and G1's merge stated with the implementation order? [Dependency, Spec Assumptions]
