# Build and Record Checklist: Prompt key-parser fix merge

**Purpose**: Unit tests for the requirements of MG-744 (ancestry facts, named tests, benchmark pin, record schema, offline)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is the commit that must be an ancestor named by an unambiguous id? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all four named tests listed by exact CTest name? [Completeness, Spec §SC-001]
- [ ] CHK003 Are the fields of the parser-inputs record enumerated for both branches? [Completeness, Spec §FR-003, Key Entities]
- [ ] CHK004 Is the record's path and schema id stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK005 Is "the prompt and benchmark suites" defined by test-name prefixes or names? [Clarity, Spec §FR-002]
- [ ] CHK006 Are the allowed decision values for each branch stated as a closed set? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the expected output text for stated, bare and absent keys given verbatim? [Clarity, Spec §US1 AC2-4]

## Requirement Consistency

- [ ] CHK008 Is the tempo decision consistent between Clarifications, US2 and Assumptions? [Consistency]
- [ ] CHK009 Is the "no new merge commit" edge case consistent with FR-001? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 Can SC-002 be checked mechanically (ancestry command named)? [Measurability, Spec §SC-002, §FR-004]
- [ ] CHK011 Is "benchmark unchanged" measurable as zero diffs to named files/tests? [Measurability, Spec §SC-003]

## Scenario and Edge Coverage

- [ ] CHK012 Is the already-merged case covered as an edge case? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is a later change of the key grammar after the freeze addressed? [Coverage, Spec §Edge Cases]

## Non-Functional

- [ ] CHK014 Are offline, zero-cost and Qt-free constraints stated? [NFR, Spec §FR-005]

## Dependencies and Assumptions

- [ ] CHK015 Are the predecessor features and the consuming feature (R6-230) named? [Dependency, Spec Input, §US2]
- [ ] CHK016 Is the divergence from the prompt premise documented as a reversible decision? [Assumption, Spec §Clarifications]
