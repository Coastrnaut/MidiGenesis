# Privacy and Provider Requirements Checklist: MG-2531 Excluded-bar listing for the payload preview

**Purpose**: Requirements-quality review of the excluded-bar listing (reviewer: PR review, standard depth)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.
`/speckit-implement` reads this state but does not change it.

## Requirement Completeness

- [x] CHK001 Are all three kinds of withheld bars (outside the selection, private track, private region) specified? [Completeness, Spec §FR-001, Spec §FR-002]
- [x] CHK002 Is the text line specified for both a non-empty and an empty listing? [Completeness, Spec §FR-004]
- [x] CHK003 Are the cross-check refusal conditions listed (missing range, sent bar named, bad row)? [Completeness, Spec §FR-005]
- [x] CHK004 Is the row order fixed so the listing is deterministic? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK005 Is the bar numbering shown to the musician defined (1-based, inclusive)? [Clarity, Spec §Edge Cases, Spec §Key Entities]
- [x] CHK006 Is "a note in a bar" defined (the bar where it starts)? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the track reference in a row defined as the one the context itself uses? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK008 Is the listing consistent with the MG-488 rule that private tracks and regions are never shared? [Consistency, Spec §Dependency]
- [x] CHK009 Is the separation from the MG-2480 shared-field rows stated so their output stays unchanged? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 measurable with counts or byte equality? [Measurability, Spec §SC]
- [x] CHK011 Do both user stories carry Given/When/Then scenarios and an independent test? [Acceptance Criteria, Spec §User Scenarios]

## Scenario and Edge Case Coverage

- [x] CHK012 Are selections at the song's start or end, past its end and covering the whole song addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Are overlapping, adjacent, open-ended and every-track private regions addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 Is a private region on an unselected track addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, provider, consent)

- [x] CHK015 Is it stated that the listing holds no note content or metadata text? [Privacy, Spec §Edge Cases]
- [x] CHK016 Is it stated that building the listing changes neither the payload bytes nor its digest? [Security, Spec §FR-006, Spec §SC-003]
- [x] CHK017 Are zero network connections and zero key reads stated for the check? [Security, Spec §SC-004]
- [x] CHK018 Is it stated that synthetic fixtures are not evidence of a real run? [Assumption, Spec §Assumptions]

## Dependencies and Assumptions

- [x] CHK019 Are AC-2..AC-7 recorded with the reviews that cover them? [Traceability, Spec §Assumptions]
- [x] CHK020 Is the dialog display recorded as a proposed split with its owner? [Assumption, Spec §Assumptions]

## Notes

- Reviewed by the feature agent after generation; see the commit that ticks the items.

## Review notes (2026-12-22, per item)

- CHK001: FR-001 (outside_selection) and FR-002 (private_track, private_region).
- CHK002: FR-004 (non-empty example and the empty line), fixed in this commit to the real reference form.
- CHK003: FR-005 (missing or wrong range, sent bar named, out-of-bounds row, unknown reason).
- CHK004: FR-003 (outside rows by first bar, then private tracks, then regions by track order and first bar).
- CHK005: Key Entities and Edge Cases (1-based, inclusive).
- CHK006: Clarifications Q2 (the bar where the note starts).
- CHK007: FR-002 (the reference the context uses); FR-004 now shows it.
- CHK008: Dependency (MG-488) and US1/AC2 (the context carries none of the private notes).
- CHK009: Clarifications Q4 (separate listing; MG-2480 rows and goldens unchanged).
- CHK010: SC-001..004 are percentages, counts and byte equality.
- CHK011: US1 and US2 each have Given/When/Then scenarios and an Independent Test.
- CHK012: Edge Cases (start or end, past the end) and US1/AC3 (whole song).
- CHK013: Edge Cases (overlapping, adjacent, bars 0 open-ended, track 0 every-track).
- CHK014: Edge Cases (unselected track not listed).
- CHK015: Edge Cases (no note content, no metadata text).
- CHK016: FR-006 and SC-003.
- CHK017: SC-004 and FR-007.
- CHK018: Assumptions (synthetic fixtures are not evidence).
- CHK019: Assumptions (AC-2..AC-7 with the reviews that cover them).
- CHK020: Assumptions (dialog display is a split owned by the studio window slot).
