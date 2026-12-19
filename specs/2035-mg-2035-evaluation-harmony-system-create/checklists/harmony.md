# Harmony Requirements Checklist: MG-2035

**Purpose**: Unit tests for the requirements of the local-key cadence reading, the three-voice review and drop3
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met; it is not implementation progress.

## Requirement Completeness

- [ ] CHK001 Is the key choice order for the local reading (key change, local estimate, MG-1985 fallback) fully stated? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is the window rule for songs without sections stated (length, start, last window, labels)? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the three-voice assignment rule stated for one, two and three notes starting together, including ties? [Completeness, Spec §Clarifications]
- [ ] CHK004 Are the drop3 notes for three voices stated exactly? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 Is "defined and untied" for the local estimate unambiguous? [Clarity, Spec §FR-001]
- [ ] CHK006 Are the pair ids and how a finding names its voices specified? [Clarity, Spec §FR-005, §FR-006]

## Requirement Consistency

- [ ] CHK007 Do the local reading's cadence rules match MG-1985 exactly, with only the key choice differing? [Consistency, Spec §FR-004]
- [ ] CHK008 Is the four-or-more-voice behaviour consistent between the edge cases and FR-007? [Consistency]
- [ ] CHK009 Is drop3 required identically in both voicing places? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [ ] CHK010 Is each acceptance item tied to its named test? [Traceability, Spec §User Stories]
- [ ] CHK011 Are the planted inputs and expected results exact (PAC in G, 3 of 3 pairs, 5 of 5 modes)? [Measurability, Spec §SC-001..SC-003]

## Boundaries and change control

- [ ] CHK012 Are the unchanged parts named (MG-1985 output, key estimator, cadence checkers, registry)? [Boundary, Spec §FR-003, §FR-011]
- [ ] CHK013 Is the drop3 version change recorded explicitly? [Change control, Spec §FR-010]
- [ ] CHK014 Are the existing tests whose expectations change on purpose identified? [Coverage, Spec §SC-004]
