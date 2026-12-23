# Bar rule requirements checklist: an empty BAR line written twice at a cut counts once (MG-4208)

**Purpose**: Unit tests for the requirements of MG-4208 (are they complete, clear, consistent and measurable?)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement's quality as met; it does not mean the work is done. A reader who did not
write the spec ticks these boxes; `/speckit-implement` reads them and never changes them.

## Requirement Clarity

- [x] CHK001 - Is "empty BAR line" defined for every kind of line that can follow it (blank, `#` comment, overlay, setting, note, drum)? [Clarity, Spec §FR-001, §Key Entities, §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-001, FR-003, Key Entities, Assumption 1. (The BARS case of MG-4250:CHK004 is the one line where the code is wider than FR-003.))
- [x] CHK002 - Is it stated that the two `BAR` lines must carry the same number and lie in the same pattern, and what ends a pattern? [Clarity, Spec §FR-001, §Clarifications] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK003 - Is the bar the second line is checked against stated, with an example where a bar is still missing? [Clarity, Spec §Clarifications, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)

## Requirement Completeness

- [x] CHK004 - Is it stated where the rule applies (BAR lines judged at a seam and right after a seam BAR) and that BAR lines away from a seam stay unjudged? [Completeness, Spec §FR-001, §Edge Cases] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK005 - Are the wording of the seam's mark and the place it is recorded (seam reason, status group) specified? [Completeness, Spec §FR-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-002 and T007 give the words; docs/cli/README.md:1042-1043 says it and is true.)
- [x] CHK006 - Is it stated that the joined text is not edited and the empty line stays in the exported text? [Completeness, Spec §FR-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-004.)

## Acceptance Criteria Quality

- [x] CHK007 - Are the damage test's reporting and its pass condition ("no wrong count rises") measurable, and is the planted fault named with the test it must break? [Measurability, Spec §FR-006, §SC-003, §SC-004] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK008 - Are the replay's expected outcomes (w2063:001 taken with research's MIDI; no other song changes) stated so they can be judged? [Measurability, Spec §SC-001, §SC-002] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: But the replay log does not show SC-002 plainly: mg4208-t012-compare.log lists six songs as "join differs" (g2028:001, g2037:002, g2040:002, g2049:002, g932:002, g934:002) without a reason, and it was made with version 2)

## Dependencies & Assumptions

- [x] CHK009 - Is it stated that fixtures in the repository are made up and real streams are read only outside it, with no live provider? [Assumption, Spec §Assumptions] (right, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md)
- [x] CHK010 - Are the consistency of MG-4208 with MG-4182's bar rule and the sibling MG-4209 (same function) addressed? [Dependency, Spec §Input, §FR-005] (wrong, reader FF at 16f97cb950, C:/GIT/MidiGenesis-tmp/rechecks/read-ff-waiting.md: FR-001 says that the second BAR line "is not a problem" when the first is empty. The rule that decides (MG-4250 FR-013) also asks that both lines carry only the number and that the part has all its bars, so a song that m) -> right on second look, reader GG F7 at cf382a83ee (round2/factory-2), C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: FR-001 says what factory_join.cpp:436-459 and :406-411 do

## Notes

- Boxes stay open until a reader who did not write the spec reviews them (resume-2100.md).
