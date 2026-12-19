# Detector Requirements Quality Checklist: MG-1986

**Purpose**: Review the quality of the transition detector requirements before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (this agent, autonomous run) judged the requirement-quality item met against
spec.md, plan.md and contracts/transition-detectors.md.

## Requirement Completeness

- [x] CHK001 Are all three devices of AC-2 (thinning, sweep, ramp) given a requirement each? [Completeness, Spec §FR-002..FR-004]
- [x] CHK002 Is the window and the window before defined in bars? [Completeness, Spec §FR-001]
- [x] CHK003 Is which boundaries are read defined (section starts after the first, not the song end)? [Completeness, Clarifications]
- [x] CHK004 Is the evidence each detection carries listed? [Completeness, Spec §FR-005, data-model.md]
- [x] CHK005 Is the album view's order and grouping defined? [Completeness, Spec §US2]

## Requirement Clarity

- [x] CHK006 Is "sounding track" defined (any note overlapping the window)? [Clarity, Clarifications]
- [x] CHK007 Is "density" defined for thinning and ramp separately? [Clarity, Assumptions]
- [x] CHK008 Is "one-direction pitch run" quantified (at least 3 onsets, each step non-zero, at least one beat)? [Clarity, Spec §FR-003]
- [x] CHK009 Is the sweep's pitch line for chords defined (top line)? [Clarity, Edge Cases]
- [x] CHK010 Is "one-direction rise" for the ramp quantified (non-decreasing, net rise, at least 3 beats with onsets)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK011 Do the thresholds in the spec and in the design doc agree? [Consistency, Spec §SC-002, contracts/transition-detectors.md]
- [x] CHK012 Is the no-quality-judgement statement consistent across spec, design doc and report? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK013 Does every device have a planted case and a control? [Measurability, Spec §SC-001]
- [x] CHK014 Is determinism measurable (byte-identical JSON)? [Measurability, Spec §SC-003]

## Edge Case Coverage

- [x] CHK015 Is the boundary at the song's second bar (no window before) handled? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Are percussion tracks' roles per device stated? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Is a song without sections addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are beats without onsets for the ramp addressed? [Edge Case, Clarifications]

## Dependencies & Assumptions

- [x] CHK019 Are the carried rows outside scope (seam window option, recording the transition both sides) kept out? [Assumption, research.md]
- [x] CHK020 Is the Qt-free, offline constraint stated? [Non-Functional, Spec §FR-007]

## Added by the Skill run (2026-12-19)

- [ ] CHK021 Is the content of the report for a device that is not evaluated (no evidence, reason only) specified? [Completeness, data-model.md]
- [ ] CHK022 Is the ordering of devices within a boundary and of boundaries within a song fixed for the canonical output? [Clarity, data-model.md, Spec §FR-007]

## Notes

- All items reviewed 2026-12-18; none unmet.
