# Semantic Requirements Quality Checklist: MG-150 Semantic validation

**Purpose**: Unit tests for the semantic-validation requirements (references, contradictions, cycles, contracts, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md), [rules](../contracts/semantic-rules.md)

Ownership: `[x]` = reviewer judged the requirement quality satisfied. Depth: standard; audience: PR reviewer.

## Requirement Completeness

- [x] CHK001 - Is every reference edge in the AST (section→harmony, theme→theme, track→theme/harmony/track/sections) listed? [Completeness, Spec §FR-003]
- [x] CHK002 - Is each numeric field given an explicit allowed interval with a rationale or source contract? [Completeness, Spec §FR-006, Research R-150-5]
- [x] CHK003 - Is every diagnostic code mapped to a rule, severity and example path? [Completeness, Contract]

## Requirement Clarity

- [x] CHK004 - Is the suggestion algorithm (distance metric, threshold, tie-break) specified? [Clarity, Clarifications Q1]
- [x] CHK005 - Is "same position" for tempos/meters defined, including unpositioned statements? [Clarity, Clarifications Q3]
- [x] CHK006 - Is the cycle report format (once per cycle, path order, location) defined? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK007 - Are meter/PPQ ranges consistent with the existing time-map contract? [Consistency, Research R-150-5]
- [x] CHK008 - Is the division of time-position checks between MG-150 and MG-151 unambiguous? [Consistency, Spec Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Are acceptance cases expressed as code + JSON path so they can be checked objectively? [Measurability, Spec §SC-002]
- [x] CHK010 - Is the 1000-node performance bound numeric? [Measurability, Spec §SC-003]

## Scenario & Edge Case Coverage

- [x] CHK011 - Are self-reference, 2-cycle, 3-cycle and long chains all covered? [Coverage, Spec US3]
- [x] CHK012 - Are JSON-origin documents (no locations) covered by the location rules? [Edge Case, Clarifications Q4]
- [x] CHK013 - Is the warning-vs-error policy explicit (role mismatch)? [Clarity, Clarifications Q5]

## Non-Functional: Offline, Locks, Dependencies

- [x] CHK014 - Is it stated that validation never executes generators, performs no I/O and only reads the registry? [Security, Clarifications Q2]
- [x] CHK015 - Is it stated that lock invariants are enforced at compile/patch time, not here? [Assumption, Gap]
- [x] CHK016 - Is it recorded that no new dependency is added (registry/theory reuse)? [Dependency, Research]

## Evidence & Regression

- [x] CHK017 - Are red-phase evidence and Debug/Release/core regressions required? [Traceability, Spec §SC-004]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
