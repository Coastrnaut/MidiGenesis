# Threat Closure Requirements Quality Checklist: MG-2338

**Purpose**: Unit tests for the requirements that close T01 and T20
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are all model entry paths required to be listed, with where validation happens? [Completeness, Spec §FR-001, Research R1] — met: FR-001 requires the list; research R1 holds the table with the validation point of each path
- [x] CHK002 - Are the three register mitigations to change named exactly? [Completeness, Spec §Extends, §FR-004, §FR-005] — met: Extends quotes the T01 text and both T20 names; FR-004 gives the corrected T01 sentence
- [x] CHK003 - Is the guide change (Open threats paragraph) required? [Completeness, Spec §FR-007] — met: FR-007

## Clarity and Consistency

- [x] CHK004 - Is it clear which diagnostics refuse (errors) and which travel with the proposal (warnings)? [Clarity, Spec §FR-011] — met: FR-011 and the second clarification
- [x] CHK005 - Is it clear what happens when a path lacks validation (one-guard fix vs split)? [Clarity, Spec §Clarifications, §Notes] — met: first clarification and Notes; the audit found no such path (last clarification)
- [x] CHK006 - Are FR-003 (proposals only) and the existing approval rule consistent? [Consistency, Spec §FR-003] — met: FR-003 "proposals only (no automatic apply)" is US1 scenario 3 "as before"

## Honesty of claims and traceability

- [x] CHK007 - Does the spec require that "implemented" is claimed only with registered tests? [Traceability, Spec §FR-004, §FR-005, Research R2] — met: FR-004 and FR-005 tie the status to registered tests
- [x] CHK008 - Is a planted reversion required per path? [Measurability, Spec §FR-008, §SC-003] — met: FR-008 "any one listed path", SC-003 "one planted case per path"
- [x] CHK009 - Is a negative register case (unregistered test name) covered? [Coverage, Spec §US2 Independent Test] — met: US2 Independent Test, last clause

## Edge cases and constraints

- [x] CHK010 - Are read-only model paths addressed (out of scope with a reason)? [Edge Case, Spec §Edge Cases] — met: first edge case asks for the reason in the plan
- [x] CHK011 - Is non-revalidation of stored accepted changes stated? [Coverage, Spec §FR-010] — met: FR-010 and the last edge case
- [x] CHK012 - Are mock-only tests stated? [Constraint, Spec §FR-009] — met: FR-009

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
