# Playability Report Requirements Checklist: MG-1486

**Purpose**: Unit tests for the requirements of the playability profile (location, limits, determinism, no golden changes)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is every field a finding must carry (part, bar, beat, note name, measured value, limit, instrument) listed? [Completeness, Spec §FR-004]
- [ ] CHK002 - Is the rule that picks the instrument for a part (program, else role default) stated with its recorded source? [Completeness, Spec §FR-001]
- [ ] CHK003 - Are the hand-span table's instruments, hands and span named with values? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is the plain-text form of the report specified line by line? [Completeness, Spec §FR-006, contracts/playability-profile.md]

## Requirement Clarity

- [ ] CHK005 - Is "sounding at an onset" defined precisely, including notes that touch? [Clarity, Spec §Edge Cases]
- [ ] CHK006 - Is "hands needed" defined so that it can be computed without judgement? [Clarity, Spec §FR-003, research.md]
- [ ] CHK007 - Is "bar" and "beat" numbering (1-based) stated? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK008 - Do the clarifications (held notes count, each over-limit onset listed) agree with FR-002 and FR-003? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is the separation from the MG-618 range check consistent between the input, the assumptions and FR-008? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK010 - Do the success criteria name the planted parts and the test that proves them? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK011 - Is "no existing golden changes" verifiable (no edited shared table or gate)? [Measurability, Spec §SC-004, plan.md Constraints]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are drums, zero-length notes, unknown programs and empty songs addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the non-keyboard case for hand span (not checked, and said so) specified? [Coverage, Spec §US2 scenario 2]
- [ ] CHK014 - Is the order of findings specified so the output is deterministic? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK015 - Are the hand-span values labelled as playable estimates with a stated basis? [Assumption, research.md]
- [ ] CHK016 - Is the Qt-free, read-only constraint stated? [Non-Functional, plan.md Constraints]
- [ ] CHK017 - Is it stated that no metric value or CHART input changes? [Dependency, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
