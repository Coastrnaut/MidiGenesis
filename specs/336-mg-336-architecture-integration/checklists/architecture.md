# Architecture Requirements Checklist: MG-336 Architecture integration

**Purpose**: Reviewer-owned unit tests for the integration requirements (single authority, rule coverage, negative
tests, ADR traceability, historical gates, honest regression evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [ ] CHK001 - Are all edit paths named in autocreator.md section 5 (manual edit, lock, MGL compile, undo, agent patch, merge, approval) required in the inventory? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the Round 3 entry points beyond the studio (command line, assistant host, legacy import, workbench, composer session) required in the inventory? [Coverage, Spec §US1]
- [ ] CHK003 - Are the store operations that count as "writing" enumerated? [Completeness, Spec §FR-003, §Clarifications]
- [ ] CHK004 - Are the hosts allowed to open workspace databases enumerated? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "duplicate authority" defined operationally (a second code path that writes versions or opens the store outside the hosts)? [Clarity, Spec §US1]
- [ ] CHK006 - Is the scope of the rules (production sources, not tests) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK007 - Are the new layer rules consistent with ADR R3-0001 decision B (storage adapter Qt Core + Qt Sql only)? [Consistency, Spec §FR-006]
- [ ] CHK008 - Do the new core-layer paths agree with the CMake module list of mg_core? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK009 - Is each new rule paired with a negative case that must fail? [Measurability, Spec §FR-008, §SC-003]
- [ ] CHK010 - Is "original 301 gates preserved" tied to a named executable audit? [Measurability, Spec §SC-004]
- [ ] CHK011 - Are regression results required as recorded counts rather than claims? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Is drift covered both ways (an entry point removed, a change kind added)? [Coverage, Spec §US1 AC2-AC3]
- [ ] CHK013 - Are not-yet-existing modules handled (inert rules)? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK014 - Is it stated that the feature changes no runtime behaviour? [Scope, Spec §Assumptions]
- [ ] CHK015 - Is honest reporting of any failing regression test (with cause) required? [Honesty, Spec §US3 AC2]

## Dependencies and Assumptions

- [ ] CHK016 - Is the requirement that every rule cites an Accepted ADR listing it stated? [Traceability, Spec §FR-007]
- [ ] CHK017 - Are the reused audits (MG-578 migration, MG-137 baseline) named as dependencies? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
