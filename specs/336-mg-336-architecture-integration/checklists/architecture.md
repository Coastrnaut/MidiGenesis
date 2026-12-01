# Architecture Requirements Checklist: MG-336 Architecture integration

**Purpose**: Reviewer-owned unit tests for the integration requirements (single authority, rule coverage, negative
tests, ADR traceability, historical gates, honest regression evidence).
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality satisfied; it does not mean implementation is complete.
Generated unchecked (Standard depth, reviewer audience).

## Requirement Completeness

- [x] CHK001 - Are all edit paths named in autocreator.md section 5 (manual edit, lock, MGL compile, undo, agent patch, merge, approval) required in the inventory? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the Round 3 entry points beyond the studio (command line, assistant host, legacy import, workbench, composer session) required in the inventory? [Coverage, Spec §US1]
- [x] CHK003 - Are the store operations that count as "writing" enumerated? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK004 - Are the hosts allowed to open workspace databases enumerated? [Completeness, Spec §FR-004, §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "duplicate authority" defined operationally (a second code path that writes versions or opens the store outside the hosts)? [Clarity, Spec §US1]
- [x] CHK006 - Is the scope of the rules (production sources, not tests) stated? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK007 - Are the new layer rules consistent with ADR R3-0001 decision B (storage adapter Qt Core + Qt Sql only)? [Consistency, Spec §FR-006]
- [x] CHK008 - Do the new core-layer paths agree with the CMake module list of mg_core? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK009 - Is each new rule paired with a negative case that must fail? [Measurability, Spec §FR-008, §SC-003]
- [x] CHK010 - Is "original 301 gates preserved" tied to a named executable audit? [Measurability, Spec §SC-004]
- [x] CHK011 - Are regression results required as recorded counts rather than claims? [Measurability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is drift covered both ways (an entry point removed, a change kind added)? [Coverage, Spec §US1 AC2-AC3]
- [x] CHK013 - Are not-yet-existing modules handled (inert rules)? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK014 - Is it stated that the feature changes no runtime behaviour? [Scope, Spec §Assumptions]
- [x] CHK015 - Is honest reporting of any failing regression test (with cause) required? [Honesty, Spec §US3 AC2]

## Dependencies and Assumptions

- [x] CHK016 - Is the requirement that every rule cites an Accepted ADR listing it stated? [Traceability, Spec §FR-007]
- [x] CHK017 - Are the reused audits (MG-578 migration, MG-137 baseline) named as dependencies? [Dependency, Spec §Design basis]

## Notes

- `/speckit-implement` reads this checklist's state but never changes markers; the lead reviews.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; locked writes, non-destructive import with hash roundtrip, rebuildable index, guarded writes and architecture rules cross-checked against the CLI/process tests.
