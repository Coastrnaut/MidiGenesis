# Requirements Quality Checklist: Independent theory oracle, part a (MG-1049)

**Purpose**: Unit tests for the requirements of the native theory oracle (port independence, tables, output
compatibility, goldens per acceptance area, mutations, guard) before tasks and analyze
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied, not that code exists.
Defaults taken (no interaction): depth standard, audience reviewer.

## Requirement Completeness

- [ ] CHK001 Are R8F34-AC01..AC04 each mapped to named tests and golden kinds? [Completeness, Spec §User Stories, §FR-007]
- [ ] CHK002 Is every rule id the oracle must implement listed, including version-2-only rules and bookkeeping? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the files the author must not read listed explicitly? [Completeness, Spec §FR-004]
- [ ] CHK004 Are the protocol file's required contents defined (authorship, reads, not read, R2 case, shared derivations, retirement)? [Completeness, Spec §FR-006]
- [ ] CHK005 Are the minimum golden counts per acceptance area stated and consistent with SC-001? [Completeness, Spec §FR-007, §SC-001]

## Requirement Clarity

- [ ] CHK006 Is the source of every table (definitions section) named, and is copying from the Python file excluded? [Clarity, Spec §FR-005]
- [ ] CHK007 Is the comparison rule for goldens (which fields, which tolerance, absent-rule assertions) unambiguous? [Clarity, Spec §FR-008]
- [ ] CHK008 Is "intentional style not blanket error" defined in checkable terms (version 2 pop severities)? [Clarity, Spec §US3]
- [ ] CHK009 Is "ambiguous case not invented" defined (unknown chord, missing chord map/key/phrase end, ties, flat/empty)? [Clarity, Spec §US1, §US4]
- [ ] CHK010 Are the mutation switches named with the goldens each must break? [Clarity, Spec §FR-009, research R6]

## Requirement Consistency

- [ ] CHK011 Are the command, output schema and exit codes consistent with the Python reference so consumers switch by command only? [Consistency, Spec §FR-002, contracts]
- [ ] CHK012 Is the retirement of profile `as` consistent across spec, plan, contract and protocol (exit 2, reason)? [Consistency, Spec §FR-005, §Edge Cases]
- [ ] CHK013 Is the guard's header-name rule for generic names (`theory.h`, `fixtures.h`) consistent with MG-1047's "any path" rule? [Consistency, Spec §FR-011, research R7]
- [ ] CHK014 Is the split with MG-1050 (whole-document parity, consumers) stated the same way in spec, plan and research? [Consistency, Spec §Background, §FR-008]

## Acceptance Criteria Quality

- [ ] CHK015 Are success criteria countable (goldens matched, mutations caught out of 4, planted rejected)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK016 Can a mutation pass vacuously (a switch that breaks no golden), and is that prevented? [Measurability, Spec §FR-009]
- [ ] CHK017 Is the "no product change" criterion checkable (named folders, diff)? [Measurability, Spec §FR-012, §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK018 Are invalid note lists, usage errors, unreadable and non-JSON files covered with exit codes? [Exception Flow, Spec §Edge Cases]
- [ ] CHK019 Are both definition versions covered where their classes differ? [Coverage, Spec §US4 #5, §FR-007]
- [ ] CHK020 Is the metadata trap specified for both the key estimate and the tonal rules? [Edge Case, Spec §US1 #4, Clarifications]

## Dependencies and Assumptions

- [ ] CHK021 Are the S18 order (after MG-1047 and MG-1048) and the soft MG-1054 dependency stated with their effect? [Dependency, Spec §Assumptions]
- [ ] CHK022 Are the research rulings still needed listed as open items for the R7 review? [Assumption, Spec §Assumptions, research R8]
- [ ] CHK023 Is the machine-load rule (token wrappers, no timing) stated? [Non-Functional, Spec §SC-005, §Assumptions]

## Notes

- Evaluated right after generation, before /speckit-tasks and /speckit-analyze.
