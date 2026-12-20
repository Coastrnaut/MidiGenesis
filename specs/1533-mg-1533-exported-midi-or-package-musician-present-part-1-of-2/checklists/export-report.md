# Export Report Checklist: MG-1533

**Purpose**: Unit tests for the requirements of MG-1533 (ramp rule, mark round trip, drop classes, independent reader,
report rows, register line, top-voice accent, byte identity)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Requirement Completeness

- [ ] CHK001 - Are the ramp's point ticks (start, every grid step, end) and values (straight line, rounding, clamping) both specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the gesture that draws a ramp, as opposed to the existing free line, specified? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are both marks (AI provenance and licence) required for both formats on export and on import? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is every existing report kind assigned to exactly one class? [Completeness, Spec §FR-004]
- [ ] CHK005 - Are the kinds of loss the independent reader checks listed per file? [Completeness, contracts/report-and-ramp.md]
- [ ] CHK006 - Are the fields of a studio report row listed? [Completeness, Spec §US4]
- [ ] CHK007 - Are all export paths that must show the register line named? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK008 - Is "chord" defined (same track, same start tick, two or more notes, not drums)? [Clarity, Spec §FR-005]
- [ ] CHK009 - Is "top-voice accent" quantified (10 velocity steps) and are written accents excluded? [Clarity, Spec §FR-005]
- [ ] CHK010 - Is "chosen spacing" defined with and without snap? [Clarity, Spec §Clarifications]
- [ ] CHK011 - Is the exact text of the register line given for pass and for notes outside? [Clarity, contracts/report-and-ramp.md]

## Requirement Consistency

- [ ] CHK012 - Is "keeps its bytes" (FR-004, SC-006) consistent with the new top_voice_accent items (version note)? [Consistency, plan.md]
- [ ] CHK013 - Is the studio view's place consistent between FR-007 and the Clarifications? [Consistency]
- [ ] CHK014 - Do the audible/cosmetic definitions in US3 and FR-004 agree? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK015 - Does each of the 7 ACs name its test and a planted input with a known answer? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK016 - Can "no unlisted drop" be decided objectively for the kinds the reader checks? [Measurability, Spec §FR-006]
- [ ] CHK017 - Is "unchanged after reopening" defined as equality of the track's controller events? [Measurability, Spec §US1]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are zero-length and shorter-than-one-step ramps covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 - Is the sustain lane's behaviour under a ramp defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 - Is an export without marks covered (no empty values on import)? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Are drum tracks and songs without pitched notes covered by the register check? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 - Is the class of an unknown kind defined? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK023 - Is it stated that the register check never blocks an export? [Non-Functional, Spec §Clarifications]
- [ ] CHK024 - Is the independent reader required to be free of downloads and third-party libraries? [Dependency, Spec §Assumptions]
- [ ] CHK025 - Is the ramp required to be one undo step? [Non-Functional, Spec §FR-002]
