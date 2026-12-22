# Diagnostics Checklist: MG-1403 no-effect warnings for DENSITY and ENERGY

**Purpose**: Review the quality of the requirements for the three new no-effect rules before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are the exact conditions under which a track DENSITY counts as dead stated, including the all-overridden case? [Completeness, Spec §FR-001, Edge Cases]
- [x] CHK002 Are the reasons an IN DENSITY can be dead (muted, theme) listed, and is the not-played case tied to the existing error? [Completeness, Spec §FR-002]
- [x] CHK003 Is "nothing sounds in the section" defined for the ENERGY rule, including PATCH notes and muted tracks? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK004 Is the drum case of AC-5 mapped to concrete rules rather than left implicit? [Completeness, Spec §Assumptions]

## Requirement Clarity

- [x] CHK005 Is "neutral energy" defined precisely (0.5 alone, no ramp) so the ENERGY rule has no ambiguity? [Clarity, Spec §FR-003, US2]
- [x] CHK006 Is the required message content (directive, track, section, reason) specified for each rule? [Clarity, Spec §FR-001..FR-003, contracts/no-effect-warnings.md]
- [x] CHK007 Is the location carried by each warning (JSON path and source line) specified? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 Are the codes used consistent with the existing no-effect codes and their meaning, with no new code? [Consistency, Spec §FR-004]
- [x] CHK009 Is the statement that DENSITY acts only on ENGINE material consistent between spec assumptions and research? [Consistency, Spec §Assumptions, research.md]
- [x] CHK010 Do the validate, compile and preview surfaces have the same rule set stated? [Consistency, Spec §FR-001, plan Summary]

## Acceptance Criteria Quality

- [x] CHK011 Is each planted case paired with an exact expected count of warnings? [Measurability, Spec §SC-001]
- [x] CHK012 Is "notes unchanged" stated as a checkable equality (with and without the directive)? [Measurability, Spec §FR-005, SC-002]
- [x] CHK013 Is the planted fault (rules removed makes the test fail) specified? [Measurability, Spec §FR-007, SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Are acting directives (no false warning) covered by a scenario and a success criterion? [Coverage, Spec §US3, SC-002]
- [x] CHK015 Is DENSITY 1 explicitly excluded with a reason? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the behaviour for plans that cannot build an arrangement specified? [Edge Case, Spec §Edge Cases]

## Non-Functional and Scope

- [x] CHK017 Are offline, determinism and the Qt-free core stated? [Non-Functional, Spec §FR-008]
- [x] CHK018 Are AC-3 and AC-4 explicitly out of scope with the reason recorded? [Scope, Spec §Scope, Clarifications]
- [x] CHK019 Is unchanged corpus output (no golden change) stated as a requirement? [Coverage, Spec §FR-006, SC-003]
