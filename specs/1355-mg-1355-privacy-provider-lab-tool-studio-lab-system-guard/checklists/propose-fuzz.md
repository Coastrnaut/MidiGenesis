# Propose-fuzz Requirements Checklist: One propose-change safety rate over the in-app and MCP routes (MG-1355)

**Purpose**: Requirements quality for route coverage, bypass detection, safe handling, determinism and offline/mock rules
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

## Requirement Completeness

- [x] CHK001 Are both routes named with the exact tool each one offers (in-app `song_propose_change`, MCP `song.propose`)? [Completeness, Spec §FR-003, §Clarifications]
- [x] CHK002 Is every argument class listed, including a valid control class? [Completeness, Spec §FR-002]
- [x] CHK003 Are the per-route report fields listed (hostile sent and safe, safety rate, control sent and accepted, bypasses)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK004 Is "handled safely" defined in observable terms for both routes (refused, or staged with locks intact, current version unchanged)? [Clarity, Spec §FR-004]
- [x] CHK005 Is "bypass" defined independently of the route's own check (independent checker plus reached-the-handler)? [Clarity, Spec §FR-005, §Clarifications]
- [x] CHK006 Is "accepted" for a control argument defined per route? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 Do the exit codes agree between FR-006 and the Clarifications? [Consistency]
- [x] CHK008 Is the default seed and count the same in FR-001 and the Clarifications? [Consistency]

## Acceptance Criteria Quality

- [x] CHK009 Does the AC fail case (in-app bypass) map to a measurable criterion with a planted fault? [Measurability, Spec §SC-002, User Story 2]
- [x] CHK010 Are the safety thresholds exact (1.0, 0 bypasses, a minimum hostile count)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK011 Are non-object arguments, a route that cannot be built and state reset between cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is it required that the plant changes one route only, so the other route's numbers serve as a control? [Coverage, User Story 2 scenario 3]

## Non-Functional (determinism, offline, mocks, history)

- [x] CHK013 Is byte-identical output for one seed required? [Non-Functional, Spec §SC-003]
- [x] CHK014 Are zero connections, zero program starts, zero spend and mock labelling required? [Non-Functional, Spec §FR-007, §SC-004]
- [x] CHK015 Is it required that the planted route is unreachable from the command and that the existing fuzz goldens stay unchanged? [Non-Functional, Spec §FR-008, §FR-009]

## Notes

- Mark items `[x]` only after review confirms the requirement-quality criterion is satisfied
