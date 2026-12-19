# Prosody Checklist: Lyric prosody from the brief

**Purpose**: Requirements quality for behaviour, refusals, nothing-stored rules and test naming
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (reviewed by the slot agent under the owner's
standing rule that every item is evaluated before analyze); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the lyric notation (syllables, words, lines, stress mark) fully defined? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are strong beats defined for every metre the song may use? [Completeness, Spec §US1-2]
- [x] CHK003 - Are the lyric's start, the track it goes to and note lengths specified? [Completeness, Spec §FR-005, §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is 'no automatic stress detection' turned into a requirement? [Clarity, Spec §FR-004, §US2-1]
- [x] CHK005 - Is the rule for a line whose first syllable is unstressed consistent with 'stressed on strong beats'? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK006 - Does 'no unstressed syllable on a strong beat' agree with the lyric-without-marks case? [Consistency, Spec §FR-003, §US2-1]
- [x] CHK007 - Is the out-of-scope list (grooves MG-039, MIDI 2.0 MG-1064) consistent with the AC? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK008 - Are count and placement outcomes measurable (equal counts, 100% / 0% shares)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK009 - Is a test name chosen, given the ledger names none? [Traceability, Spec §Input]

## Scenario Coverage

- [x] CHK010 - Are refusal, missing lead track and too-long lyric cases specified without silent cuts? [Coverage, Spec §Edge Cases, §FR-008]
- [x] CHK011 - Is the unchanged route without a lyric required byte for byte? [Coverage, Spec §SC-003, §FR-007]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-18; gaps found (refusal codes, refused-apply state,
  cross-branch apply, chords at clip ends, version reasons, other-branch accept) were written into the specs before ticking.
