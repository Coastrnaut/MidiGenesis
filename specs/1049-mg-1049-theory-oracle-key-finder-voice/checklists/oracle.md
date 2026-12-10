# Requirements Quality Checklist: Independent theory oracle, part a (MG-1049)

**Purpose**: Unit tests for the requirements of the native theory oracle (port independence, tables, output
compatibility, goldens per acceptance area, mutations, guard) before tasks and analyze
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer.

## Requirement Completeness

- [x] CHK001 Are R8F34-AC01..AC04 each mapped to named tests and golden kinds? [Completeness, Spec §User Stories, §FR-007]
- [x] CHK002 Is every rule id the oracle must implement listed, including version-2-only rules and bookkeeping? [Completeness, Spec §FR-003]
- [x] CHK003 Are the files the author must not read listed explicitly? [Completeness, Spec §FR-004]
- [x] CHK004 Are the protocol file's required contents defined (authorship, reads, not read, R2 case, shared derivations, retirement)? [Completeness, Spec §FR-006]
- [x] CHK005 Are the minimum golden counts per acceptance area stated and consistent with SC-001? [Completeness, Spec §FR-007, §SC-001]

## Requirement Clarity

- [x] CHK006 Is the source of every table (definitions section) named, and is copying from the Python file excluded? [Clarity, Spec §FR-005]
- [x] CHK007 Is the comparison rule for goldens (which fields, which tolerance, absent-rule assertions) unambiguous? [Clarity, Spec §FR-008]
- [x] CHK008 Is "intentional style not blanket error" defined in checkable terms (version 2 pop severities)? [Clarity, Spec §US3]
- [x] CHK009 Is "ambiguous case not invented" defined (unknown chord, missing chord map/key/phrase end, ties, flat/empty)? [Clarity, Spec §US1, §US4]
- [x] CHK010 Are the mutation switches named with the goldens each must break? [Clarity, Spec §FR-009, research R6]

## Requirement Consistency

- [x] CHK011 Are the command, output schema and exit codes consistent with the Python reference so consumers switch by command only? [Consistency, Spec §FR-002, contracts]
- [x] CHK012 Is the retirement of profile `as` consistent across spec, plan, contract and protocol (exit 2, reason)? [Consistency, Spec §FR-005, §Edge Cases]
- [x] CHK013 Is the guard's header-name rule for generic names (`theory.h`, `fixtures.h`) consistent with MG-1047's "any path" rule? [Consistency, Spec §FR-011, research R7]
- [x] CHK014 Is the split with MG-1050 (whole-document parity, consumers) stated the same way in spec, plan and research? [Consistency, Spec §Background, §FR-008]

## Acceptance Criteria Quality

- [x] CHK015 Are success criteria countable (goldens matched, mutations caught out of 4, planted rejected)? [Measurability, Spec §SC-001..SC-003]
- [x] CHK016 Can a mutation pass vacuously (a switch that breaks no golden), and is that prevented? [Measurability, Spec §FR-009]
- [x] CHK017 Is the "no product change" criterion checkable (named folders, diff)? [Measurability, Spec §FR-012, §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK018 Are invalid note lists, usage errors, unreadable and non-JSON files covered with exit codes? [Exception Flow, Spec §Edge Cases]
- [x] CHK019 Are both definition versions covered where their classes differ? [Coverage, Spec §US4 #5, §FR-007]
- [x] CHK020 Is the metadata trap specified for both the key estimate and the tonal rules? [Edge Case, Spec §US1 #4, Clarifications]

## Dependencies and Assumptions

- [x] CHK021 Are the S18 order (after MG-1047 and MG-1048) and the soft MG-1054 dependency stated with their effect? [Dependency, Spec §Assumptions]
- [x] CHK022 Are the research rulings still needed listed as open items for the R7 review? [Assumption, Spec §Assumptions, research R8]
- [x] CHK023 Is the machine-load rule (token wrappers, no timing) stated? [Non-Functional, Spec §SC-005, §Assumptions]

## Research protocol review (2026-12-09 via PM)

- [x] CHK024 Is the profile source cited by file and heading, with the differing section number of the second copy named? [Clarity, Spec §FR-005]
- [x] CHK025 Does the spec state the shared derivation openly (author saw the Python table, product holds it) and what the oracle does and does not verify? [Completeness, Spec §FR-005, §FR-006]
- [x] CHK026 Is the R2 exception for `key.estimate` stated with its mitigations? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK027 Is the `as` retirement reason consistent everywhere it appears (FR-005, Edge Cases, Clarifications)? [Consistency, Spec §FR-005, §Edge Cases]
- [x] CHK028 Is a "Not in the oracle" table required with named rows and reasons? [Coverage, Spec §FR-013]
- [x] CHK029 Are the divergence rule, the guard's blindness to profile tables and the shared fixture-generator input stated? [Completeness, Spec §FR-013, §FR-006]
- [x] CHK030 Are the forbidden build and data paths stated as a requirement? [Constraint, Spec §FR-014]

## Notes

- Evaluated right after generation, before /speckit-tasks and /speckit-analyze: 23/23 after fixes (CHK001 acceptance-to-test map added; CHK005 spacing count 5 and SC-001 23; CHK013 research R7 aligned with the any-path header-name rule).
- Re-evaluated after the research protocol review (2026-12-09 via PM): 30/30; FR-005, FR-006, FR-013, FR-014, Edge Cases and Clarifications agree on the shared derivation, the R2 exception and the `as` reason.
