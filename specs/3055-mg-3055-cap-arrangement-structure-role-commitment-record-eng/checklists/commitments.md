# Commitments Requirements Quality Checklist: MG-3055

**Purpose**: Requirements quality for dependency classification, the old route of stored records, planted rejection and
scope
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Dependency classification

- [ ] CHK001 - Are "commitment", "cross-track dependency" and "met dependency" defined in the spec's terms? [Clarity, Spec §Input terms]
- [ ] CHK002 - Is each unmet reason (`missing_track`, `later_writer`, `self_dependency`) defined with the condition that selects it? [Completeness, Spec §FR-002, contract]
- [ ] CHK003 - Is the priority among reasons stated when more than one could apply? [Ambiguity, contract]
- [ ] CHK004 - Is "earlier" defined strictly (same merge position is not earlier)? [Clarity, Spec §US1-6]
- [ ] CHK005 - Is the named source of a met dependency defined when several writers or the base song qualify? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the base-song-then-later-rewrite case decided? [Edge Case, Spec §Clarifications, Edge Cases]
- [ ] CHK007 - Is the "empty write list = every track" rule stated and consistent with the schedule? [Consistency, Spec §Edge Cases, research R2]
- [ ] CHK008 - Are duplicate dependencies and track-name case rules specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK009 - Is the verdict defined measurably (ok only when no finding)? [Measurability, Spec §FR-003]
- [ ] CHK010 - Is the report order of roles and dependencies specified? [Clarity, Spec §Clarifications]

## Stored-record replay

- [ ] CHK011 - Is a missing dependency field distinguished from an empty list? [Clarity, Spec §US2-3]
- [ ] CHK012 - Is "replays unchanged" made measurable (written back byte-identical)? [Measurability, Spec §SC-002, research R3]
- [ ] CHK013 - Are malformed-record refusals named with error codes? [Completeness, Spec §FR-005, data-model]
- [ ] CHK014 - Is the schema literal of the record and the report stated? [Completeness, Spec §FR-006]

## Planted rejection

- [ ] CHK015 - Are the three planted faulty checks named? [Completeness, Spec §US3, SC-003]
- [ ] CHK016 - Does one oracle judge both the real and the planted checks, so a pass is not vacuous? [Consistency, research R4]
- [ ] CHK017 - Is the printed evidence of each rejection specified? [Measurability, Spec §FR-008, quickstart]

## Scope and constraints

- [ ] CHK018 - Is it stated that the check reports only and never runs or refuses a batch? [Scope, Spec §FR-003, Clarifications]
- [ ] CHK019 - Are offline, no-spend, Qt-free and read-only constraints stated? [Non-Functional, Spec §FR-007, plan]
- [ ] CHK020 - Is it stated that the MG-1259 schedule's behaviour is unchanged? [Dependency, Spec §Assumptions, research R1]
