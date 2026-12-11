# Review Checklist: Album continuity (RP-220)

**Purpose**: Unit tests for the requirements text (outcome blindness, declared constraints only, fixture first,
pre-run commit)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is every measure named with origin, declared field, rule and two fixture cases? [Completeness, Spec §FR-009, §SC-001]
- [x] CHK002 Is the unit of each count stated (track, seam or pair)? [Completeness, Spec §FR-006, §Clarifications]
- [x] CHK003 Are the binary and fixture schema versions required in the report? [Gap, Spec §FR-010] (fixed)
- [x] CHK004 Is the report location defined? [Completeness, Spec §Clarifications, §FR-001]

## Requirement Clarity

- [x] CHK005 Is each rule exact or tied to an already frozen threshold (seam band, shipped motif threshold, E32 threshold)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is "declared constraints only" stated so no new quality metric enters? [Clarity, Spec §FR-002]
- [x] CHK007 Is a measure's validity tied to both planted cases before album use? [Clarity, Spec §FR-003, US2 scenario 1]

## Requirement Consistency

- [x] CHK008 Are the row and measure labels the same in stories, FR-005 and the data model? [Consistency]
- [x] CHK009 Is the hook slice described the same way (E32's guard reused, not a new metric) everywhere? [Consistency, Spec §Context, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK010 Are undeclared constraints labelled `not_applicable` rather than `holds`? [Edge Case, Spec §Edge Cases]
- [x] CHK011 Are schema-version refusal and E32-pending cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are builds and arms kept in separate tables? [Coverage, Spec §Edge Cases, §FR-006]

## Dependencies, Blindness and Claims

- [x] CHK013 Are T6, MG-1161 and E32's report named as blockers? [Dependency, Spec §Input, §Edge Cases]
- [x] CHK014 Is outcome blindness defined, including when E31/E32 results may be read? [Clarity, Spec §FR-007]
- [x] CHK015 Is the pre-run commit and version rule stated? [Completeness, Spec §FR-004]
- [x] CHK016 Are coherence, quality and listening claims excluded? [Completeness, Spec §FR-006, §SC-004]

## Notes

- Fix: CHK003 added FR-010. 16/16 ticked on 2026-12-10.
