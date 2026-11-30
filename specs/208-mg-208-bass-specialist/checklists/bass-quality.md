# Bass Specialist Requirements Quality Checklist: MG-208

**Purpose**: Reviewer-owned unit tests for the MG-208 requirements (register, rhythmic alignment, locked patterns, collisions, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [ ] CHK001 - Is the register source (plan register, else E1..G3) specified for every bass track? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the bass and kick track resolution rules complete, including the case without drums? [Completeness, Clarifications, Spec §Edge Cases]
- [ ] CHK003 - Are all finding kinds (register, no note at change, non-chord tone, flam, collision, empty) defined with their linked bar and tracks? [Completeness, Spec §FR-001]
- [ ] CHK004 - Is "locked pattern" defined in terms of user locks the state supports? [Completeness, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Are "at the chord change", "aligned" and "flam" defined with tick tolerances? [Clarity, Clarifications]
- [ ] CHK006 - Is "collision" defined precisely (register limit, interval classes, overlap, octave exception)? [Clarity, Spec §US1, §Assumptions]
- [ ] CHK007 - Is the ranking formula, including the no-kick case, unambiguous? [Clarity, Clarifications]

## Requirement Consistency

- [ ] CHK008 - Is the default register in FR-002 (to G3) consistent with the fixture register (E1..G2) used for acceptance? [Consistency, Spec §FR-002, Plan §Testing]
- [ ] CHK009 - Do lock refusals and lock preservation agree with MGL and the MG-202 invariant? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK010 - Can SC-002 (alignment equals an independent recount) be measured without the specialist's own code? [Measurability, Spec §SC-002]
- [ ] CHK011 - Does SC-001 cover every returned candidate in every test request? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are refusal codes defined for unknown track, section, kick track, non-bass strategy, bad counts and a non-playing track? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the infeasible outcome defined when filters reject every attempt? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the empty-bass case defined (rates and findings)? [Edge Case, Clarifications]

## Non-Functional, Dependencies and Provenance

- [ ] CHK015 - Are attempt and findings bounds quantified? [Non-Functional, Spec §FR-004]
- [ ] CHK016 - Is determinism per seed required? [Non-Functional, Spec §US2]
- [ ] CHK017 - Is provider use limited to the MG-203 policy? [Security, Spec §FR-007]
- [ ] CHK018 - Are sources limited to the register, with collisions stated as a rule of thumb rather than a perceptual claim? [Provenance, Spec §Assumptions]
- [ ] CHK019 - Is regression evidence (Debug, Release, core-only) required? [Coverage, Spec §SC-004]

## Notes

- Generated for the lead reviewer; items stay unchecked until reviewed.
