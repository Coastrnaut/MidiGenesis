# Transport Loop Checklist: loop playback that takes changes at the next pass

**Purpose**: Requirements-quality review of MG-1425 loop swap timing, external pass contents, note release, refusals and test evidence (reviewer: PR)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement quality satisfied, not that code is done. `/speckit-implement` reads these markers only.

## Requirement Completeness

- [x] CHK001 - Is the exact moment a queued change takes effect defined (first sample of the next pass)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the contents of an external pass fully listed (program changes, controls, notes, clipped note-offs)? [Completeness, Spec §FR-004, §FR-009]
- [x] CHK003 - Is what happens to a queued change on stop or on a new load defined? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are refusal codes given for every refusal (no loop, streamed material, bad loop, empty region, not looping)? [Completeness, Spec §FR-003, §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "belongs to the region" defined for notes (start in [start, end))? [Clarity, Spec §Clarifications]
- [x] CHK006 - Is "nothing past the loop end" defined for both note-ons and controller changes? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "no drift" quantified (pass k at k times the loop length)? [Measurability, Spec §FR-008, §SC-003]

## Requirement Consistency

- [x] CHK008 - Is the note-membership rule consistent with the MG-1427 loop audition? [Consistency, Spec §Clarifications]
- [x] CHK009 - Are the stop requirements for preview and external output consistent with the existing safe reset? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK010 - Do SC-001 and SC-002 name the acceptance tests and give countable conditions (100% samples, 0 messages, 0 sounding)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Do the acceptance scenarios cover both AC failure modes (mid-loop swap; stuck note after stop/restart; refusal; notes past end)? [Coverage, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are repeated queues before one wrap addressed (latest wins)? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is device loss during looped playback addressed? [Exception Flow, Spec §Edge Cases]
- [x] CHK014 - Is a note held over from before the loop start addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional and Assumptions

- [x] CHK015 - Is it stated that tests use mock output and logical playback with no hardware claim? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the boundary with renderer/export and UI wiring documented? [Dependency, Spec §Assumptions]
- [x] CHK017 - Is the external output still opened only by explicit choice (no automatic opening) stated or inherited? [Gap]
