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
