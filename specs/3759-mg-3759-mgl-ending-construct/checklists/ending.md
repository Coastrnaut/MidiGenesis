# Ending Requirements Quality Checklist: MGL ENDING construct

**Purpose**: Unit tests for the requirements of MG-3759 (grammar compatibility, safety, determinism, evidence)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality item satisfied, not that code is done.

## Grammar Compatibility

- [x] CHK001 - Is it stated that ENDING, HIT and FADE are not reserved words, so existing names still parse? [Consistency, Spec §Clarifications]
- [x] CHK002 - Are the JSON fields, defaults and canonical text form specified? [Completeness, Spec §FR-001, Contracts]
- [x] CHK003 - Is byte-identity for plans without ENDING a requirement and success criterion? [Consistency, Spec §FR-005, §SC-003]

## Requirement Clarity

- [x] CHK004 - Is the hit content defined per role (drums, bass, chordal, single-line)? [Clarity, Spec §Clarifications]
- [x] CHK005 - Is the hit velocity and length defined? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is the fade curve given as a formula with its end level? [Clarity, Spec §FR-004]

## Scenario and Edge Coverage

- [x] CHK007 - Are invalid placements and ranges mapped to diagnostic codes? [Coverage, Spec §Edge Cases]
- [x] CHK008 - Are tracks resting in the last section, plans without harmony and out-of-range tones addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK009 - Is the interaction with PATCH, locked notes and other shaping steps defined? [Consistency, Spec §Clarifications]

## Evidence

- [x] CHK010 - Are the tests that carry the evidence named? [Traceability, Plan §Evidence]

## Notes

- `/speckit-implement` reads these markers but does not change them.
