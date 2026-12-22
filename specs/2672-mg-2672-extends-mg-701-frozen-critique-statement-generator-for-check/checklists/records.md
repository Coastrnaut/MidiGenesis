# Critique Round Record Requirements Checklist: MG-2672

**Purpose**: Unit tests for the requirements of unlocated critique citations
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [ ] CHK001 - Are all conditions that make a citation "not located" listed? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the stored shape of an unlocated citation specified field by field? [Completeness, Spec §FR-002, Contract]
- [ ] CHK003 - Is the citation check's behaviour for an unlocated citation specified with its code? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is what the findings view shows for an unlocated round specified (bar, target, text)? [Completeness, Spec §FR-004]

## Clarity and Consistency

- [ ] CHK005 - Is the treatment of a stored record that has `located: false` and a stray `bar` defined? [Clarity, Gap]
- [ ] CHK006 - Are the readers of the record named consistently between the Background, Clarifications and Edge Cases? [Consistency]
- [ ] CHK007 - Is the plan's structure-decision rationale for not bumping the schema stated without contradiction? [Consistency, Plan]

## Scenario Coverage

- [ ] CHK008 - Is the old route (records without `located`) required to round-trip byte-identically? [Coverage, Spec §FR-003, SC-003]
- [ ] CHK009 - Is the keep/rollback outcome of an unlocated round stated as unchanged? [Coverage, Clarifications]
- [ ] CHK010 - Is resume after a crash covered (a resumed loop writes the same bytes)? [Coverage, Edge Cases]

## Acceptance and Rules

- [ ] CHK011 - Does SC-001 name a planted fault that makes the test fail? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is AC-2's disposition (covered, limitation recorded, no build) explicit? [Completeness, Spec §FR-006]
- [ ] CHK013 - Are the no-provider, no-spend, no-registry and CHART rules stated? [Dependency, Spec §FR-007]
- [ ] CHK014 - Is the GUI part marked as a split for the studio window slot? [Scope, Assumptions]
