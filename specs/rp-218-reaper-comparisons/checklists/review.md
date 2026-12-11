# Review Checklist: REAPER comparisons (RP-218)

**Purpose**: Unit tests for the requirements text (outcome blindness, automated only, no host claim, tolerances,
pre-run commit)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text meets the item. Evaluated by the research agent at the research
lead's request (autonomous run); fixes made to the spec are noted.

## Requirement Completeness

- [x] CHK001 Is every origin row (N2', IDEA-08, IDEA-09, IDEA-11) required to map to at least one comparison? [Completeness, Spec §FR-002, §SC-001]
- [x] CHK002 Are the receipt fields a run row must cite named (host build, script hash, input and output hashes)? [Completeness, Spec §Key Entities]
- [x] CHK003 Is the report location defined, with slots for list sha, 0 manual steps and 0 USD? [Gap, Spec §Clarifications, §FR-001]
- [x] CHK004 Is it stated who runs the scripted host steps (the lead as Windows operator) and who compares? [Gap, Spec §Assumptions] (fixed)

## Requirement Clarity

- [x] CHK005 Are tolerances quantified per compared field (exact ticks, 1 ms at bar lines, exact meters)? [Clarity, Spec §FR-011]
- [x] CHK006 Is "automated receipt" defined so a hand step cannot count? [Clarity, Spec §FR-004, US2 scenario 2]
- [x] CHK007 Is `export_not_host` defined and kept apart from host results? [Clarity, Spec §FR-005]
- [x] CHK008 Is the mismatch cause list closed? [Clarity, Spec §FR-011]

## Requirement Consistency

- [x] CHK009 Do the outcome labels match between the user stories, FR-011 and the data model? [Consistency]
- [x] CHK010 Is the pre-run commit rule consistent with the edit rule (new dated version, old rows kept)? [Consistency, Spec §FR-003]

## Scenario and Edge Case Coverage

- [x] CHK011 Are the not-installed, incomplete-receipt and no-sandbox cases each given an outcome label? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is a change of host build between rows handled (recorded per row, never pooled across builds)? [Gap, Spec §FR-013] (fixed)
- [x] CHK013 Are MIDI-lane derivatives kept per build and T2 cell and never pooled with synthetic fixtures? [Coverage, Spec §FR-007]

## Non-Functional, Dependencies and Claims

- [x] CHK014 Are 0 USD, no purchase and no install stated, with the owner's REAPER decision as a dependency? [Dependency, Spec §FR-006, §Assumptions]
- [x] CHK015 Is outcome blindness defined by what may not be read before the run? [Clarity, Spec §FR-008]
- [x] CHK016 Are claims bounded (no quality, other-host or Live claim)? [Completeness, Spec §FR-009]

## Notes

- Fixes: CHK004 added the operator assumption; CHK012 added FR-013. 16/16 ticked on 2026-12-10.
