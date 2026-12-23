# Bar rule requirements checklist: an empty BAR line written twice at a cut counts once (MG-4208)

**Purpose**: Unit tests for the requirements of MG-4208 (are they complete, clear, consistent and measurable?)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement's quality as met; it does not mean the work is done. A reader who did not
write the spec ticks these boxes; `/speckit-implement` reads them and never changes them.

## Requirement Clarity

- [ ] CHK001 - Is "empty BAR line" defined for every kind of line that can follow it (blank, `#` comment, overlay, setting, note, drum)? [Clarity, Spec §FR-001, §Key Entities, §Assumptions]
- [ ] CHK002 - Is it stated that the two `BAR` lines must carry the same number and lie in the same pattern, and what ends a pattern? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK003 - Is the bar the second line is checked against stated, with an example where a bar is still missing? [Clarity, Spec §Clarifications, §Edge Cases]

## Requirement Completeness

- [ ] CHK004 - Is it stated where the rule applies (BAR lines judged at a seam and right after a seam BAR) and that BAR lines away from a seam stay unjudged? [Completeness, Spec §FR-001, §Edge Cases]
- [ ] CHK005 - Are the wording of the seam's mark and the place it is recorded (seam reason, status group) specified? [Completeness, Spec §FR-002]
- [ ] CHK006 - Is it stated that the joined text is not edited and the empty line stays in the exported text? [Completeness, Spec §FR-004]

## Acceptance Criteria Quality

- [ ] CHK007 - Are the damage test's reporting and its pass condition ("no wrong count rises") measurable, and is the planted fault named with the test it must break? [Measurability, Spec §FR-006, §SC-003, §SC-004]
- [ ] CHK008 - Are the replay's expected outcomes (w2063:001 taken with research's MIDI; no other song changes) stated so they can be judged? [Measurability, Spec §SC-001, §SC-002]

## Dependencies & Assumptions

- [ ] CHK009 - Is it stated that fixtures in the repository are made up and real streams are read only outside it, with no live provider? [Assumption, Spec §Assumptions]
- [ ] CHK010 - Are the consistency of MG-4208 with MG-4182's bar rule and the sibling MG-4209 (same function) addressed? [Dependency, Spec §Input, §FR-005]

## Notes

- Boxes stay open until a reader who did not write the spec reviews them (resume-2100.md).
