# Requirements Quality Checklist: All-voice rhythm-invariant screen mode

**Purpose**: Reviewer check of the requirements for the screen mode (report contract, planted failures, determinism,
offline and Qt-free) before implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Are both modes and the default named, with the exact refusal for any other mode value? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every field of a representation entry listed with its rule and rounding? [Completeness, Spec §FR-004]
- [ ] CHK003 - Is the outcome rule of the new mode stated, including how top-line and representation hits combine? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is it stated which reference material (whole song or lines) the new mode screens for files and for inline references? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is "containment" defined with its direction (reference in candidate) and denominator? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "rhythm-invariant representation" tied to a named representation the report prints? [Clarity, Spec §FR-003]
- [ ] CHK007 - Is "every voice" defined by the shared voice-line split it uses, with its voice-crossing limit? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Does the same threshold (value and status) apply to top-line overlap and representations without conflict? [Consistency, Spec §FR-006]
- [ ] CHK009 - Is the default report's change limited to the added mode field, consistent with the MG-669 contract? [Consistency, Spec §SC-004]

## Acceptance Criteria Quality

- [ ] CHK010 - Does each ledger acceptance row map to a scenario with its pass fixture and its planted failure? [Acceptance Criteria, Spec §User Stories 1-3]
- [ ] CHK011 - Are success criteria measurable as exact values (clear/hit, containment 1, 100% of entries)? [Measurability, Spec §SC-001..003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are lines too short for an n-gram covered, with a defined unknown state that cannot hit? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are drum and percussion tracks excluded in both modes? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the error path for a bad mode value specified with exit code and no report? [Exception Flow, Spec §User Story 3]

## Non-Functional Requirements

- [ ] CHK015 - Are offline, zero outbound connections, 0 USD, read-only and determinism stated? [Non-Functional, Spec §FR-007]
- [ ] CHK016 - Is the Qt-free core constraint stated for the report builder and CLI route? [Non-Functional, Spec §FR-007]
- [ ] CHK017 - Is byte-identical rerun output a stated success criterion? [Non-Functional, Spec §SC-004]

## Dependencies and Assumptions

- [ ] CHK018 - Are the reused libraries (voice lines, representations, planted transforms) named as dependencies? [Dependency, Spec §Context]
- [ ] CHK019 - Are the lead decisions (no onset representation, pad construction for inner voice, MCP unchanged) recorded as reversible? [Assumption, Spec §Assumptions]
- [ ] CHK020 - Is the fixture rule (synthetic or project-owned only) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
