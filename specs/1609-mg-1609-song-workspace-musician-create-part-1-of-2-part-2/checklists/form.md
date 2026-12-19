# Form Checklist: Arrange idea clips into a song form

**Purpose**: Requirements quality for behaviour, refusals, nothing-stored rules and test naming
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met (reviewed by the slot agent under the owner's
standing rule that every item is evaluated before analyze); it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is 'idea clip' defined (version source and bar range)? [Completeness, Spec §Input, §FR-001]
- [x] CHK002 - Are section placement, naming and form letters all specified? [Completeness, Spec §FR-002, §FR-004]
- [x] CHK003 - Are the parts of the song kept from the head (tempo, key and changes, metre, track settings) listed? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK004 - Are notes and chords crossing a clip end handled explicitly? [Clarity, Spec §FR-003]
- [x] CHK005 - Is the form notation (letters by first use) unambiguous? [Clarity, Spec §FR-004, §Clarifications]

## Requirement Consistency

- [x] CHK006 - Do the limits in Clarifications (64 slots, 64-bar clips, 1,024 bars) match the refusal requirement? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [x] CHK007 - Does SC-002 distinguish a form from plain concatenation, as the AC's fail condition requires? [Measurability, Spec §SC-002]
- [x] CHK008 - Is the ledger test name stated? [Traceability, Spec §Input]

## Scenario Coverage

- [x] CHK009 - Are refusals (metre, unknown clip, range, empty form, limits, stale) each stated to store nothing? [Coverage, Spec §US2, §FR-006]
- [x] CHK010 - Is the version's authorship and reason specified? [Coverage, Spec §FR-005]

## Notes

- Reviewed against spec.md, plan.md and contracts/ on 2026-12-18; gaps found (refusal codes, refused-apply state,
  cross-branch apply, chords at clip ends, version reasons, other-branch accept) were written into the specs before ticking.
