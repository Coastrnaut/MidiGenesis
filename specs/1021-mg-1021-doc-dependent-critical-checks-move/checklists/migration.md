# Migration Requirements Quality Checklist: MG-1021

**Purpose**: Unit tests for the requirements of the critical-check migration to typed data (R8F03-AC02)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer judged the requirement item satisfied (not implementation done). Defaults: standard depth,
PR reviewer.

## Requirement Completeness

- [ ] CHK001 - Is the typed source of the allowed `moved_by` values defined exactly (file, fields, range rule)? [Completeness, Spec §FR-001, Key Entities]
- [ ] CHK002 - Are both prose inputs that leave the critical check named? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the fate of the docs-view rule (where it runs, test name, class) specified? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the assertion map required to cover every rule, with the count stated? [Completeness, Spec §FR-005, SC-004]
- [ ] CHK005 - Are the dispositions updates (which rows, what changes) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK006 - Is the field-specific defect text given verbatim? [Clarity, Spec §US1]
- [ ] CHK007 - Are the three editorial changes concrete enough to plant? [Clarity, Spec §US2]
- [ ] CHK008 - Is the scope limit (one check now, 61 rows to MG-1087) explicit? [Clarity, Spec §Scope decision]

## Requirement Consistency

- [ ] CHK009 - Is the Round 4 range rule consistent with the existing planted case that rejects a Round 3 id? [Consistency, Spec §Clarifications, FR-004]
- [ ] CHK010 - Are SC-004's "0 critical rules read prose" and the docs-view rule consistent? [Consistency, Spec §SC-004, FR-003]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001..SC-003 countable from test output? [Measurability, Spec §SC-001..003]
- [ ] CHK012 - Is "same verdict on the real repository" tied to concrete counts (items, coverage, 0 orphans, 0 defects)? [Measurability, Spec §SC-003, US1]

## Scenario and Edge Coverage

- [ ] CHK013 - Is the unreadable or malformed ledger case defined as a failure, never an empty pass? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the empty or absent `moved_by` case defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the ledger stated as read only? [Non-Functional, Spec §FR-001, Assumptions]
- [ ] CHK016 - Are the dependencies (MG-1004 table, MG-1018 resource path) stated? [Dependency, Spec §Assumptions]
