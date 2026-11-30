# Arrangement Language Requirements Quality Checklist: MG-154

**Purpose**: Reviewer-owned "unit tests for requirements" for MG-154 (five-minute reference plan, seven roles, exact boundaries, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Are all outputs of the compiled arrangement (section, track and cell fields) enumerated? [Completeness, Spec §FR-003]
- [x] CHK002 - Are the rules for choosing channel, program, instrument and role when not given fully specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the merge rule for override parameters versus track defaults, and the engine they are validated against, defined? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the content of the composition skeleton (what is included, what is never included) specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "exact boundaries" defined measurably (integer ticks, seconds tolerance)? [Clarity, Spec §Clarifications, SC-001]
- [x] CHK006 - Is the energy-curve formula, including one-bar sections and sections without energy, unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "seven roles" defined as seven distinct role values with the role list named? [Clarity, Spec §US1]

## Requirement Consistency

- [x] CHK008 - Are override validation rules consistent with the existing engine/parameter rules for tracks? [Consistency, Spec §FR-004]
- [x] CHK009 - Do the channel conventions agree with the score model's percussion channel? [Consistency, Research §R-154-1]
- [x] CHK010 - Are warning versus error classifications consistent (instrument/role mismatch, channel conflict)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK011 - Is the reference plan's oracle required to be hand-computed and independent of the implementation? [Measurability, Spec §Clarifications]
- [x] CHK012 - Can SC-002 (all cells match) be evaluated objectively for every cell field? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are mixed meters and tempo changes covered by the boundary requirements? [Coverage, Spec §Edge Cases]
- [x] CHK014 - Are plans without sections, tracks without SECTIONS and tracks without engines addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Are channel exhaustion and overrides for inactive or unknown sections covered by error paths? [Coverage, Spec §FR-007]

## Non-Functional, Constraints and Dependencies

- [x] CHK016 - Is the offline/no-I/O requirement stated, with the strategy registry used read-only? [Non-Functional, Spec §FR-009, Plan §Technical Context]
- [x] CHK017 - Is it explicit that the skeleton contains no notes, so lock invariants of existing scores are unaffected? [Constraint, Gap]
- [x] CHK018 - Are dependencies limited to existing catalogs (roles, instruments, engines) with no licence impact? [Dependency, Spec §Assumptions]
- [x] CHK019 - Is preservation of historical MGL fixtures and canonical JSON an explicit requirement? [Regression, Spec §FR-008]
- [x] CHK020 - Is the required evidence (red-phase log, Debug/Release/core gate logs with test counts) named? [Evidence, Gap]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan, research and the MGL contract (sections 7-9); spot checks of explicit-only migration vs the MG-147 versioning rule, compile-time channel-exhaustion refusal, the justified same-pitch overlap refusal (FR-005) and transactional lock refusals; all items confirmed.
